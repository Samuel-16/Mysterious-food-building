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
    byte* sleeps;
    Py_hash_t hash;
} Textarr_py;

typedef struct{
    PyObject_HEAD
    Location_c* state;
    Py_hash_t hash;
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

static PyTypeObject text_stream={
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name="mysterious_food_building.text_stream",
    .tp_flags = Py_TPFLAGS_DEFAULT,
    .tp_basicsize=sizeof(Textarr_py),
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