#include "../include/backpack.hpp"

Backpack::Backpack() : free_slots(3) {}

bool Backpack::is_tool(ItemType type) const 
{
    return type == ItemType::STONE_PICKAXE
        || type == ItemType::STONE_KNIFE
        || type == ItemType::STONE_SPEAR;
}

bool Backpack::has_tool(ItemType type) const 
{
    if (type == ItemType::STONE_PICKAXE) return tools[0];
    if (type == ItemType::STONE_KNIFE)   return tools[1];
    if (type == ItemType::STONE_SPEAR)   return tools[2];
    return false;
}

bool Backpack::equip_tool(ItemType type) 
{

    if (type == ItemType::STONE_PICKAXE) 
    {
        if (tools[0]) return false;
        tools[0] = true;
        return true;
    }
    if (type == ItemType::STONE_KNIFE) 
    {
        if (tools[1]) return false;
        tools[1] = true;
        return true;
    }
    if (type == ItemType::STONE_SPEAR) 
    {
        if (tools[2]) return false;
        tools[2] = true;
        return true;
    }
    return false;
}

bool Backpack::add_purified_gem(int color) 
{
    if (color < 0 || color > 2) return false;
    if (get_purified_gems() >= 3) return false;
    gems[color]++;
    return true;
}

bool Backpack::remove_purified_gem() 
{
    for (int i = 0; i < 3; ++i) 
    {
        if (gems[i] > 0) 
        {
            gems[i]--;
            return true;
        }
    }
    return false;
}

int Backpack::add_item(ItemType type, int qty) 
{
    return free_slots.add_item(type, qty);
}

int Backpack::remove_item(ItemType type, int qty) 
{
    return free_slots.remove_item(type, qty);
}

int Backpack::count_item(ItemType type) const 
{
    return free_slots.count_item(type);
}

int Backpack::free_space_for(ItemType type, int qty) const 
{
    return free_slots.free_space_for(type, qty);
}

void Backpack::set_free_slot(int index, ItemType type, int qty) 
{
    free_slots.set_slot(index, type, qty);
}

int Backpack::count_any_item(ItemType type) const 
{
    int total = free_slots.count_item(type);
    if (type == ItemType::STONE_PICKAXE && tools[0]) total++;
    if (type == ItemType::STONE_KNIFE   && tools[1]) total++;
    if (type == ItemType::STONE_SPEAR   && tools[2]) total++;
    if (type == ItemType::PURIFIED_SOUL_GEM) total += get_purified_gems();
    return total;
}

void Backpack::clear() 
{
    tools[0] = tools[1] = tools[2] = false;
    gems[0] = gems[1] = gems[2] = 0;
    free_slots.clear();
}