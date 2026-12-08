#pragma once
#include <array.hpp>
#include "item.hpp"
#include "inventory.hpp"

struct RecipeIngredient 
{
    ItemType type;
    int quantity;
};

struct Recipe 
{
    std::string name;
    std::string description;
    ItemType result;
    int result_quantity;
    Designar::DynArray<RecipeIngredient> ingredients;
};

class CraftingManager 
{
private:
    Designar::DynArray<Recipe> recipes;
    
public:
    CraftingManager();
    void load_default_recipes();
    
    const Designar::DynArray<Recipe>& get_recipes() const { return recipes; }
    int recipe_count() const { return recipes.size(); }
    const Recipe* get_recipe(int index) const;
    
    bool can_craft(const Inventory& inv, int recipe_index) const;
    bool craft(Inventory& inv, int recipe_index) const;
    
    void add_recipe(const Recipe& r) { recipes.append(r); }
    void remove_recipe(int index);
    void clear_recipes() { recipes.clear(); }
};