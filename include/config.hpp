#pragma once

// Configuración global del juego
namespace config 
{
    constexpr float TILE_SIZE = 48.0f;
    constexpr float DAY_DURATION_SECONDS = 600.0f;
    constexpr float PLAYER_BASE_SPEED = 200.0f;
    constexpr float PLAYER_BASE_RADIUS = 10.0f;
    constexpr float PORTAL_RADIUS = 60.0f;
    
    constexpr float ISLAND_BASE_RADIUS = 50.0f;

    constexpr int WINDOW_WIDTH = 1280;
    constexpr int WINDOW_HEIGHT = 720;

    constexpr float PORTAL_SANITY_COST = 10.0f;   // costo al cruzar
    constexpr float PLAYER_RUN_MULTIPLIER = 1.6f;
    constexpr float PLAYER_CLIMB_DURATION = 1.5f; // base escalada
    constexpr float PLAYER_CLIMB_TOP_DURATION = 0.8f;

    constexpr float HUD_MARGIN = 100.0f;
    constexpr int LIANA_TREE_FRAME = 5;
    
    // Layout scatter (world.cpp)
    constexpr float SCATTER_MIN_DISTANCE = 200.0f;
    constexpr float SCATTER_MAX_DISTANCE = 1400.0f;
    constexpr float SCATTER_MIN_SEPARATION = 180.0f;
    
    // Conexiones
    constexpr float RING_CONNECTION_PROB = 0.4f;
    constexpr float PROXIMITY_MAX_DISTANCE = 600.0f;
    constexpr float PROXIMITY_PROBABILITY = 0.5f;
    constexpr float SHORTCUT_MAX_DISTANCE = 700.0f;
    constexpr float SHORTCUT_PROBABILITY = 0.35f;

    // algo
    constexpr int TREE_NORMAL_FRAME_COUNT = 12;
    constexpr int TREE_MANGO_FRAME_COUNT = 9;
    constexpr int LIANA_TREE_FRAME_COUNT = 0;
    constexpr int BUSH_FRAME_COUNT = 16;
    constexpr int ROCK_FRAME_COUNT = 12;

    constexpr float TREE_LIANA_PROBABILITY = 0.30f;
    

    // ========== Media prioridad (Estetica) =========
    // Escala de sprites del jugador
    constexpr float PLAYER_SPRITE_SCALE = 0.2f;
    constexpr float PLAYER_FOOT_OFFSET = 0.95f;
    
    // Velocidades de animación (segundos por frame)
    constexpr float ANIM_IDLE_FRAME_DURATION = 0.20f;
    constexpr float ANIM_WALK_FRAME_DURATION = 0.10f;
    constexpr float ANIM_RUN_FRAME_DURATION  = 0.07f;
    
    // Escala de props (multiplicador de TILE_SIZE)
    constexpr float PROP_TREE_WIDTH_TILES = 1.5f;
    constexpr float PROP_BUSH_WIDTH_TILES = 0.9f;
    constexpr float PROP_STONE_WIDTH_TILES = 0.5f;
    constexpr float PROP_LARGE_ROCK_WIDTH_TILES = 1.2f;

    // ========= Baja prioridad ===============
    // Minimapa
    constexpr int   MINIMAP_WIDTH = 320;
    constexpr int   MINIMAP_HEIGHT = 180;
    constexpr float MINIMAP_MAX_EXTENT_MIN = 500.0f;
    
    // Layout radial
    constexpr float RADIAL_BASE_DISTANCE = 300.0f;
    constexpr float RADIAL_DEPTH_GROWTH = 100.0f;
    constexpr float RADIAL_JITTER_ANGLE = 0.2f;
    constexpr float RADIAL_JITTER_DIST_MIN = 0.85f;
    constexpr float RADIAL_JITTER_DIST_MAX = 1.15f;
}