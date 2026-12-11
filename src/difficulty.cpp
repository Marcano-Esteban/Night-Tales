#include "../include/difficulty.hpp"

const DifficultyConfig& get_difficulty_config(Difficulty d) 
{
    static const DifficultyConfig configs[] = {
        // name,      lives, hunger_mult, sanity_mult, respawn_pct
        { "Facil",    5,     0.7f,        0.7f,        0.75f },
        { "Normal",   3,     1.0f,        1.0f,        0.50f },
        { "Dificil",  1,     1.4f,        1.4f,        0.30f },
    };
    return configs[(int)d];
}