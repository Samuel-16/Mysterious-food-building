#include <stdint.h> // For better practice int types.

// Set datatype names. to avoid needing to type longer names repeatedly.
typedef uint8_t byte;  // A byte will be a one byte positive integer.
typedef uint_fast8_t ibyte;  // An ibyte will be at least a one-byte positive integer.
typedef uint_least16_t word; // A word will be a two byte positive integer.
 
// A structure to be returned from the parse meathod.
;typedef struct{
    int_least8_t obj;//Corrisponds with an item in the full_enum.
    int_least8_t com;//Corrisponds with an item in the command_enum.
    byte err;
}parse_result_c

;typedef struct{
    byte type;
    byte north;
    byte east;
    byte south;
    byte west;
    byte up;
    byte down;
    byte npcs;
    word items;
    const char* description;
    const char* jp_description;
}Location_c

;typedef struct{
    word inventory;
    byte hp;
    byte maxhp;
    float avo;
    byte threshold;
}Npc_c

;typedef struct{
  const char* string;
  byte sleep;
}Text_c

;typedef struct{
  const char* arr[64];
  byte sleeps[64];
  char* varStrEnd;
  byte end;
  uint_least8_t canApp; //bool
}Textarr_c
;