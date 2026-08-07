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
    const char* buff;
    uint8_t* sleeps;
    Py_hash_t hash;
} Textarr_py;

typedef struct{
    PyObject_HEAD
    Location_c state;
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
static PyTypeObject text_stream;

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

static Textarr_py* text_stream_from_Textarr_c(Textarr_c message,const char const* startPtr){
    Textarr_py* out=(Textarr_py*)text_stream->tp_alloc(text_stream,0); // Allocate and create the new text_stream.
    if (out==NULL) // Check the creation was successfull.
        return NULL;
    if(message.arr[0]==NULL){ // If the parameter was simply an empty Textarr, null the object's onward pointers and return it.
        out->arr=NULL;
        out->sleeps=NULL;
        out->buff=NULL;
        out->hash=0;
        return out;}
    if(message.varStrEnd<=startPtr||message.varStrEnd==NULL) // Check if any text needs to be coppied to a new buffer owend by the python object to preserve it.
        out->buff=NULL; // If not, the buffer does not need to be allocated.
    else{
        size_t bufflen=message.varStrEnd-startPtr;
        out->buff=malloc(bufflen); // Alocate the buffer
        if(out->buff==NULL){ // Check the memory was actually allocated
            out->arr=NULL;
            out->sleeps=NULL;
            Py_DECREF(out); // Dealocation calls free on any non-null pointers.
            return PyErr_NoMemory();}
        memcpy(out->buff,startPtr,bufflen);}
    size_t i;
    for(i=sizeof(char*);message.arr[(i/sizeof(char*))-1]!=NULL&&i<64*sizeof(char*);i+=sizeof(char*)); // Get the size of the null pointer terminated pointer array.
    out->arr=malloc(i); // Allocate the array.
    if(out->arr==NULL){ // Check the memory was actually allocated
        out->sleeps=NULL;
        Py_DECREF(out); // Dealocation calls free on any non-null pointers.
        return PyErr_NoMemory();}
    for(i=0;out->arr[i]!=NULL;++i){
        if(message.arr[i]>=startPtr&&message.arr[i]<=message.varStrEnd)
            out->arr[i]=out->buff+(message.arr[i]-startPtr);
        else
            out->arr[i]=message.arr[i];}
    for(i=1;message.sleeps[i-1]!=NULL&&i<64;++i);
    out->sleeps=malloc(i);
    if(out->sleeps==NULL){
        Py_DECREF(out); // Dealocation calls free on any non-null pointers.
        return PyErr_NoMemory();}
    memcpy(out->sleeps,message->sleeps,i);
    out->hash = 0;

    // Hash the strings in the array
    for (size_t i = 0; out->arr[i] != NULL; ++i) {
        out->hash=(out->hash<<2)^(out->arr[i]);
    }
    return (PyObject*) out;
}

static parse_result_py* get_param_obj(Action com,int8_t obj){
    parse_result_py* self=(parse_result_py*)action_param->tp_alloc(action_param,0);
    if(self=NULL)
        return NULL;
    if (com==ERROR){
        self->params.com=-1;
        self->params.obj=-1;
        self->params.err=2;
        self->hash=((uint32_t))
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

static Py_hash_t parse_result_hash(parse_result_py* inp){return inp->hash;}
static Py_hash_t Textarr_hash(Textarr_py* inp){return inp->hash;}
static Py_hash_t location_hash(Location_py* inp){return sizeof(Py_hash_t)>4?(Py_hash_t)inp->hash:(Py_hash_t)((inp->hash%(1<<32))^(inp->hash/(1<<32)));}  // Check whether Py_hash_t can hold a long long before casting, otherwise assume 32 bit and xor the two components.
static Py_hash_t npc_hash(Npc_py* inp){
    uint32_t fl_as_int;
    memcpy(&fl_as_int,&inp->npc.avo,sizeof(inp->npc.avo)); // Allow the float's representation to be interpreted as an int.
    if(sizeof(Py_hash_t)>4)return inp->inventory^((uint64_t)inp->npc.hp<<16)^((uint64_t)inp->npc.maxhp<<24)^((uint64_t)inp->npc.threshold<<32)^((uint64_t)fl_as_int<<32);
    else return inp->inventory^((uint32_t)inp->npc.hp<<16)^((uint32_t)inp->npc.maxhp<<24)^((uint32_t)inp->npc.threshold<<24)^((uint32_t)fl_as_int);}
static Py_hash_t bitset_hash(two_byte_bitset* inp){return inp->bitset;}

static PyObject* do_action_py(cpy_gamestate* state, parse_result_py params){
    if(PyObject_TypeCheck(obj, &action_param)){
        PyErr_SetString(PyExc_TypeError, "Error: invalid parameter object.")
        return NULL;}
    Textarr_c message=do_action(state->state,params->params);
    PyObject* out=(PyObject*)text_stream_from_Textarr_c(message,get_outBuff_startPtr(state->state));
    clearOutBuff(state->state);
    return out;
}

static PyObject* describe_py(cpy_gamestate* state){
    Textarr_c message=describe(state->state);
    PyObject* out=(PyObject*)text_stream_from_Textarr_c(message,get_outBuff_startPtr(state->state));
    clearOutBuff(state->state);
    return out;
}

static PyObject* FreeHuman_py(cpy_gamestate* state){
    char buff[16]={0};
    Textarr_c message=FreeHuman(state->state,buff);
    PyObject* out=(PyObject*)text_stream_from_Textarr_c(message,buff);
    return out;
}

static PyObject* player_hp_as_str(cpy_gamestate* state){
    char buff[7];
    buff=get_player_hp(state->state,buff);
    PyObject* out=PyUnicode_FromStringAndSize(buff,buff[5]=='\0'?5:6);
    return out;
}

static PyObject* get_player_inv(cpy_gamestate* state){
    two_byte_bitset* out=(two_byte_bitset*)inventory->tp_alloc(inventory,0);
    if(out=NULL)
        return NULL;
    out->bitset=get_player_inventory(state->state);
    return (PyObject*)out;
}

static PyObject* get_location_obj(cpy_gamestate* state,uint_fast8_t loc_ind){
    Location_py* out=(Location_py*)npc_obj->tp_alloc(npc_obj,0);
    if(out=NULL)
        return NULL;
    out->state=get_location(state->state,loc_ind);
    out->hash=(((uint64_t)out->state.type%16)<<60)
    ^((uint64_t)out->state.north<<55)
    ^((uint64_t)out->state.east<<50)
    ^((uint64_t)out->state.south<<45)
    ^((uint64_t)out->state.west<<40)
    ^((uint64_t)out->state.up<<35)
    ^((uint64_t)out->state.down<<30)
    ^((uint64_t)out->state.npcs<<22)
    ^((uint64_t)out->state.items<<6)
    ^(out->state.description%(1<<6))
    return out;
}

static PyObject* get_from_inv(two_byte_bitset* self, PyUnicode_Type* name_obj){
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
        return PyLong_FromUnsignedLong(rem==APPLE<<1?(self.bitset&6)>>1:(self.bitset&24)>>3);

    if(rem&self.bitset)
        Py_RETURN_TRUE;
    Py_RETURN_FALSE;
}

static void textarr_dealloc(Textarr_py* to_del){
    if(to_del->buff!=NULL)free(to_del->buff);
    if(to_del->arr!=NULL)free(to_del->arr);
    if(to_del->sleeps!=NULL)free(to_del->sleeps);
    text_stream.tp_free(to_del);
}

static PyTypeObject inventory={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.inventory",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(two_byte_bitset),
    .tp_hash=(hashfunc)bitset_hash,
    .tp_getattro=(getattrofunc)get_from_inv,
}

static PyTypeObject npc_obj={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.npc_obj",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Npc_py),
    .tp_hash=(hashfunc)npc_hash,
}

static PyTypeObject location={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.location",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Location_py),
    .tp_hash=(hashfunc)location_hash,
}

static PyTypeObject text_stream={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.text_stream",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Textarr_py),
    .tp_dealloc=(destructor)textarr_dealloc,
    .tp_hash=(hashfunc)Textarr_hash,
}

static PyTypeObject action_param={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.action_param",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(parse_result_py),
    .tp_hash=(hashfunc)parse_result_hash,
}

static PyTypeObject coreGame={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.game",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize = sizeof(cpy_gamestate),
    .tp_dealloc=(destructor)game_dealoc,
}

static struct PyModuleDef mysterious_food_building_module = {
    PyModuleDef_HEAD_INIT,
    "mysterious_food_building",   // Module name
    "A module to allow the core game functions to be usable from within Python to allow further prototyping to be done in python without having to rewrite my C++ code in python.\n",      // Module docstring
    -1,        // Size of per-interpreter state
};

PyMODINIT_FUNC mysterious_food_building_init_func() {
    if (PyType_Ready(&OmniType) < 0)
        return NULL;
    PyObject* out=PyModule_Create(&hellomodule);

    return out;
}