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

    // World - validación geométrica de conexiones
    constexpr float SHORTCUT_ISLAND_MARGIN = 50.0f;  // buffer mínimo alrededor de islas

    // algo
    constexpr int TREE_NORMAL_FRAME_COUNT = 12;
    constexpr int TREE_MANGO_FRAME_COUNT = 9;
    constexpr int LIANA_TREE_FRAME_COUNT = 0;
    constexpr int BUSH_FRAME_COUNT = 16;
    constexpr int ROCK_FRAME_COUNT = 12;

    constexpr float TREE_LIANA_PROBABILITY = 0.30f;

     // ========= HEX_GRID (Estrategia 4 del documento) =========
    constexpr float HEX_CELL_SIZE = 150.0f;        // distancia entre centros de celdas hex
    constexpr float HEX_JITTER = 0.15f;            // ±15% del cell_size (0 = sin jitter)
    constexpr float HEX_CONNECTION_PROB = 0.8f;    // prob de conectar vecinos hex

    // ========= Hitboxes de props (multiplicador de TILE_SIZE) 
    // Ajustan el radio de colisión de cada prop. Afectan al círculo rojo (colisión)
    // y, sumado a PROP_INTERACTION_MARGIN, al azul (interacción).
    constexpr float PROP_TREE_COLLISION_TILES        = 0.1f;   // TREE, MANGO_TREE, LIANA_TREE
    constexpr float PROP_BUSH_COLLISION_TILES        = 0.2f;   // BERRY_BUSH
    constexpr float PROP_STONE_COLLISION_TILES       = 0.25f;  // STONE
    constexpr float PROP_LARGE_ROCK_COLLISION_TILES  = 0.25f;   // LARGE_ROCK
    constexpr float PROP_DREAM_FLOWER_COLLISION_TILES = 0.1f;  // DREAM_FLOWER
    constexpr float PROP_INTERACTION_MARGIN = 5.0f;

    // ========= Debug
    // Poner en true para visualizar rangos en pantalla
    constexpr bool DEBUG_DRAW_COLLISIONS  = false;  // borde rojo: zona de colisión
    constexpr bool DEBUG_DRAW_INTERACTION = false;  // borde azul: zona de interacción
    constexpr bool DEBUG_DRAW_PLAYER = false;      // borde verde: radio de colisión del jugador

    // ========== Media prioridad (Estetica) 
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

    // ========= Baja prioridad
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