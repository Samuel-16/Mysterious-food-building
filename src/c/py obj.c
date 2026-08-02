#include <Python.h>

#include "core_game.h"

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
    long long hash;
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
    out->hash=((out->state.type%16)<<60)
    ^(out->state.north<<55)
    ^(out->state.east<<50)
    ^(out->state.south<<45)
    ^(out->state.west<<40)
    ^(out->state.up<<35)
    ^(out->state.down<<30)
    ^(out->state.npcs<<22)
    ^(out->state.items<<6)
    ^(out->state.description%(1<<6))
    return out;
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
}

static PyTypeObject npc_obj={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.npc_obj",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Npc_py),
}

static PyTypeObject location={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.location",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Location_py),
}

static PyTypeObject text_stream={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.text_stream",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Textarr_py),
    .tp_dealloc=(destructor)textarr_dealloc,
}

static PyTypeObject action_param={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.action_param",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(parse_result_py),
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