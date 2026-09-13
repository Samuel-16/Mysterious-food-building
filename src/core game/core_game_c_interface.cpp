#include "core_game_logic.cpp"
#include "../c/core_game_structs.h"
#include <new>

extern "C"{
    typedef struct game_state game_state;

    game_state* new_game(){
        return new (std::nothrow) game_state;
    }
    void free_game_state(game_state* to_del){
        delete to_del;
    }
    void clearOutBuff(game_state* to_clear){
        to_clear->clearOutBuff();
    }
    Textarr_c describe(game_state* to_des){
        Textarr in=to_des->describe();
        Textarr_c* out=reinterpret_cast<Textarr_c*> (&in);
        return *out;
    }
    Textarr_c do_action(game_state* to_use, parse_result_c* action_c){
        parse_result action;
        if(action_c!=nullptr)
            action=*reinterpret_cast<parse_result*> (action_c);
        Textarr in=to_use->do_action(action);
        Textarr_c* out=reinterpret_cast<Textarr_c*> (&in);
        return *out;
    }
    Textarr_c FreeHuman(game_state* state, char buff[]){
        Textarr in=state->FreeHuman(buff);
        Textarr_c* out=reinterpret_cast<Textarr_c*> (&in);
        return *out;
    }
    char* get_player_hp(game_state* state, char buff[6]){
        return state->get_player_hp(buff);
    }

    word get_player_inventory(game_state* state){
        return state->get_player_inventory();
    }

    const char* get_outBuff_startPtr(game_state* state){
        return state->get_outBuff();
    }

    Location_c get_location(game_state* state,ibyte loc_ind){
        Location out=state->get_location(loc_ind);
        return *reinterpret_cast<Location_c*> (&out);
    }

    Npc_c get_npc(game_state* state,ibyte index){
        Npc out=state->get_npc(index);
        return *reinterpret_cast<Npc_c*> (&out);
    }

    ibyte is_won(game_state* state){
        word flags = state->get_flags();
        return WON;
    }

    ibyte is_over(game_state* state){
        word flags = state->get_flags();
        return OVER;
    }

    ibyte is_human_freeable(game_state* state){
        word flags = state->get_flags();
        return !HUMAN_FREE && !HUMAN_EATEN_BY_ORC && get_location(state,0).east==get_location(state,12).east;
    }
}