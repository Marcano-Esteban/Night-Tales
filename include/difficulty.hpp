#pragma once

// ============================================================================
// Sistema de dificultad de Night Tales
// ============================================================================

enum class Difficulty { EASY = 0, NORMAL = 1, HARD = 2 };

struct DifficultyConfig {
    const char* name;         // "Facil", "Normal", "Dificil"
    int lives;                // Vidas iniciales
    float hunger_mult;        // Multiplicador de velocidad de hambre
    float sanity_mult;        // Multiplicador de velocidad de cordura
    float respawn_stat_pct;   // % de stats al respawnear (0.0-1.0)
};

const DifficultyConfig& get_difficulty_config(Difficulty d);