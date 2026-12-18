#pragma once
#include "inventory.hpp"
#include "item.hpp"

class Backpack 
{
private:

    bool tools[3] = {false, false, false};
    int gems[3] = {0, 0, 0};   // 0=rojo, 1=verde, 2=azul
    Inventory free_slots;
    
public:
    Backpack();
    
    // --- Herramientas ---
    bool is_tool(ItemType type) const;
    bool has_tool(ItemType type) const;
    bool equip_tool(ItemType type);          // true si se equipó, false si ya estaba
    
    // --- Gemas ---
    public:
    int get_purified_gems() const { return gems[0] + gems[1] + gems[2]; }
    int get_gem_count(int color) const 
    {
        if (color < 0 || color > 2) return 0;
        return gems[color];
    }
    bool add_purified_gem(int color);
    bool remove_purified_gem();  // quita la primera gema no-cero
    
    // --- Slots libres (fila 2) ---
    int add_item(ItemType type, int qty);
    int remove_item(ItemType type, int qty);
    int count_item(ItemType type) const;
    int free_space_for(ItemType type, int qty) const;
    const Designar::DynArray<InventorySlot>& get_free_slots() const { return free_slots.get_slots(); }
    void set_free_slot(int index, ItemType type, int qty);
    
    // --- Genérico ---
    int count_any_item(ItemType type) const;  // free_slots + tools/gems
    void clear();
};