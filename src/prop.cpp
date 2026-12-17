#include "../include/prop.hpp"

const PropConfig& get_prop_config(PropType type) 
{
    // Índice = orden del enum
    static const PropConfig configs[] = {
        // days, harvest, resource, radius
        { 2.0f, 3, "rama",          20.0f },  // TREE
        { 4.5f, 5, "mango",         25.0f },  // MANGO_TREE
        { 3.0f, 2, "liana",         22.0f },  // LIANA_TREE
        { 0.0f, 0, "",               5.0f },  // FLOWER
        { 0.0f, 1, "flor de sueno",  6.0f },  // DREAM_FLOWER
        { 0.0f, 1, "piedra",        25.0f },  // STONE
        { 3.0f, 2, "piedra",        35.0f },  // LARGE_ROCK
        { 2.0f, 1, "mora",          15.0f },  // BERRY_BUSH
        { 0.0f, 0, "",              50.0f },  // HOUSE
        { 0.0f, 0, "",              30.0f },  // ALTAR
        { 0.0f, 0, "",              10.0f },  // DREAM_PORTAL
        { 0.0f, 0, "",              15.0f },  // ELDER
        { 0.0f, 0, "",              25.0f },  // TEMPLE_LOCK
        { 0.0f, 0, "",              20.0f },  // PILA 
        { 0.0f, 0, "",              25.0f },  // WALL
    };
    return configs[(int)type];
}

ItemType prop_type_to_item(PropType type) 
{
    switch (type) 
    {
        case PropType::TREE:         return ItemType::WOOD_BRANCH;
        case PropType::MANGO_TREE:   return ItemType::MANGO;
        case PropType::LIANA_TREE:   return ItemType::LIANA;
        case PropType::STONE:        return ItemType::STONE;
        case PropType::LARGE_ROCK:   return ItemType::STONE;
        case PropType::BERRY_BUSH:   return ItemType::BERRY;
        case PropType::DREAM_FLOWER: return ItemType::DREAM_FLOWER;
        default:                     return ItemType::NONE;
    }
}