#include "../include/item.hpp"

const ItemDef& get_item_def(ItemType type) 
{
        static const ItemDef defs[] = {
        // nombre, max_stack, hambre, cordura
        { "Nada",           0,  0.0f,  0.0f },           // 0 = NONE
        { "Rama",          20,  0.0f,  0.0f },           // 1 = WOOD_BRANCH
        { "Piedra",        30,  0.0f,  0.0f },           // 2 = STONE
        { "Mora",          50, 15.0f,  5.0f },           // 3 = BERRY
        { "Mango",         10, 30.0f, 10.0f },           // 4 = MANGO
        { "Liana",         15,  0.0f,  0.0f },           // 5 = LIANA
        { "Flor de sueño",  3,  0.0f,  0.0f },           // 6 = DREAM_FLOWER
        { "Pico de piedra", 1,  0.0f,  0.0f },           // 7 = STONE_PICKAXE
        { "Cuchillo",       1,  0.0f,  0.0f },           // 8 = STONE_KNIFE
        { "Lanza de piedra", 1, 0.0f,  0.0f },           // 9 = STONE_SPEAR
        { "Fragmento de alma", 20, 0.0f, 0.0f },         // 10 = SOUL_FRAGMENT
        { "Gema del alma",    1, 0.0f, 0.0f },           // 11 = SOUL_GEM (NEW)
        { "Gema purificada",  1, 0.0f, 0.0f },           // 12 = PURIFIED_SOUL_GEM (NEW)
    };
    return defs[(int)type];
}