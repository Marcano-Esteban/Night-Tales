#include "test_framework.hpp"
#include "crafting.hpp"
#include "inventory.hpp"
#include "item.hpp"

// ===== Happy path =====

TEST(crafting_default_recipes_loaded) {
    CraftingManager cm;
    CHECK(cm.recipe_count() >= 3);
}

TEST(crafting_get_recipe_valid) {
    CraftingManager cm;
    const Recipe* r = cm.get_recipe(0);
    CHECK(r != nullptr);
}

TEST(crafting_can_craft_with_ingredients) {
    CraftingManager cm;
    Inventory inv(6);
    // Receta 0 (Pico de piedra): 3 STONE + 2 WOOD_BRANCH
    inv.add_item(ItemType::STONE, 3);
    inv.add_item(ItemType::WOOD_BRANCH, 2);
    CHECK(cm.can_craft(inv, 0));
}

TEST(crafting_craft_consumes_and_produces) {
    CraftingManager cm;
    Inventory inv(6);
    inv.add_item(ItemType::STONE, 5);
    inv.add_item(ItemType::WOOD_BRANCH, 3);
    CHECK(cm.craft(inv, 0));
    CHECK_EQ(inv.count_item(ItemType::STONE), 2);
    CHECK_EQ(inv.count_item(ItemType::WOOD_BRANCH), 1);
    CHECK_EQ(inv.count_item(ItemType::STONE_PICKAXE), 1);
}

TEST(crafting_remove_recipe_valid) {
    CraftingManager cm;
    int before = cm.recipe_count();
    cm.remove_recipe(0);
    CHECK_EQ(cm.recipe_count(), before - 1);
}

TEST(crafting_clear_recipes) {
    CraftingManager cm;
    cm.clear_recipes();
    CHECK_EQ(cm.recipe_count(), 0);
}

// ===== Edge cases =====

TEST(crafting_cannot_craft_without_ingredients) {
    CraftingManager cm;
    Inventory inv(6);
    CHECK(!cm.can_craft(inv, 0));
    CHECK(!cm.craft(inv, 0));
}

TEST(crafting_cannot_craft_without_space_for_result) {
    CraftingManager cm;
    Inventory inv(2);   // 2 slots
    inv.add_item(ItemType::STONE, 3);
    inv.add_item(ItemType::WOOD_BRANCH, 2);
    // ambos slots ocupados, pico (max_stack 1) no cabe
    CHECK(!cm.can_craft(inv, 0));
}

TEST(crafting_get_recipe_invalid_returns_null) {
    CraftingManager cm;
    CHECK(cm.get_recipe(-1) == nullptr);
    CHECK(cm.get_recipe(100) == nullptr);
    CHECK(cm.get_recipe(cm.recipe_count()) == nullptr);   // == size
}

TEST(crafting_craft_fails_when_missing_ingredients) {
    CraftingManager cm;
    Inventory inv(6);
    // Sin ingredientes
    CHECK(!cm.craft(inv, 0));
    CHECK_EQ(inv.used_slots(), 0u);
}

TEST(crafting_remove_recipe_invalid_does_not_crash) {
    CraftingManager cm;
    int before = cm.recipe_count();
    cm.remove_recipe(-1);
    cm.remove_recipe(100);
    CHECK_EQ(cm.recipe_count(), before);
}

// ===== Attempt to break =====

TEST(crafting_craft_invalid_index_does_not_crash) {
    CraftingManager cm;
    Inventory inv(6);
    CHECK(!cm.craft(inv, -1));
    CHECK(!cm.craft(inv, 100));
}

TEST(crafting_can_craft_invalid_index_does_not_crash) {
    CraftingManager cm;
    Inventory inv(6);
    CHECK(!cm.can_craft(inv, -1));
    CHECK(!cm.can_craft(inv, 100));
}

TEST(crafting_craft_on_zero_slot_inventory_does_not_crash) {
    CraftingManager cm;
    Inventory inv(0);   // sin slots
    // No puede craft nada porque no hay espacio ni ingredientes
    CHECK(!cm.can_craft(inv, 0));
    CHECK(!cm.craft(inv, 0));
}

TEST(crafting_add_custom_recipe_then_count) {
    CraftingManager cm;
    int before = cm.recipe_count();
    Recipe r;
    r.name = "Receta test";
    r.description = "Test";
    r.result = ItemType::STONE;
    r.result_quantity = 1;
    cm.add_recipe(r);
    CHECK_EQ(cm.recipe_count(), before + 1);
}