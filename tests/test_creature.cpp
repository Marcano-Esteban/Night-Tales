#include "test_framework.hpp"
#include "creature.hpp"

// ===== Getters por tipo =====

TEST(creature_squirrel_stats) {
    Creature c;
    c.type = CreatureType::SQUIRREL;
    CHECK_NEAR(c.get_radius(), 10.0f, 0.01f);
    CHECK_NEAR(c.get_speed(), 60.0f, 0.01f);
    CHECK_NEAR(c.get_max_hp(), 10.0f, 0.01f);
    CHECK(!c.is_boss());
    CHECK(!c.is_hostile());
    CHECK_EQ(c.get_boss_variant(), 0);
}

TEST(creature_bird_stats) {
    Creature c;
    c.type = CreatureType::BIRD;
    CHECK_NEAR(c.get_radius(), 8.0f, 0.01f);
    CHECK_NEAR(c.get_speed(), 100.0f, 0.01f);
    CHECK_NEAR(c.get_max_hp(), 5.0f, 0.01f);
    CHECK(!c.is_boss());
    CHECK(!c.is_hostile());
}

TEST(creature_shadow_stats) {
    Creature c;
    c.type = CreatureType::SHADOW;
    CHECK_NEAR(c.get_radius(), 18.0f, 0.01f);
    CHECK_NEAR(c.get_speed(), 80.0f, 0.01f);
    CHECK_NEAR(c.get_max_hp(), 30.0f, 0.01f);
    CHECK(!c.is_boss());
    CHECK(c.is_hostile());
    CHECK_NEAR(c.get_melee_damage(), config::SHADOW_ATTACK_DAMAGE, 0.01f);
    CHECK_NEAR(c.get_chase_radius(), config::SHADOW_CHASE_RADIUS, 0.01f);
    CHECK_NEAR(c.get_attack_radius(), config::SHADOW_ATTACK_RADIUS, 0.01f);
}

TEST(creature_iguana_stats) {
    Creature c;
    c.type = CreatureType::IGUANA;
    CHECK_NEAR(c.get_radius(), config::IGUANA_RADIUS, 0.01f);
    CHECK_NEAR(c.get_speed(), config::IGUANA_SPEED, 0.01f);
    CHECK_NEAR(c.get_max_hp(), config::IGUANA_MAX_HP, 0.01f);
    CHECK(!c.is_boss());
    CHECK(c.is_hostile());
    CHECK_NEAR(c.get_melee_damage(), config::IGUANA_MELEE_DAMAGE, 0.01f);
    CHECK_NEAR(c.get_chase_radius(), config::IGUANA_CHASE_RADIUS, 0.01f);
    CHECK_NEAR(c.get_attack_radius(), config::IGUANA_ATTACK_RADIUS, 0.01f);
}

TEST(creature_boss_1_stats) {
    Creature c;
    c.type = CreatureType::BOSS_1;
    CHECK(c.is_boss());
    CHECK(c.is_hostile());
    CHECK_EQ(c.get_boss_variant(), 1);
    CHECK_NEAR(c.get_max_hp(), config::BOSS_1_MAX_HP, 0.01f);
    CHECK_NEAR(c.get_melee_damage(), config::BOSS_1_MELEE_DAMAGE, 0.01f);
    CHECK_NEAR(c.get_tackle_damage(), config::BOSS_1_TACKLE_DAMAGE, 0.01f);
}

TEST(creature_boss_2_stats) {
    Creature c;
    c.type = CreatureType::BOSS_2;
    CHECK_EQ(c.get_boss_variant(), 2);
    CHECK_NEAR(c.get_max_hp(), config::BOSS_2_MAX_HP, 0.01f);
    CHECK_NEAR(c.get_tackle_damage(), config::BOSS_2_TACKLE_DAMAGE, 0.01f);
}

TEST(creature_boss_3_stats) {
    Creature c;
    c.type = CreatureType::BOSS_3;
    CHECK_EQ(c.get_boss_variant(), 3);
    CHECK_NEAR(c.get_max_hp(), config::BOSS_3_MAX_HP, 0.01f);
    CHECK_NEAR(c.get_tackle_damage(), config::BOSS_3_TACKLE_DAMAGE, 0.01f);
}

// ===== CreatureManager: spawn + damage =====

TEST(creature_manager_empty_starts_zero_alive) {
    CreatureManager cm;
    CHECK_EQ(cm.count_alive(), 0);
}

TEST(creature_manager_spawn_boss_increments_count) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    CHECK_EQ(cm.count_alive(), 1);
}

TEST(creature_damage_partial_does_not_kill) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    Creature* c = nullptr;
    for (auto& cr : cm.get_all()) {
        if (cr.type == CreatureType::BOSS_1) { c = &cr; break; }
    }
    CHECK(c != nullptr);
    if (c) {
        bool killed = cm.damage_creature(c, 10.0f);
        CHECK(!killed);
        CHECK(c->is_alive());
        CHECK(c->hp < c->max_hp);
    }
}

TEST(creature_damage_kills_when_hp_zero) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    Creature* c = nullptr;
    for (auto& cr : cm.get_all()) {
        if (cr.type == CreatureType::BOSS_1) { c = &cr; break; }
    }
    if (c) {
        CHECK(c->is_alive());
        bool killed = cm.damage_creature(c, config::BOSS_1_MAX_HP);
        CHECK(killed);
        CHECK(!c->is_alive());
    }
}

// ===== Attempt to break =====

TEST(creature_damage_null_creature_is_safe) {
    CreatureManager cm;
    bool killed = cm.damage_creature(nullptr, 10.0f);
    CHECK(!killed);
}

TEST(creature_damage_dead_creature_returns_false) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    Creature* c = nullptr;
    for (auto& cr : cm.get_all()) {
        if (cr.type == CreatureType::BOSS_1) { c = &cr; break; }
    }
    if (c) {
        cm.damage_creature(c, 9999.0f);   // kill
        bool killed2 = cm.damage_creature(c, 10.0f);   // second hit on dead
        CHECK(!killed2);
    }
}

TEST(creature_damage_zero_does_not_kill) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    Creature* c = nullptr;
    for (auto& cr : cm.get_all()) {
        if (cr.type == CreatureType::BOSS_1) { c = &cr; break; }
    }
    if (c) {
        bool killed = cm.damage_creature(c, 0.0f);
        CHECK(!killed);
        CHECK(c->is_alive());
    }
}

TEST(creature_damage_negative_does_not_crash) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    Creature* c = nullptr;
    for (auto& cr : cm.get_all()) {
        if (cr.type == CreatureType::BOSS_1) { c = &cr; break; }
    }
    if (c) {
        float hp_before = c->hp;
        bool killed = cm.damage_creature(c, -10.0f);
        CHECK(!killed);
        // hp aumenta (comportamiento actual; el test documenta que no crashea)
        CHECK(c->hp > hp_before);
    }
}

TEST(creature_manager_clear_resets_alive_count) {
    CreatureManager cm;
    cm.spawn_boss(CreatureType::BOSS_1, sf::Vector2f(0.0f, 0.0f));
    cm.spawn_boss(CreatureType::BOSS_2, sf::Vector2f(50.0f, 0.0f));
    CHECK_EQ(cm.count_alive(), 2);
    cm.clear();
    CHECK_EQ(cm.count_alive(), 0);
}

TEST(creature_manager_find_attackable_empty_returns_null) {
    CreatureManager cm;
    Creature* c = cm.find_attackable(sf::Vector2f(0.0f, 0.0f), 10.0f);
    CHECK(c == nullptr);
}