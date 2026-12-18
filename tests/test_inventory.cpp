#include "test_framework.hpp"
#include "inventory.hpp"
#include "item.hpp"

// ===== Happy path =====

TEST(inv_empty_constructor) {
    Inventory inv(6);
    CHECK_EQ(inv.total_slots(), 6u);
    CHECK_EQ(inv.used_slots(), 0u);
    CHECK_EQ(inv.count_item(ItemType::STONE), 0);
    CHECK_EQ(inv.count_item(ItemType::NONE), 0);
}

TEST(inv_add_simple) {
    Inventory inv(6);
    int added = inv.add_item(ItemType::STONE, 5);
    CHECK_EQ(added, 5);
    CHECK_EQ(inv.count_item(ItemType::STONE), 5);
    CHECK_EQ(inv.used_slots(), 1u);
}

TEST(inv_add_spills_to_multiple_stacks) {
    Inventory inv(6);
    // STONE max_stack = 30
    int added = inv.add_item(ItemType::STONE, 70);
    CHECK_EQ(added, 70);
    CHECK_EQ(inv.count_item(ItemType::STONE), 70);
    CHECK_EQ(inv.used_slots(), 3u);   // 30 + 30 + 10
}

TEST(inv_remove_simple) {
    Inventory inv(6);
    inv.add_item(ItemType::STONE, 10);
    CHECK_EQ(inv.remove_item(ItemType::STONE, 3), 3);
    CHECK_EQ(inv.count_item(ItemType::STONE), 7);
}

TEST(inv_count_item_multiple_slots) {
    Inventory inv(6);
    inv.add_item(ItemType::STONE, 30);
    inv.add_item(ItemType::WOOD_BRANCH, 10);
    inv.add_item(ItemType::STONE, 20);
    CHECK_EQ(inv.count_item(ItemType::STONE), 50);
    CHECK_EQ(inv.count_item(ItemType::WOOD_BRANCH), 10);
    CHECK_EQ(inv.count_item(ItemType::BERRY), 0);
}

TEST(inv_clear_empties_all) {
    Inventory inv(6);
    inv.add_item(ItemType::STONE, 10);
    inv.add_item(ItemType::WOOD_BRANCH, 5);
    inv.clear();
    CHECK_EQ(inv.used_slots(), 0u);
    CHECK_EQ(inv.count_item(ItemType::STONE), 0);
    CHECK_EQ(inv.count_item(ItemType::WOOD_BRANCH), 0);
}

TEST(inv_free_space_for) {
    Inventory inv(2);
    // STONE max_stack = 30, 2 slots → 60 total
    CHECK_EQ(inv.free_space_for(ItemType::STONE, 10), 10);
    CHECK_EQ(inv.free_space_for(ItemType::STONE, 100), 60);
    inv.add_item(ItemType::STONE, 20);
    CHECK_EQ(inv.free_space_for(ItemType::STONE, 100), 40);   // 10 + 30
}

TEST(inv_set_slot_valid) {
    Inventory inv(6);
    inv.set_slot(0, ItemType::STONE, 5);
    CHECK_EQ(inv.count_item(ItemType::STONE), 5);
    CHECK_EQ(inv.used_slots(), 1u);
}

// ===== Edge cases =====

TEST(inv_add_zero_returns_zero) {
    Inventory inv(6);
    CHECK_EQ(inv.add_item(ItemType::STONE, 0), 0);
    CHECK_EQ(inv.add_item(ItemType::STONE, -5), 0);
    CHECK_EQ(inv.add_item(ItemType::NONE, 5), 0);
}

TEST(inv_add_when_full_returns_partial) {
    Inventory inv(1);   // 1 solo slot
    // STONE max_stack = 30
    int added = inv.add_item(ItemType::STONE, 50);
    CHECK_EQ(added, 30);   // solo cabe un stack
    CHECK_EQ(inv.count_item(ItemType::STONE), 30);
}

TEST(inv_add_when_full_returns_zero) {
    Inventory inv(1);
    inv.add_item(ItemType::STONE, 30);
    CHECK_EQ(inv.add_item(ItemType::WOOD_BRANCH, 5), 0);
}

TEST(inv_remove_more_than_have) {
    Inventory inv(6);
    inv.add_item(ItemType::STONE, 10);
    CHECK_EQ(inv.remove_item(ItemType::STONE, 50), 10);
    CHECK_EQ(inv.count_item(ItemType::STONE), 0);
    CHECK_EQ(inv.used_slots(), 0u);
}

TEST(inv_remove_from_empty) {
    Inventory inv(6);
    CHECK_EQ(inv.remove_item(ItemType::STONE, 5), 0);
}

TEST(inv_remove_negative_quantity_does_not_add) {
    Inventory inv(6);
    inv.add_item(ItemType::STONE, 10);
    int removed = inv.remove_item(ItemType::STONE, -5);
    CHECK_EQ(removed, 0);
    CHECK_EQ(inv.count_item(ItemType::STONE), 10);
}

TEST(inv_resize_grow) {
    Inventory inv(2);
    inv.add_item(ItemType::STONE, 10);
    inv.resize(5);
    CHECK_EQ(inv.total_slots(), 5u);
    CHECK_EQ(inv.count_item(ItemType::STONE), 10);
}

TEST(inv_resize_shrink_with_data_loss) {
    Inventory inv(3);
    inv.add_item(ItemType::STONE, 10);
    inv.add_item(ItemType::WOOD_BRANCH, 5);
    inv.add_item(ItemType::BERRY, 8);
    inv.resize(1);
    CHECK_EQ(inv.total_slots(), 1u);
    CHECK_EQ(inv.count_item(ItemType::STONE), 10);
    CHECK_EQ(inv.count_item(ItemType::WOOD_BRANCH), 0);
    CHECK_EQ(inv.count_item(ItemType::BERRY), 0);
}

TEST(inv_add_max_stack_one_item) {
    Inventory inv(3);
    // STONE_PICKAXE max_stack = 1
    CHECK_EQ(inv.add_item(ItemType::STONE_PICKAXE, 1), 1);
    CHECK_EQ(inv.add_item(ItemType::STONE_PICKAXE, 1), 1);
    CHECK_EQ(inv.add_item(ItemType::STONE_PICKAXE, 1), 1);
    CHECK_EQ(inv.add_item(ItemType::STONE_PICKAXE, 1), 0);   // lleno
    CHECK_EQ(inv.used_slots(), 3u);
    CHECK_EQ(inv.count_item(ItemType::STONE_PICKAXE), 3);
}

// ===== Attempt to break =====

TEST(inv_set_slot_invalid_index_does_not_crash) {
    Inventory inv(6);
    inv.set_slot(-1, ItemType::STONE, 5);
    inv.set_slot(100, ItemType::STONE, 5);
    inv.set_slot(6, ItemType::STONE, 5);   // == size, out of bounds
    CHECK_EQ(inv.used_slots(), 0u);
}

TEST(inv_constructor_zero_size_does_not_crash) {
    Inventory inv(0);
    CHECK_EQ(inv.total_slots(), 0u);
    CHECK_EQ(inv.add_item(ItemType::STONE, 5), 0);
}

TEST(inv_constructor_negative_size_does_not_crash) {
    Inventory inv(-1);
    CHECK_EQ(inv.total_slots(), 0u);
    CHECK_EQ(inv.add_item(ItemType::STONE, 5), 0);
}

TEST(inv_add_huge_quantity_returns_partial) {
    Inventory inv(2);   // 2 slots * 30 max = 60
    int added = inv.add_item(ItemType::STONE, 999999);
    CHECK_EQ(added, 60);
    CHECK_EQ(inv.count_item(ItemType::STONE), 60);
}