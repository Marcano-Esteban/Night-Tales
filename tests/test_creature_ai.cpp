#include "test_framework.hpp"
#include "creature_ai.hpp"

// Helper: crea un Creature con tipo y estado dados
static Creature make_creature(CreatureType type, CreatureState state) {
    Creature c;
    c.type = type;
    c.state = state;
    c.max_hp = c.get_max_hp();
    c.hp = c.max_hp;
    return c;
}

static ai::AIContext ctx_at(float dist) {
    ai::AIContext ctx;
    ctx.dist_to_player = dist;
    return ctx;
}

// ============================================================
// BOSS
// ============================================================

TEST(ai_boss_idle_to_chase_when_close) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::IDLE);
    auto ctx = ctx_at(100.0f);   // < BOSS_CHASE_RADIUS (350)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

TEST(ai_boss_idle_to_wander_when_timer_expired) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::IDLE);
    c.state_timer = 0.0f;
    auto ctx = ctx_at(500.0f);   // > chase radius
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::WANDER);
}

TEST(ai_boss_idle_stays_idle) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::IDLE);
    c.state_timer = 2.0f;
    auto ctx = ctx_at(500.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::IDLE);
}

TEST(ai_boss_chase_to_attack_when_in_melee_range) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::CHASE);
    auto ctx = ctx_at(30.0f);   // < BOSS_MELEE_RANGE (40)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::ATTACK);
}

TEST(ai_boss_chase_to_tackle_prep_when_in_range_and_cooldown_ok) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::CHASE);
    c.tackle_cooldown = 0.0f;
    auto ctx = ctx_at(150.0f);   // en tackle range (80-200)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::TACKLE_PREP);
}

TEST(ai_boss_chase_stays_chase_when_tackle_on_cooldown) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::CHASE);
    c.tackle_cooldown = 2.0f;   // activo
    auto ctx = ctx_at(150.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

TEST(ai_boss_chase_to_idle_when_player_far_away) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::CHASE);
    auto ctx = ctx_at(600.0f);   // > chase * 1.5
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::IDLE);
}

TEST(ai_boss_attack_to_chase_when_player_far) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::ATTACK);
    auto ctx = ctx_at(80.0f);   // > melee * 1.5 (60)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

TEST(ai_boss_tackle_prep_to_jump_when_timer_expired) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::TACKLE_PREP);
    c.tackle_timer = 0.0f;
    auto ctx = ctx_at(150.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::TACKLE_JUMP);
}

TEST(ai_boss_tackle_prep_stays_when_timer_active) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::TACKLE_PREP);
    c.tackle_timer = 0.3f;
    auto ctx = ctx_at(150.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::TACKLE_PREP);
}

TEST(ai_boss_tackle_jump_to_chase_when_timer_expired) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::TACKLE_JUMP);
    c.tackle_timer = 0.0f;
    c.tackle_target = sf::Vector2f(100.0f, 100.0f);
    c.position = sf::Vector2f(0.0f, 0.0f);
    auto ctx = ctx_at(150.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

TEST(ai_boss_aggro_disabled_stays_idle) {
    Creature c = make_creature(CreatureType::BOSS_1, CreatureState::CHASE);
    c.boss_aggro_enabled = false;
    auto ctx = ctx_at(50.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::IDLE);
}

// ============================================================
// SHADOW (hostile)
// ============================================================

TEST(ai_shadow_idle_to_chase_when_close) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::IDLE);
    auto ctx = ctx_at(100.0f);   // < SHADOW_CHASE_RADIUS (300)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

TEST(ai_shadow_idle_to_wander_when_timer_expired) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::IDLE);
    c.state_timer = 0.0f;
    auto ctx = ctx_at(500.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::WANDER);
}

TEST(ai_shadow_chase_to_attack_when_in_range) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::CHASE);
    auto ctx = ctx_at(30.0f);   // < SHADOW_ATTACK_RADIUS (40)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::ATTACK);
}

TEST(ai_shadow_chase_to_wander_when_timer_expired) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::CHASE);
    c.state_timer = 0.0f;
    auto ctx = ctx_at(200.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::WANDER);
}

TEST(ai_shadow_attack_to_chase_when_player_far) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::ATTACK);
    auto ctx = ctx_at(80.0f);   // > attack * 1.5 (60)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

// ============================================================
// IGUANA (hostile, diurna)
// ============================================================

TEST(ai_iguana_idle_to_chase_when_close) {
    Creature c = make_creature(CreatureType::IGUANA, CreatureState::IDLE);
    auto ctx = ctx_at(100.0f);   // < IGUANA_CHASE_RADIUS (200)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}

TEST(ai_iguana_chase_to_attack_when_in_range) {
    Creature c = make_creature(CreatureType::IGUANA, CreatureState::CHASE);
    auto ctx = ctx_at(25.0f);   // < IGUANA_ATTACK_RADIUS (30)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::ATTACK);
}

// ============================================================
// SQUIRREL / BIRD (passive)
// ============================================================

TEST(ai_squirrel_idle_to_flee_when_player_close) {
    Creature c = make_creature(CreatureType::SQUIRREL, CreatureState::IDLE);
    auto ctx = ctx_at(100.0f);   // < SQUIRREL_FLEE_RADIUS (150)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::FLEE);
}

TEST(ai_bird_idle_to_flee_when_player_close) {
    Creature c = make_creature(CreatureType::BIRD, CreatureState::IDLE);
    auto ctx = ctx_at(150.0f);   // < BIRD_FLEE_RADIUS (200)
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::FLEE);
}

TEST(ai_squirrel_flee_to_wander_when_timer_expired) {
    Creature c = make_creature(CreatureType::SQUIRREL, CreatureState::FLEE);
    c.state_timer = 0.0f;
    auto ctx = ctx_at(200.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::WANDER);
}

// ============================================================
// Pureza + edge cases
// ============================================================

TEST(ai_decide_does_not_modify_creature) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::IDLE);
    c.state_timer = 1.5f;
    c.position = sf::Vector2f(10.0f, 20.0f);
    float hp_before = c.hp;
    auto ctx = ctx_at(50.0f);
    
    ai::decide_next_state(c, ctx);
    
    CHECK(c.state == CreatureState::IDLE);
    CHECK_NEAR(c.state_timer, 1.5f, 0.001f);
    CHECK_NEAR(c.hp, hp_before, 0.001f);
    CHECK_NEAR(c.position.x, 10.0f, 0.001f);
    CHECK_NEAR(c.position.y, 20.0f, 0.001f);
}

TEST(ai_dead_creature_keeps_state) {
    Creature c = make_creature(CreatureType::SHADOW, CreatureState::CHASE);
    c.dead = true;
    auto ctx = ctx_at(0.0f);
    CHECK(ai::decide_next_state(c, ctx) == CreatureState::CHASE);
}