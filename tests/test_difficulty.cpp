#include "test_framework.hpp"
#include "difficulty.hpp"

TEST(difficulty_easy_config) {
    const auto& cfg = get_difficulty_config(Difficulty::EASY);
    CHECK_EQ(cfg.lives, 5);
    CHECK_NEAR(cfg.hunger_mult, 0.7f, 0.01f);
    CHECK_NEAR(cfg.sanity_mult, 0.7f, 0.01f);
    CHECK_NEAR(cfg.respawn_stat_pct, 0.75f, 0.01f);
}

TEST(difficulty_normal_config) {
    const auto& cfg = get_difficulty_config(Difficulty::NORMAL);
    CHECK_EQ(cfg.lives, 3);
    CHECK_NEAR(cfg.hunger_mult, 1.0f, 0.01f);
    CHECK_NEAR(cfg.sanity_mult, 1.0f, 0.01f);
    CHECK_NEAR(cfg.respawn_stat_pct, 0.5f, 0.01f);
}

TEST(difficulty_hard_config) {
    const auto& cfg = get_difficulty_config(Difficulty::HARD);
    CHECK_EQ(cfg.lives, 1);
    CHECK_NEAR(cfg.hunger_mult, 1.4f, 0.01f);
    CHECK_NEAR(cfg.sanity_mult, 1.4f, 0.01f);
    CHECK_NEAR(cfg.respawn_stat_pct, 0.3f, 0.01f);
}