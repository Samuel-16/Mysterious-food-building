#include "core_game_structs.h"

typedef struct game_state game_state;

game_state* new_game();
void free_game_state(game_state* to_del);
void clearOutBuff(game_state* to_clear);
Textarr_c describe(game_state* to_des);
Textarr_c do_action(game_state* to_use, parse_result_c* action);
Textarr_c FreeHuman(game_state* state, char buff[]);
char* get_player_hp(game_state* state, char buff[6]);
word get_player_inventory(game_state* state);
const char* get_outBuff_startPtr(game_state* state);
Location_c get_location(game_state* state,ibyte loc_ind);
Npc_c get_npc(game_state* state,ibyte index);
ibyte is_won(game_state* state);
ibyte is_over(game_state* state);
ibyte is_human_freeable(game_state* state);