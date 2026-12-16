#include "../include/crafting.hpp"

// Helper interno: construye un Recipe con lista de ingredientes
static Recipe make_recipe(const char* name, const char* description, ItemType result, int result_qty,
                          std::initializer_list<RecipeIngredient> ingredients)
{                  
    Recipe r;
    r.name = name;
    r.description = description;
    r.result = result;
    r.result_quantity = result_qty;
    for (const auto& ing : ingredients) r.ingredients.append(ing);
    return r;
}

CraftingManager::CraftingManager() 
{
    load_default_recipes();
}

void CraftingManager::load_default_recipes() 
{
    recipes.clear();
    
    recipes.append(make_recipe(
        "Pico de piedra",
        "Permite extraer piedras de rocas grandes.",
        ItemType::STONE_PICKAXE, 1,
        { {ItemType::STONE, 3}, {ItemType::WOOD_BRANCH, 2} }
    ));
    
    recipes.append(make_recipe(
        "Cuchillo de piedra",
        "Herramienta base para futuras recetas.",
        ItemType::STONE_KNIFE, 1,
        { {ItemType::STONE, 2}, {ItemType::WOOD_BRANCH, 1} }
    ));

    recipes.append(make_recipe(
        "Lanza de piedra",
        "Arma fuerte. Golpea duro pero lento.",
        ItemType::STONE_SPEAR, 1,
        { {ItemType::STONE, 2}, {ItemType::WOOD_BRANCH, 2} }
    ));
}

const Recipe* CraftingManager::get_recipe(int index) const 
{
    if (index < 0 || index >= recipes.size()) return nullptr;
    return &recipes[index];
}

bool CraftingManager::can_craft(const Inventory& inv, int recipe_index) const 
{
    const Recipe* r = get_recipe(recipe_index);
    if (!r) return false;
    for (const auto& ing : r->ingredients) 
    {
        if (inv.count_item(ing.type) < ing.quantity) return false;
    }
    // Comprobar espacio para el resultado
    int free = inv.free_space_for(r->result, r->result_quantity);
    if (free < r->result_quantity) return false;
    return true;
}

bool CraftingManager::craft(Inventory& inv, int recipe_index) const 
{
    if (!can_craft(inv, recipe_index)) return false;
    const Recipe* r = get_recipe(recipe_index);
    
    // Consumir ingredientes
    for (const auto& ing : r->ingredients) 
    {
        inv.remove_item(ing.type, ing.quantity);
    }
    // Añadir resultado
    inv.add_item(r->result, r->result_quantity);
    return true;
}

void CraftingManager::remove_recipe(int index) 
{
    if (index < 0 || index >= recipes.size()) return;
    // Designar::DynArray no tiene remove directo; reconstruir
    Designar::DynArray<Recipe> new_recipes;
    for (int i = 0; i < recipes.size(); ++i) 
    {
        if (i != index) new_recipes.append(recipes[i]);
    }
    recipes = new_recipes;
}