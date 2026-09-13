import sys
from time import sleep
from random import random as ran
import mysterious_food_building

#Item enum
WOOD_SWORD,APPLE,APPLES,HEALTH_POTION,TWO_HEALTH_POTIONS,CHAIR,STAIRCASE,KNIFE,RESTAURANT,BONE,RUSTED_SWORD,NORMAL_SWORD,STEEL_SWORD,COIN,BRUSH,LEVER=1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768
item_enum={1:"wood sword",2:"apple",4:"Apples",8:"health potion",16:"Health Potionx2",32:"chair",64:"staircase",128:"knife",256:"restaurant",512:"bone",1024:"rusted sword",2048:"normal sword",4096:"steel sword",8192:"coin",16384:"brush",32768:"lever"}
jp_item_enum={1:"林の刀",2:"りんご",4:"Apples",8:"治癒薬",16:"Health Potionx2",32:"椅子",64:"階段",128:"包丁",256:"食堂",512:"骨",1024:"錆びた剣",2048:"普通の剣",4096:"鋼の剣",8192:"硬貨",16384:"刷子",32768:"レバー"}
jp_item_enum_2={1:"林の剣",2:"林檎",4:"Apples",8:"体力ポーシ",16:"Health Potionx2",32:"チェア",64:"段々",128:"ナイフ",256:"レストラン",512:"ボーン",1024:"錆びた刀",2048:"普通の刀",4096:"鋼の刀",8192:"コイン",16384:"ブラシ",32768:"てこ"}
#npc enum
MAID,GUARD,VISCOUNT,ORC,CHEF,HUMAN,TREE,FAMILY_MEMBER=1,2,4,8,16,32,64,128
npc_enum={1:"maid",2:"guard",4:"viscount",8:"orc",16:"chef",32:"human",64:"tree",128:"family member"}
jp_npc_enum={1:"メイド",2:"守衛",4:"子爵",8:"鬼",16:"コック",32:"人間",64:"木",128:"家の人"}
#npc/item enum
NORTH,EAST,SOUTH,WEST,UP,DOWN,LEFT,RIGHT=8,9,10,11,12,13,14,15
full_enum=tuple(npc_enum.values())+("north","east","south","west","up","down","left","right")+tuple(item_enum.values())+\
tuple(jp_npc_enum.values())+("北","東","南","西","上","下","左","右")+tuple(jp_item_enum.values())+tuple(jp_item_enum_2.values())
hp_enum=(48,6,12,4,40,52,-48,2)+(0,)*8+(\
-56,3,0,16,0,1,0,-60,0,-2,-72,-96,0,0,-1,0)

#Type enum
ROOM,CLEARING,CORRIDOR,PRISON,BEDROOM,COURTROOM,FOREST,VILLAGE,BASEMENT,TREASURY,DINETTE,ART_ROOM,CAVE,HALL=0,1,2,3,4,5,6,7,8,9,10,11,12,13
type_enum=("room","clearing","corridor","prison","bedroom","courtroom","forest","village","basement","treasury","dinette","art room","cave","hall")
jp_type_enum=("部屋","開墾",   "廊下",    "刑務所", "寝室",    "公判廷",    "森",    "村",      "地下室",   "金庫",    "食堂",    "美術室",   "空洞", "会館")
#Action enum
GO,GET,DROP,FIGHT,MEET,EAT,SWING,QUIT,RESET,HELP=0,1,2,3,4,5,6,7,8,9
command_enum=("GO","GET", "DROP", "FIGHT", "MEET", "EAT", "SWING", "QUIT", "RESET", "HELP",\
           "VISIT","LIFT","THROW","HIT",  "CHECK", "SWALL","USE",  "EXIT", "RESTA", "HINT",\
              "行","取",   "落",   "戦",     "合",   "食",   "振",    "辞",   "リ",    "助",\
              "訪","拾",   "投",   "当",     "見",   "飲",   "使",    "出",   "再",    "仄",\
"SAVE","セ")

commands_2d=(*((*(getattr(getattr(mysterious_food_building,i),j)for j in full_enum),)for i in command_enum[:QUIT]),)+(*((getattr(mysterious_food_building,i))for i in command_enum[QUIT:11]+("SAVE",)),)
commands_com=(*((getattr(mysterious_food_building,i))for i in command_enum),)

class parse_result():
  obj=-1
  com=-1
  err=2

def parse_com_check(arr,enum=None) -> int:
  "return signed char; positive if a valid command was detected, otherwise -1."
  for i in range(len(arr)):
    if arr[i]=="" and ((not hasattr(enum, '__getitem__'))or enum[i]!=""): # This will become a check to see if a null character has been reached.
      return i
  return -1

def parse(inp_str) -> parse_result:
  "Parse user input."
  out=parse_result()
  
  command_enum_cpy=list(command_enum) # Coppying the array may require multiple commands
  
  i=0
  while i < len(inp_str):
    # <Return if null-turminator will go here>
    for j in range(len(command_enum_cpy)):
      if (command_enum_cpy[j]!="")and inp_str[i].upper()==command_enum_cpy[j][0]:command_enum_cpy[j]=command_enum_cpy[j][1:] # This will be pointer incrementation
    i+=1
    out.com=parse_com_check(command_enum_cpy)
    if out.com!=-1:break
  if i>=len(inp_str) and  out.com==-1:return None # Line might be removed in other implementations.
  out.err=1
  
  objs=list(full_enum) # Coppying the array may require multiple commands
  i=i if out.com<20 else 0
  out.com=(out.com%10)if out.com<40 else 10
  
  while i < len(inp_str):
    # <Return if null-turminator will go here>
    for j in range(len(objs)):
      if (objs[j]!="")and inp_str[i].lower()==objs[j][0]:objs[j]=objs[j][1:] # This will be pointer incrementation
    i+=1
    out.obj=parse_com_check(objs,full_enum)
    if out.obj!=-1:break
  if i>=len(inp_str) and out.obj==-1:return commands_com[out.com] # Line might be removed in other implementations.
  out.err=0

  out.obj=(out.obj-16 if out.obj>=64 else out.obj)%32
  return commands_2d[out.com][out.obj] if out.err==0 else (commands_com[out.com]if out.err else None)

if __name__=="__main__":
  print("You are on an adventure to find a source of nourishment, and have entered a strange building you have found in the forest.")
  print("Available commands are: GET, DROP, GO, FIGHT, MEET, EAT, QUIT, RESET, and HELP.\n")

  game=mysterious_food_building.game()

  print(game.describe())
  command=input("What will you do? >")
  action=parse(command)
  while not game.over:
    print(game.do_action(action))
    command=input("HP: "+game.player_hp+" >")
    action=parse(command)
