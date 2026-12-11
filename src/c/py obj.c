#include <Python.h>

#include "core_game.h"
#include "../core game/enums.h"
#include "../core game/descript_decls.h"

typedef struct{
    PyObject_HEAD
    game_state* state;
} cpy_gamestate;

typedef struct{
    PyObject_HEAD
    Py_hash_t hash;
    parse_result_c params;
} parse_result_py;

typedef struct{
    PyObject_HEAD
    const char** arr;
    char* buff;
    size_t buffsize;
    uint8_t* sleeps;
    Py_hash_t hash;
} Textarr_py;

typedef struct{
    PyObject_HEAD
    Location_c location;
    cpy_gamestate* state;
    unsigned long long hash;
} Location_py;

typedef struct{
    PyObject_HEAD
    Npc_c npc;
} Npc_py;

typedef struct{
    PyObject_HEAD
    uint16_t bitset;
} two_byte_bitset;

static PyTypeObject coreGame;
static PyTypeObject location;
static PyTypeObject text_stream;
static PyTypeObject action_param;
static PyTypeObject inventory;
static PyTypeObject npc_obj;
static PyObject* FinishedBaseError;
static PyObject* WonError;
static PyObject* OverError;

static PyObject* game_alloc(PyTypeObject* game_state_type,PyObject* args,PyObject* kwds){
    cpy_gamestate* self=(cpy_gamestate*)game_state_type->tp_alloc(game_state_type,0);
    if(self==NULL)return NULL;
    self->state=new_game();
    if(self->state==NULL){
        Py_DECREF(self);
        return NULL;}
    return (PyObject*)self;
}

static void game_dealoc(cpy_gamestate* to_del){
    free_game_state(to_del->state);
    coreGame.tp_free(to_del);
}

static void location_dealoc(Location_py* to_del){
    Py_DECREF(to_del->state);
    location.tp_free(to_del);
}

static Textarr_py* text_stream_from_Textarr_c(Textarr_c message,const char* const startPtr){
    Textarr_py* out=(Textarr_py*)text_stream.tp_alloc(&text_stream,0); // Allocate and create the new text_stream.
    if (out==NULL) // Check the creation was successfull.
        return NULL;
    if(message.arr[0]==NULL){ // If the parameter was simply an empty Textarr, null the object's onward pointers and return it.
        out->arr=NULL;
        out->sleeps=NULL;
        out->buff=NULL;
        out->hash=0;
        return out;}
    if(message.varStrEnd<=startPtr||message.varStrEnd==NULL){ // Check if any text needs to be coppied to a new buffer owend by the python object to preserve it.
        out->buff=NULL; // If not, the buffer does not need to be allocated.
        out->buffsize=0;}
    else{
        size_t bufflen=message.varStrEnd-startPtr;
        out->buff=malloc(bufflen); // Alocate the buffer
        if(out->buff==NULL){ // Check the memory was actually allocated
            out->arr=NULL;
            out->sleeps=NULL;
            Py_DECREF(out); // Dealocation calls free on any non-null pointers.
            return (Textarr_py*)PyErr_NoMemory();}
        out->buffsize=bufflen;
        memcpy(out->buff,startPtr,bufflen);}
    size_t i;
    for(i=sizeof(char*);message.arr[(i/sizeof(char*))-1]!=NULL&&i<64*sizeof(char*);i+=sizeof(char*)); // Get the size of the null pointer terminated pointer array.
    out->arr=malloc(i); // Allocate the array.
    if(out->arr==NULL){ // Check the memory was actually allocated
        out->sleeps=NULL;
        Py_DECREF(out); // Dealocation calls free on any non-null pointers.
        return (Textarr_py*)PyErr_NoMemory();}
    for(i=0;message.arr[i]!=NULL;++i){
        if(message.arr[i]>=startPtr&&message.arr[i]<=message.varStrEnd)
            out->arr[i]=out->buff+(message.arr[i]-startPtr);
        else
            out->arr[i]=message.arr[i];}
    out->arr[i]=NULL;
    out->sleeps=malloc(i);
    if(out->sleeps==NULL){
        Py_DECREF(out); // Dealocation calls free on any non-null pointers.
        return (Textarr_py*)PyErr_NoMemory();}
    memcpy(out->sleeps,message.sleeps,i);
    if(i>3)assert(out->sleeps[0]<127 &&out->sleeps[1]<127 &&out->sleeps[2]<127 &&out->sleeps[3]<127); // Remove later
    out->hash = 0;

    // Hash the strings in the array
    for (size_t i = 0; out->arr[i] != NULL; ++i) {
        out->hash=(out->hash<<2)^(intptr_t)(out->arr[i]);
    }
    return out;
}

static Py_ssize_t text_stream_length(Textarr_py* inp){
    if(inp->arr==NULL)
        return 0;
    Py_ssize_t out;
    for(out=0;inp->arr[out];++out);
    return out;
}

static Textarr_py* text_stream_concat(Textarr_py* self,Textarr_py* other){
    if(!(PyObject_TypeCheck(self,&action_param)&&PyObject_TypeCheck(other,&action_param)))
        return (Textarr_py*)Py_NotImplemented;
    if(other->arr==NULL || other->arr[0]==NULL){
        Py_INCREF(self);
        return self;}
    if(self->arr==NULL || self->arr[0]==NULL){
        Py_INCREF(other);
        return other;}

    Textarr_py* out=(Textarr_py*)text_stream.tp_alloc(&text_stream,0); // Allocate and create the new text_stream.
    if (out==NULL) // Check the creation was successfull.
        return NULL;
    if ((self->buff==NULL || self->buffsize==0)&&(other->buff==NULL || other->buffsize==0)){
        out->buff=NULL;
        out->buffsize=0;}
    else{
        out->buffsize=self->buffsize+other->buffsize;
        out->buff=malloc(out->buffsize); // Alocate the buffer
        if(out->buff==NULL){ // Check the memory was actually allocated
            out->arr=NULL;
            out->sleeps=NULL;
            Py_DECREF(out); // Dealocation calls free on any non-null pointers.
            return (Textarr_py*)PyErr_NoMemory();}
        if(self->buff && self->buffsize)
            memcpy(out->buff,self->buff,self->buffsize);
        if(other->buff && other->buffsize)
            memcpy(out->buff+self->buffsize,other->buff,other->buffsize);
    }
    out->arr=malloc((text_stream_length(self)+text_stream_length(other)+1)*sizeof(char*));
    if(out->arr==NULL){ // Check the memory was actually allocated
        out->sleeps=NULL;
        Py_DECREF(out); // Dealocation calls free on any non-null pointers.
        return (Textarr_py*)PyErr_NoMemory();}
    size_t i;
    for(i=0;self->arr[i]!=NULL;++i){
        if(self->arr[i] >= self->buff && self->arr[i] <= self->buff+self->buffsize)
            out->arr[i]= out->buff+(self->arr[i]-self->buff);
        else
            out->arr[i]=self->arr[i];}
    size_t j;
    for(j=0;other->arr[j]!=NULL;++j){
        if(other->arr[j] >= other->buff && other->arr[j] <= other->buff+other->buffsize)
            out->arr[i+j]=out->buff+(other->arr[j]-other->buff);
        else
            out->arr[i+j]=other->arr[j];}
    out->arr[i+j]=NULL;
    out->sleeps=malloc(i+j);
    if(out->sleeps==NULL){
        Py_DECREF(out);
        return (Textarr_py*)PyErr_NoMemory();}
    memcpy(out->sleeps,self->sleeps,i);
    memcpy(out->sleeps+i,other->sleeps,j);
    out->hash = 0;

    // Hash the strings in the array
    for (size_t i = 0; out->arr[i] != NULL; ++i) {
        out->hash=(out->hash<<2)^(intptr_t)(out->arr[i]);
    }
    return out;}

static Textarr_py* text_stream_repeat(Textarr_py* self,Py_ssize_t count){
    if(!PyObject_TypeCheck(self,&action_param))
        return (Textarr_py*)Py_NotImplemented;
    if(count<0){
        PyErr_SetString(PyExc_ValueError, "Cannot repeat a negative number of times.");
        return NULL;}
    if(self->arr==NULL || self->arr[0]==NULL || count==1){
        Py_INCREF(self);
        return self;}
    Textarr_py* out=(Textarr_py*)text_stream.tp_alloc(&text_stream,0); // Allocate and create the new text_stream.
    if (out==NULL) // Check the creation was successfull.
        return NULL;
    if(count==0){
        out->arr=NULL;
        out->sleeps=NULL;
        out->buff=NULL;
        out->hash=0;
        return out;}
    if(self->buff==NULL){
        out->buff=NULL;
        out->buffsize=0;}
    else{
        out->buff=malloc(self->buffsize);
        out->buffsize=self->buffsize; // Alocate the buffer
        if(out->buff==NULL){ // Check the memory was actually allocated
            out->arr=NULL;
            out->sleeps=NULL;
            Py_DECREF(out); // Dealocation calls free on any non-null pointers.
            return (Textarr_py*)PyErr_NoMemory();}}
    Py_ssize_t len=text_stream_length(self);
    out->arr=malloc((len*count+1)*sizeof(char*)); // Allocate the array.
    if(out->arr==NULL){ // Check the memory was actually allocated
        out->sleeps=NULL;
        Py_DECREF(out);
        return (Textarr_py*)PyErr_NoMemory();} // Dealocation calls free on any non-null pointers.
    for(size_t i=0;self->arr[i]!=NULL && i<len;++i){
        if(self->arr[i] >= self->buff && self->arr[i] <= self->buff+self->buffsize)
            out->arr[i]= out->buff+(self->arr[i]-self->buff);
        else
            out->arr[i]=self->arr[i];}
    for(size_t i=1;i<count;++i)
        memcpy(out->arr + len*i,out->arr,len*sizeof(char*));
    out->arr[len*count]=NULL;
    out->sleeps=malloc(len*count); // Allocate the array.
    if(out->sleeps==NULL){ // Check the memory was actually allocated
        Py_DECREF(out);
        return (Textarr_py*)PyErr_NoMemory();} // Dealocation calls free on any non-null pointers.
    for(size_t i=0;i<count;++i)
        memcpy(self->sleeps+len*i,out->sleeps,len);
    out->hash = 0;

    // Hash the strings in the array
    for (size_t i = 0; out->arr[i] != NULL; ++i) {
        out->hash=(out->hash<<2)^(intptr_t)(out->arr[i]);
    }
    return out;}

static PyObject* text_stream_getitem(Textarr_py* self,Py_ssize_t item){
    if(!PyObject_TypeCheck(self,&action_param))
        Py_RETURN_NOTIMPLEMENTED;
    Py_ssize_t len=text_stream_length(self);
    if(item<0)
        item+=len;
    if(item<0 || item>=len)
        return PyErr_Format(PyExc_ValueError,"Index %zd is too %s for stream object of size %zd.",item>=len?item:item-len, item>=len?"big":"low",len);
    PyObject* out=PyTuple_New(2);
    if(out==NULL)
        return NULL;
    PyObject* outa = PyUnicode_FromString(self->arr[item]);
    if(outa==NULL){
        Py_DECREF(out);
        return NULL;}
    PyObject* outb = PyLong_FromUnsignedLong(self->sleeps[item]);
    if(outb==NULL){
        Py_DECREF(out);
        Py_DECREF(outa);
        return NULL;}
    PyTuple_SET_ITEM(out,0,outa);
    PyTuple_SET_ITEM(out,1,outb);
    return(out);
}

static PyObject* text_stream_to_PyString(Textarr_py* inp){
    if(inp->arr==NULL || inp->arr[0]==NULL)
      #if PY_MAJOR_VERSION == 3 && PY_MINOR_VERSION > 12
        return Py_GetConstant(Py_CONSTANT_EMPTY_STR);
      #else
        return PyUnicode_New(0,0);
      #endif
    PyObject* out=PyUnicode_FromString(inp->arr[0]);
    if(out==NULL)
        return NULL;
    for(size_t i=1;inp->arr[i] && out;++i){
        PyObject* prev=out;
        PyObject* next=PyUnicode_FromString(inp->arr[i]);
        if(next==NULL){
            Py_DECREF(out);
            return NULL;}
        out=PySequence_Concat(out,next);
        Py_DECREF(prev);
    }
    return out;
}

static PyObject* text_stream_to_Tuple(Textarr_py* inp){
    if(inp->arr==NULL || inp->arr[0]==NULL)
      #if PY_MAJOR_VERSION == 3 && PY_MINOR_VERSION > 12
        return Py_GetConstant(Py_CONSTANT_EMPTY_TUPLE);
      #else
        return PyTuple_New(0);
      #endif
    Py_ssize_t count;
    for(count=1;inp->arr[count];++count);
    PyObject* out=PyTuple_New(count);
    if(out==NULL)
        return NULL;
    for(size_t i=0;i<count;++i){
        assert(inp->sleeps[i]<127);
        PyObject* new_tup=PyTuple_New(2);
        if(new_tup==NULL){
            Py_DECREF(out);
            return NULL;}
        PyObject* new_str=PyUnicode_FromString(inp->arr[i]);
        if(new_str==NULL){
            Py_DECREF(out);
            Py_DECREF(new_tup);
            return NULL;}
        PyObject* new_i=PyLong_FromUnsignedLong(inp->sleeps[i]);
        if(new_i==NULL){
            Py_DECREF(out);
            Py_DECREF(new_tup);
            Py_DECREF(new_str);
            return NULL;}
        PyTuple_SET_ITEM(new_tup,0,new_str);
        PyTuple_SET_ITEM(new_tup,1,new_i);
        PyTuple_SET_ITEM(out,i,new_tup);
    }
    return out;
}

static PyObject* text_stream_iter(Textarr_py* inp){
    PyObject* tuple=text_stream_to_Tuple(inp);
    if(tuple==NULL)
        return NULL;
    PyObject* out=PyObject_GetIter(tuple);
    Py_DECREF(tuple);
    return out;
}

static PyObject* text_stream_repr(Textarr_py* inp){
    PyObject* tuple=text_stream_to_Tuple(inp);
    if(tuple==NULL)
        return NULL;
    PyObject* out=PyObject_Repr(tuple);
    Py_DECREF(tuple);
    return out;
}

static PySequenceMethods text_stream_as_sequence={
    .sq_length=(lenfunc)text_stream_length,
    .sq_concat=(binaryfunc)text_stream_concat,
    .sq_repeat=(ssizeargfunc)text_stream_repeat,
    .sq_item=(ssizeargfunc)text_stream_getitem,
};

static parse_result_py* get_param_obj(enum Action com,int8_t obj){
    parse_result_py* self=(parse_result_py*)action_param.tp_alloc(&action_param,0);
    if(self==NULL)
        return NULL;
    if (com==ERROR){
        self->params.com=-1;
        self->params.obj=-1;
        self->params.err=2;
        self->hash=(((uint32_t)self->params.com<<16)|((uint32_t)self->params.obj<<8));
        return self;}
    self->params.com=com;
    if (obj<0){
        self->params.obj=-1;
        self->params.err=1;
        return self;}
    self->params.obj=obj;
    self->params.err=0;
    return self;
}

static PyObject* get_param_obj_from_param(parse_result_py* com,void* obj){
    if(com->params.com>=QUIT)
        return PyErr_Format(PyExc_AttributeError,"Param object seems to be set to command (%s) that does not allow for further paramiters.",command_enum[com->params.com]);
    if(com->params.err!=1)
        if(com->params.err==2)
            return PyErr_Format(PyExc_AttributeError,"Param object is flagged as having no command.");
        else
            return PyErr_Format(PyExc_AttributeError,"Param object is flagged as complete command to \"%s %s\"",command_enum[com->params.com],command_enum[com->params.obj]);
    
    return (PyObject*)get_param_obj(com->params.com,(int8_t)(intptr_t)obj);
}

static PyObject* param_repr(parse_result_py* obj){
    if(obj->params.err>=2){
        const char nul[]={'N','U','L','L'};
        return PyUnicode_FromStringAndSize(nul,4);}
    else if(obj->params.err==1)
        return PyUnicode_FromString(command_enum[obj->params.com]);
    else
        return PyUnicode_FromFormat("%s.%s",command_enum[obj->params.com],full_enum[obj->params.obj]);
}

static PyGetSetDef param_getters[]={
    {full_enum[0], (getter)get_param_obj_from_param, NULL, NULL, NULL + 0},
    {full_enum[1], (getter)get_param_obj_from_param, NULL, NULL, NULL + 1},
    {full_enum[2], (getter)get_param_obj_from_param, NULL, NULL, NULL + 2},
    {full_enum[3], (getter)get_param_obj_from_param, NULL, NULL, NULL + 3},
    {full_enum[4], (getter)get_param_obj_from_param, NULL, NULL, NULL + 4},
    {full_enum[5], (getter)get_param_obj_from_param, NULL, NULL, NULL + 5},
    {full_enum[6], (getter)get_param_obj_from_param, NULL, NULL, NULL + 6},
    {full_enum[7], (getter)get_param_obj_from_param, NULL, NULL, NULL + 7},
    {full_enum[8], (getter)get_param_obj_from_param, NULL, NULL, NULL + 8},
    {full_enum[9], (getter)get_param_obj_from_param, NULL, NULL, NULL + 9},
    {full_enum[10], (getter)get_param_obj_from_param, NULL, NULL, NULL + 10},
    {full_enum[11], (getter)get_param_obj_from_param, NULL, NULL, NULL + 11},
    {full_enum[12], (getter)get_param_obj_from_param, NULL, NULL, NULL + 12},
    {full_enum[13], (getter)get_param_obj_from_param, NULL, NULL, NULL + 13},
    {full_enum[14], (getter)get_param_obj_from_param, NULL, NULL, NULL + 14},
    {full_enum[15], (getter)get_param_obj_from_param, NULL, NULL, NULL + 15},
    {full_enum[16], (getter)get_param_obj_from_param, NULL, NULL, NULL + 16},
    {full_enum[17], (getter)get_param_obj_from_param, NULL, NULL, NULL + 17},
    {full_enum[18], (getter)get_param_obj_from_param, NULL, NULL, NULL + 18},
    {full_enum[19], (getter)get_param_obj_from_param, NULL, NULL, NULL + 19},
    {"Health_Potionx2", (getter)get_param_obj_from_param, NULL, NULL, NULL + 20},
    {full_enum[21], (getter)get_param_obj_from_param, NULL, NULL, NULL + 21},
    {full_enum[22], (getter)get_param_obj_from_param, NULL, NULL, NULL + 22},
    {full_enum[23], (getter)get_param_obj_from_param, NULL, NULL, NULL + 23},
    {full_enum[24], (getter)get_param_obj_from_param, NULL, NULL, NULL + 24},
    {full_enum[25], (getter)get_param_obj_from_param, NULL, NULL, NULL + 25},
    {full_enum[26], (getter)get_param_obj_from_param, NULL, NULL, NULL + 26},
    {full_enum[27], (getter)get_param_obj_from_param, NULL, NULL, NULL + 27},
    {full_enum[28], (getter)get_param_obj_from_param, NULL, NULL, NULL + 28},
    {full_enum[29], (getter)get_param_obj_from_param, NULL, NULL, NULL + 29},
    {full_enum[30], (getter)get_param_obj_from_param, NULL, NULL, NULL + 30},
    {full_enum[31], (getter)get_param_obj_from_param, NULL, NULL, NULL + 31},
    {full_enum[32], (getter)get_param_obj_from_param, NULL, NULL, NULL + 0},
    {full_enum[33], (getter)get_param_obj_from_param, NULL, NULL, NULL + 1},
    {full_enum[34], (getter)get_param_obj_from_param, NULL, NULL, NULL + 2},
    {full_enum[35], (getter)get_param_obj_from_param, NULL, NULL, NULL + 3},
    {full_enum[36], (getter)get_param_obj_from_param, NULL, NULL, NULL + 4},
    {full_enum[37], (getter)get_param_obj_from_param, NULL, NULL, NULL + 5},
    {full_enum[38], (getter)get_param_obj_from_param, NULL, NULL, NULL + 6},
    {full_enum[39], (getter)get_param_obj_from_param, NULL, NULL, NULL + 7},
    {full_enum[40], (getter)get_param_obj_from_param, NULL, NULL, NULL + 8},
    {full_enum[41], (getter)get_param_obj_from_param, NULL, NULL, NULL + 9},
    {full_enum[42], (getter)get_param_obj_from_param, NULL, NULL, NULL + 10},
    {full_enum[43], (getter)get_param_obj_from_param, NULL, NULL, NULL + 11},
    {full_enum[44], (getter)get_param_obj_from_param, NULL, NULL, NULL + 12},
    {full_enum[45], (getter)get_param_obj_from_param, NULL, NULL, NULL + 13},
    {full_enum[46], (getter)get_param_obj_from_param, NULL, NULL, NULL + 14},
    {full_enum[47], (getter)get_param_obj_from_param, NULL, NULL, NULL + 15},
    {full_enum[48], (getter)get_param_obj_from_param, NULL, NULL, NULL + 16},
    {full_enum[49], (getter)get_param_obj_from_param, NULL, NULL, NULL + 17},
    {full_enum[50], (getter)get_param_obj_from_param, NULL, NULL, NULL + 18},
    {full_enum[51], (getter)get_param_obj_from_param, NULL, NULL, NULL + 19},
    {full_enum[52], (getter)get_param_obj_from_param, NULL, NULL, NULL + 20},
    {full_enum[53], (getter)get_param_obj_from_param, NULL, NULL, NULL + 21},
    {full_enum[54], (getter)get_param_obj_from_param, NULL, NULL, NULL + 22},
    {full_enum[55], (getter)get_param_obj_from_param, NULL, NULL, NULL + 23},
    {full_enum[56], (getter)get_param_obj_from_param, NULL, NULL, NULL + 24},
    {full_enum[57], (getter)get_param_obj_from_param, NULL, NULL, NULL + 25},
    {full_enum[58], (getter)get_param_obj_from_param, NULL, NULL, NULL + 26},
    {full_enum[59], (getter)get_param_obj_from_param, NULL, NULL, NULL + 27},
    {full_enum[60], (getter)get_param_obj_from_param, NULL, NULL, NULL + 28},
    {full_enum[61], (getter)get_param_obj_from_param, NULL, NULL, NULL + 29},
    {full_enum[62], (getter)get_param_obj_from_param, NULL, NULL, NULL + 30},
    {full_enum[63], (getter)get_param_obj_from_param, NULL, NULL, NULL + 31},
    {full_enum[64], (getter)get_param_obj_from_param, NULL, NULL, NULL + 16},
    {full_enum[65], (getter)get_param_obj_from_param, NULL, NULL, NULL + 17},
    {full_enum[66], (getter)get_param_obj_from_param, NULL, NULL, NULL + 18},
    {full_enum[67], (getter)get_param_obj_from_param, NULL, NULL, NULL + 19},
    {full_enum[69], (getter)get_param_obj_from_param, NULL, NULL, NULL + 21},
    {full_enum[70], (getter)get_param_obj_from_param, NULL, NULL, NULL + 22},
    {full_enum[71], (getter)get_param_obj_from_param, NULL, NULL, NULL + 23},
    {full_enum[72], (getter)get_param_obj_from_param, NULL, NULL, NULL + 24},
    {full_enum[73], (getter)get_param_obj_from_param, NULL, NULL, NULL + 25},
    {full_enum[74], (getter)get_param_obj_from_param, NULL, NULL, NULL + 26},
    {full_enum[75], (getter)get_param_obj_from_param, NULL, NULL, NULL + 27},
    {full_enum[76], (getter)get_param_obj_from_param, NULL, NULL, NULL + 28},
    {full_enum[77], (getter)get_param_obj_from_param, NULL, NULL, NULL + 29},
    {full_enum[78], (getter)get_param_obj_from_param, NULL, NULL, NULL + 30},
    {full_enum[79], (getter)get_param_obj_from_param, NULL, NULL, NULL + 31},
    {full_enum[73], (getter)get_param_obj_from_param, NULL, NULL, NULL + 25},
    {"family_member",(getter)get_param_obj_from_param, NULL, NULL, NULL + 7},
    {"wood_sword",  (getter)get_param_obj_from_param, NULL, NULL, NULL + 16},
    {"health_potion",(getter)get_param_obj_from_param, NULL, NULL, NULL + 19},
    {"rusted_sword",(getter)get_param_obj_from_param, NULL, NULL, NULL + 26},
    {"normal_sword",(getter)get_param_obj_from_param, NULL, NULL, NULL + 27},
    {"steel_sword", (getter)get_param_obj_from_param, NULL, NULL, NULL + 28},
    { 0 }
};

static Py_hash_t parse_result_hash(parse_result_py* inp){return inp->hash;}
static Py_hash_t Textarr_hash(Textarr_py* inp){return inp->hash;}
static Py_hash_t location_hash(Location_py* inp){return sizeof(Py_hash_t)>4?(Py_hash_t)inp->hash:(Py_hash_t)((inp->hash%(1<<32))^(inp->hash/(1<<32)));}  // Check whether Py_hash_t can hold a long long before casting, otherwise assume 32 bit and xor the two components.
static Py_hash_t npc_hash(Npc_py* inp){
    uint32_t fl_as_int;
    memcpy(&fl_as_int,&inp->npc.avo,sizeof(inp->npc.avo)); // Allow the float's representation to be interpreted as an int.
    if(sizeof(Py_hash_t)>4)return inp->npc.inventory^((uint64_t)inp->npc.hp<<16)^((uint64_t)inp->npc.maxhp<<24)^((uint64_t)inp->npc.threshold<<32)^((uint64_t)fl_as_int<<32);
    else return inp->npc.inventory^((uint32_t)inp->npc.hp<<16)^((uint32_t)inp->npc.maxhp<<24)^((uint32_t)inp->npc.threshold<<24)^((uint32_t)fl_as_int);}
static Py_hash_t bitset_hash(two_byte_bitset* inp){return inp->bitset;}

static PyObject* do_action_py(cpy_gamestate* state, PyObject* args){
    parse_result_py* params;

    if (!PyArg_ParseTuple(args, "O", &params))
        return NULL;

    if (is_won(state->state)){
        PyErr_SetString(WonError,"Game is already won. Cannot perform actions.");
        return NULL;}
    if (is_over(state->state)){
        PyErr_SetString(OverError,"Game has already been lost. Cannot perform actions.");
        return NULL;}

    if(!PyObject_TypeCheck((PyObject*)params, &action_param)){
        if((PyObject*)params==Py_None){
            params=(parse_result_py*)action_param.tp_alloc(&action_param,0);
            if(params==NULL)
                return NULL;
            params->params.com=2;
            params->params.obj=0;
            params->params.err=0;
        }
        else{
            PyErr_SetString(PyExc_TypeError, "Error: invalid parameter object.");
            return NULL;}}
    parse_result_c params_copy=params->params;
    Textarr_c message=do_action(state->state,&params_copy);
    PyObject* out=(PyObject*)text_stream_from_Textarr_c(message,get_outBuff_startPtr(state->state));
    clearOutBuff(state->state);
    return out;
}

static PyObject* describe_py(cpy_gamestate* state, PyObject* args){
    if (is_won(state->state)){
        PyErr_SetString(WonError,"Game is already won. Nothing to describe.");
        return NULL;}
    if (is_over(state->state)){
        PyErr_SetString(OverError,"Game has already been lost. Nothing to describe.");
        return NULL;}

    Textarr_c message=describe(state->state);
    PyObject* out=(PyObject*)text_stream_from_Textarr_c(message,get_outBuff_startPtr(state->state));
    clearOutBuff(state->state);
    return out;
}

static PyObject* FreeHuman_py(cpy_gamestate* state, PyObject* args){
    char buff[16]={0};
    Textarr_c message=FreeHuman(state->state,buff);
    PyObject* out=(PyObject*)text_stream_from_Textarr_c(message,buff);
    return out;
}

static PyObject* player_hp_as_str(cpy_gamestate* state, PyObject* args){
    char buff[7];
    get_player_hp(state->state,buff);
    PyObject* out=PyUnicode_FromStringAndSize(buff,buff[5]=='\0'?5:6);
    return out;
}

static PyObject* get_player_inv(cpy_gamestate* state, PyObject* args){
    two_byte_bitset* out=(two_byte_bitset*)inventory.tp_alloc(&inventory,0);
    if(out==NULL)
        return NULL;
    out->bitset=get_player_inventory(state->state);
    return (PyObject*)out;
}

static inline PyObject* make_location(cpy_gamestate* state, uint_fast8_t index){
    Location_py* out=(Location_py*)location.tp_alloc(&location,0);
    if(out==NULL)
        return NULL;
    out->location=get_location(state->state,index);
    Py_INCREF(state);
    out->state=state;
    out->hash=(((uint64_t)out->location.type%16)<<60)
    ^((uint64_t)out->location.north<<55)
    ^((uint64_t)out->location.east<<50)
    ^((uint64_t)out->location.south<<45)
    ^((uint64_t)out->location.west<<40)
    ^((uint64_t)out->location.up<<35)
    ^((uint64_t)out->location.down<<30)
    ^((uint64_t)out->location.npcs<<22)
    ^((uint64_t)out->location.items<<6)
    ^(((size_t)out->location.description)%(1<<6));
    return (PyObject*)out;
}

static PyObject* get_location_obj(cpy_gamestate* state, PyObject* args){// This function is cast to getter as well as binaryfunc, so args could be NULL.
    uint8_t loc_ind = 0;
    if (args && !PyArg_ParseTuple(args, "|B", &loc_ind))
        return NULL;
    // '|' indicates optional arguments, 'B' is unsigned char

    return make_location(state,loc_ind);
}

static PyObject* get_all_npcs(cpy_gamestate* self, PyObject* args){
    PyObject* out=PyTuple_New(8);
    if (out==NULL)
        return NULL;
    for(uint_fast8_t i=0;i<8;++i){
        Npc_py* new=(Npc_py*)npc_obj.tp_alloc(&npc_obj,0);
        if(new==NULL){
            Py_DECREF(out);
            return NULL;}
        new->npc=get_npc(self->state,i);
        PyTuple_SET_ITEM(out,i,(PyObject*)new);}
    return out;
}

static PyObject* get_game_won(cpy_gamestate* self, PyObject* args){
    if(is_won(self->state))
        {Py_RETURN_TRUE;}
    else
        {Py_RETURN_FALSE;}
}

static PyObject* get_game_over(cpy_gamestate* self, PyObject* args){
    if(is_over(self->state))
        {Py_RETURN_TRUE;}
    else
        {Py_RETURN_FALSE;}
}

static PyObject* get_human_freeable(cpy_gamestate* self, PyObject* args){
    if(is_human_freeable(self->state))
        {Py_RETURN_TRUE;}
    else
        {Py_RETURN_FALSE;}
}

static PyMethodDef GameStateMethods[] = {
    {"do_action",       (binaryfunc)do_action_py,      METH_VARARGS, "Performs an action."},
    {"describe",        (binaryfunc)describe_py,        METH_NOARGS,   "Describes the area."},
    {"free_human",      (binaryfunc)FreeHuman_py,       METH_NOARGS,   "Free the human."},
    {"get_player_hp",   (binaryfunc)player_hp_as_str,   METH_NOARGS,   "Returns player HP string."},
    {"get_inventory",   (binaryfunc)get_player_inv,     METH_NOARGS,   "Returns player inventory."},
    {"get_location",    (binaryfunc)get_location_obj,  METH_VARARGS,  "Returns player location (Or location from index identifier)."},
    {"get_npcs",        (binaryfunc)get_all_npcs,       METH_NOARGS,  "Returns a tuple of all the game's npcs."},
    {NULL, NULL, 0, NULL}
};

static PyGetSetDef GameStateAttrs[]={
    {"player_hp",(getter)player_hp_as_str, NULL,"Player HP string."},
    {"inventory",(getter)get_player_inv,   NULL,"Player inventory."},
    {"location", (getter)get_location_obj, NULL,"Player location."},
    {"npcs",     (getter)get_all_npcs,     NULL,"Tuple of all the game's npcs."},
    {"won",      (getter)get_game_won,     NULL,"Boolean value as to whether the game has been won."},
    {"over",     (getter)get_game_over,    NULL,"Boolean value as to whether the game is over."},
    {"freeable", (getter)get_human_freeable,NULL,"Boolean value as to whether the human can be freed."},
    { 0 }
};

static PyObject* get_from_inv(two_byte_bitset* self, PyObject* args){
    PyObject* name_obj;
    if (!PyArg_ParseTuple(args, "O", &name_obj))
        return NULL;
    if (!PyUnicode_Check(name_obj)) {
        PyErr_SetString(PyExc_TypeError, "Received non-string object for attribute getting. This should not be possible.");
        return NULL;}
    const char* name = PyUnicode_AsUTF8(name_obj);
    uint_fast16_t rem=0xFFFF;
    for(uint_fast8_t i=0;i<16 && (rem & (rem-1)) && name[i]!='\0';++i){
        uint_fast16_t sub=0;
        for(uint_fast8_t j=0;j<16;j+=(j==2 || j==4)?2:1){
            if(full_enum[j+16][i]==name[i] || full_enum[j+16][i]==name[i]+32 || full_enum[j+48][i]==name[i] || full_enum[j+48][i]==name[i]+32 || full_enum[j+64][i]==name[i] || full_enum[j+64][i]==name[i]+32)
                sub|=1<<j;}
        rem&=sub;}
    if(rem & (rem-1)){
        PyErr_Format(PyExc_AttributeError,"Error: \"%s\" does not match any of the known attributes.\nKnown attributes: \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", and \"%s\".",
            name,full_enum[16],full_enum[17],full_enum[18],full_enum[19],full_enum[20],full_enum[21],full_enum[22],full_enum[23],full_enum[24],full_enum[25],full_enum[26],full_enum[27],full_enum[28],full_enum[29],full_enum[30],full_enum[31],
            full_enum[48],full_enum[49],full_enum[50],full_enum[51],full_enum[52],full_enum[53],full_enum[54],full_enum[55],full_enum[56],full_enum[57],full_enum[58],full_enum[59],full_enum[60],full_enum[61],full_enum[62],full_enum[63],
            full_enum[64],full_enum[65],full_enum[66],full_enum[67],full_enum[68],full_enum[69],full_enum[70],full_enum[71],full_enum[72],full_enum[73],full_enum[74],full_enum[75],full_enum[76],full_enum[77],full_enum[78],full_enum[79]);
        return NULL;}
    if(rem==APPLE || rem==HEALTH_POTION)
        return PyLong_FromUnsignedLong(rem==APPLE<<1?(self->bitset&6)>>1:(self->bitset&24)>>3);

    if(rem&self->bitset)
        Py_RETURN_TRUE;
    Py_RETURN_FALSE;
}

static PyObject* get_inv_from_npc(Npc_py* self, void* closure){(void)closure;
    two_byte_bitset* out=(two_byte_bitset*)inventory.tp_alloc(&inventory,0);
    if(out==NULL)
        return NULL;
    out->bitset=self->npc.inventory;
    return (PyObject*)out;}

static PyObject* get_hp_from_npc(Npc_py* self, void* closure){(void)closure;
    return PyLong_FromUnsignedLong((unsigned long) self->npc.hp);}

static PyObject* get_maxhp_from_npc(Npc_py* self, void* closure){(void)closure;
    return PyLong_FromUnsignedLong((unsigned long) self->npc.maxhp);}

static PyObject* get_avo_from_npc(Npc_py* self, void* closure){(void)closure;
    return PyFloat_FromDouble((double) self->npc.avo);}

static PyObject* get_thr_from_npc(Npc_py* self, void* closure){(void)closure;
    return PyLong_FromUnsignedLong((unsigned long) self->npc.threshold);}

static PyGetSetDef npc_getters[]={
    {"inventory",(getter)get_inv_from_npc,  NULL,"Get npc's inventory as an inventory object."},
    {"hp",       (getter)get_hp_from_npc,   NULL,"Get npc's hp as an int."},
    {"maxhp",    (getter)get_maxhp_from_npc,NULL,"Get npc's hp as an int."},
    {"avo",      (getter)get_avo_from_npc,  NULL,"Get npc's chance to dodge an attack."},
    {"threshold",(getter)get_thr_from_npc,  NULL,"Get npc's threshold for being eaten, before they fight back, as an int."},
    { 0 }
};

static PyObject* get_type_from_loc(Location_py* self, void* closure){(void)closure;
    return PyUnicode_FromString(type_enum[self->location.type]);}

static PyObject* get_north_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.north==0)
        Py_RETURN_NONE;
    return make_location(self->state,self->location.north);}

static PyObject* get_east_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.east==0)
        Py_RETURN_NONE;
    return make_location(self->state,self->location.east);}

static PyObject* get_south_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.south==0)
        Py_RETURN_NONE;
    return make_location(self->state,self->location.south);}

static PyObject* get_west_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.west==0)
        Py_RETURN_NONE;
    return make_location(self->state,self->location.west);}

static PyObject* get_up_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.up==0)
        Py_RETURN_NONE;
    return make_location(self->state,self->location.up);}

static PyObject* get_down_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.down==0)
        Py_RETURN_NONE;
    return make_location(self->state,self->location.down);}

static PyObject* get_npcs_from_loc(Location_py* self, void* closure){(void)closure;
    if(self->location.npcs==0)
        return PyTuple_New(0);
    #ifdef __GNUC__
        PyObject* out=PyTuple_New(__builtin_popcount(self->location.npcs));
    #else
        PyErr_WarnEx(PyExc_RuntimeWarning,"Npc tuple length will be capped at 2 due to a missing function.",2)
        PyObject* out=PyTuple_New(((self->location.npcs)&(self->location.npcs-1)!=0)+1);
    #endif
    if(out==NULL)
        return NULL;
    uint_fast8_t j=0;
    for(uint8_t i=0;i<8;++i){
        if(self->location.npcs & (1<<i)){
            Npc_py* new=(Npc_py*)npc_obj.tp_alloc(&npc_obj,0);
            if(new==NULL){
                Py_DECREF(out);
                return NULL;}
            new->npc=get_npc(self->state->state,i);
            PyTuple_SET_ITEM(out,j,(PyObject*)new);
            ++j;
            #ifndef __GNUC__
            if(j>1)
                return out;
            #endif
        }}
    return out;
}

static PyObject* get_items_from_loc(Location_py* self, void* closure){(void)closure;
    two_byte_bitset* out=(two_byte_bitset*)inventory.tp_alloc(&inventory,0);
    if(out==NULL)
        return NULL;
    out->bitset=self->location.items;
    return (PyObject*)out;}

static PyObject* get_loc_desc(Location_py* self){
    return PyUnicode_FromString(self->location.description);}

static PyObject* get_loc_desc_clo(Location_py* self, void* closure){(void)closure;
    return PyUnicode_FromString(self->location.description);}

static PyObject* get_loc_parent(Location_py* self, void* closure){(void)closure;
    Py_INCREF(self->state);
    return (PyObject*)self->state;}

static PyGetSetDef location_getters[]={
    {"type", (getter)get_type_from_loc, NULL,      "Get the location type as a string."},
    {"north",(getter)get_north_from_loc,NULL,      "Get the north location using the parent gamestate object."},
    {"east", (getter)get_east_from_loc, NULL,      "Get the east location using the parent gamestate object."},
    {"south",(getter)get_south_from_loc,NULL,      "Get the south location using the parent gamestate object."},
    {"west", (getter)get_west_from_loc, NULL,      "Get the west location using the parent gamestate object."},
    {"up",   (getter)get_up_from_loc,   NULL,      "Get the above location using the parent gamestate object."},
    {"down", (getter)get_down_from_loc, NULL,      "Get the below location using the parent gamestate object."},
    {"npcs",       (getter)get_npcs_from_loc, NULL,"Get a tuple of npcs in a location using the parent gamestate object."},
    {"items",      (getter)get_items_from_loc,NULL,"Get an inventory object containing all the items on the floor in the location."},
    {"description",(getter)get_loc_desc_clo,  NULL,"Get the location description as a string."},
    {"parent",     (getter)get_loc_parent,    NULL,"Get the mutable gamestate from which the location was taken."},
    { 0 }
};

static void textarr_dealloc(Textarr_py* to_del){
    if(to_del->buff!=NULL)free(to_del->buff);
    if(to_del->arr!=NULL)free(to_del->arr);
    if(to_del->sleeps!=NULL)free(to_del->sleeps);
    text_stream.tp_free(to_del);
}

static PyObject* inv_iter(two_byte_bitset* self){
    PyObject* out=PyTuple_New(8);
    if(out==NULL)
        return NULL;

    PyObject* longa=PyLong_FromUnsignedLong(((self->bitset&2)==2)|(((self->bitset&4)==4)*2));
    PyObject* longb=PyLong_FromUnsignedLong(((self->bitset&010)==010)|(((self->bitset&020)==020)*2));
    if(longa==NULL || longb==NULL){
        Py_DECREF(out);
        Py_XDECREF(longa);
        Py_XDECREF(longb);
        return NULL;}
    PyTuple_SET_ITEM(out,1,longa);
    PyTuple_SET_ITEM(out,3,longb);

    PyTuple_SET_ITEM(out,0,self->bitset&01? Py_True:Py_False);
    PyTuple_SET_ITEM(out,2,self->bitset&04? Py_True:Py_False);
    PyTuple_SET_ITEM(out,4,self->bitset&020? Py_True:Py_False);
    for(uint_fast8_t i=5;i<16;++i)
        PyTuple_SET_ITEM(out,i,self->bitset&(1<<i)? Py_True:Py_False);
    PyObject* ret=PyObject_GetIter(out);
    Py_DECREF(out);
    return ret;
}

static PyTypeObject inventory={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.inventory",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(two_byte_bitset),
    .tp_hash=(hashfunc)bitset_hash,
    .tp_getattro=(getattrofunc)get_from_inv,
    .tp_iter=(getiterfunc)inv_iter,
};

static PyTypeObject npc_obj={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.npc_obj",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Npc_py),
    .tp_hash=(hashfunc)npc_hash,
    .tp_getset=npc_getters,
};

static PyTypeObject location={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.location",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Location_py),
    .tp_dealloc=(destructor)location_dealoc,
    .tp_hash=(hashfunc)location_hash,
    .tp_str=(reprfunc)get_loc_desc,
    .tp_getset=location_getters,
};

static PyTypeObject text_stream={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.text_stream",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Textarr_py),
    .tp_dealloc=(destructor)textarr_dealloc,
    .tp_repr=(reprfunc)text_stream_repr,
    .tp_hash=(hashfunc)Textarr_hash,
    .tp_str=(reprfunc)text_stream_to_PyString,
    .tp_iter=(getiterfunc)text_stream_iter,
};

static PyTypeObject action_param={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.action_param",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(parse_result_py),
    .tp_repr=(reprfunc)param_repr,
    .tp_hash=(hashfunc)parse_result_hash,
    .tp_getset=param_getters,
};

static PyTypeObject coreGame={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.game",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize = sizeof(cpy_gamestate),
    .tp_dealloc=(destructor)game_dealoc,
    .tp_methods=GameStateMethods,
    .tp_getset=GameStateAttrs,
    .tp_new=game_alloc,
};

static struct PyModuleDef mysterious_food_building_module = {
    PyModuleDef_HEAD_INIT,
    "mysterious_food_building",   // Module name
    "A module to allow the core game functions to be usable from within Python to allow further prototyping to be done in python without having to rewrite my C++ code in python.\n",      // Module docstring
    -1,        // Size of per-interpreter state
};

PyMODINIT_FUNC PyInit_mysterious_food_building() {
    if (PyType_Ready(&coreGame) < 0 || PyType_Ready(&action_param) < 0 || PyType_Ready(&text_stream) < 0 || PyType_Ready(&location) < 0 || PyType_Ready(&npc_obj) < 0 || PyType_Ready(&inventory) < 0)
        return NULL;
    PyObject* out=PyModule_Create(&mysterious_food_building_module);

    FinishedBaseError = PyErr_NewException("mysterious_food_building.GameFinishedError", PyExc_Exception, NULL);
    if(FinishedBaseError==NULL) return NULL;
    WonError = PyErr_NewException("mysterious_food_building.GameWonError", FinishedBaseError, NULL);
    if(WonError==NULL) return NULL;
    OverError = PyErr_NewException("mysterious_food_building.GameOverError", FinishedBaseError, NULL);
    if(OverError==NULL) return NULL;

    for(uint8_t i=0;i<42;++i){
        if(i>=10 && i<40)
            continue;
        parse_result_py* command=(parse_result_py*)action_param.tp_alloc(&action_param,0);
        if(command==NULL)goto error;
        command->params.com=i;
        command->params.obj=0;
        command->params.err=1;
        PyObject_SetAttrString(out, command_enum[i], (PyObject*)command);
        if(i<10){
            PyObject_SetAttrString(out, command_enum[i+10], (PyObject*)command);
            PyObject_SetAttrString(out, command_enum[i+20], (PyObject*)command);
            PyObject_SetAttrString(out, command_enum[i+30], (PyObject*)command);}
        }
    PyObject_SetAttrString(out, "game", (PyObject*)&coreGame);

    return out;

    error:
        Py_DECREF(out);
        return NULL;
}