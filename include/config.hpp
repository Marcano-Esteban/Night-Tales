#pragma once

// ============================================================================
// Configuración global de Night Tales
// ============================================================================
// Organización por subsistema. Busca con Ctrl+F el nombre de la sección.
// ============================================================================

namespace config 
{
    // ========================================================================
    // 1. Básicos del mundo
    // ========================================================================
    constexpr float TILE_SIZE             = 48.0f;
    constexpr float DAY_DURATION_SECONDS  = 300.0f;
    constexpr float ISLAND_BASE_RADIUS    = 50.0f;
    constexpr float PORTAL_RADIUS         = 60.0f;

    // ========================================================================
    // 1b. Historia
    // ========================================================================
    constexpr bool STORY_ENABLED_DEFAULT = true;
    constexpr bool STORY_MARK_TEMPLE_ON_DIALOGUE = true;

    // ========================================================================
    // 2. Ventana y HUD
    // ========================================================================
    constexpr int   WINDOW_WIDTH          = 1280;
    constexpr int   WINDOW_HEIGHT         = 720;
    constexpr float HUD_MARGIN            = 100.0f;

    // Minimapa
    constexpr int   MINIMAP_WIDTH         = 320;
    constexpr int   MINIMAP_HEIGHT        = 180;
    constexpr float MINIMAP_MAX_EXTENT_MIN = 500.0f;
    constexpr float MINIMAP_ISLAND_MARKER_SIZE = 0.65f;

    // ========================================================================
    // 2b. Límites de entrada del usuario
    // ========================================================================
    constexpr int MAX_WORLD_NAME_LENGTH  = 30;   // más largo que esto rompe el .save
    constexpr int MAX_PLAYER_NAME_LENGTH = 20; 
    constexpr int MAX_SEED_LENGTH        = 9;   // unsigned int máx: 4294967295

    // ========================================================================
    // 3. Jugador — movimiento y stats
    // ========================================================================
    constexpr float PLAYER_BASE_SPEED        = 200.0f;
    constexpr float PLAYER_BASE_RADIUS       = 10.0f;
    constexpr float PLAYER_RUN_MULTIPLIER    = 1.6f;
    constexpr float PLAYER_CLIMB_DURATION    = 1.5f;   // base escalada
    constexpr float PLAYER_CLIMB_TOP_DURATION = 0.8f;
    constexpr float PORTAL_SANITY_COST       = 10.0f;  // costo al cruzar

    // ========================================================================
    // 4. Jugador — sprites y animación
    // ========================================================================
    constexpr float PLAYER_SPRITE_SCALE      = 0.2f;
    constexpr float PLAYER_FOOT_OFFSET       = 0.95f;

    // Velocidades de animación (segundos por frame)
    constexpr float ANIM_IDLE_FRAME_DURATION = 0.20f;
    constexpr float ANIM_WALK_FRAME_DURATION = 0.10f;
    constexpr float ANIM_RUN_FRAME_DURATION  = 0.07f;

    // ========================================================================
    // 5. Props — colisiones (multiplicador de TILE_SIZE)
    // ========================================================================
    // Ajustan el radio de colisión de cada prop. Afectan al círculo rojo
    // (colisión) y, sumado a PROP_INTERACTION_MARGIN, al azul (interacción).
    constexpr float PROP_TREE_COLLISION_TILES        = 0.1f;   // TREE, MANGO_TREE, LIANA_TREE
    constexpr float PROP_BUSH_COLLISION_TILES        = 0.2f;   // BERRY_BUSH
    constexpr float PROP_STONE_COLLISION_TILES       = 0.25f;  // STONE
    constexpr float PROP_LARGE_ROCK_COLLISION_TILES  = 0.25f;  // LARGE_ROCK
    constexpr float PROP_DREAM_FLOWER_COLLISION_TILES = 0.1f;  // DREAM_FLOWER
    constexpr float PROP_HOUSE_COLLISION_TILES       = 1.0f;
    constexpr float PROP_ALTAR_COLLISION_TILES       = 0.5f; 
    constexpr float PROP_ELDER_COLLISION_TILES       = 0.4f; 
    // DREAM_PORTAL: sin colisión, se puede atravesar

    // Buffer extra para que el prompt de interacción se active aunque la
    // colisión impida acercarse más al prop.
    constexpr float PROP_INTERACTION_MARGIN = 5.0f;

    // ========================================================================
    // 5b. Aldea (isla central)
    // ========================================================================
    constexpr int   VILLAGE_HOUSE_COUNT_MIN          = 4;
    constexpr int   VILLAGE_HOUSE_COUNT_MAX          = 6;
    constexpr float VILLAGE_HOUSE_MIN_DIST_FROM_PLAZA = 150.0f;
    constexpr float VILLAGE_HOUSE_MAX_DIST_FROM_PLAZA = 350.0f;
    constexpr float PROP_HOUSE_WIDTH_TILES           = 2.0f;
    constexpr float PROP_HOUSE_HEIGHT_TILES          = 2.5f;

    // ========================================================================
    // 5c. Templo
    // ========================================================================
    constexpr float TEMPLE_ALTAR_OFFSET_NORTH   = 100.0f;  // altar al norte del spawn
    constexpr float TEMPLE_PORTAL_OFFSET_NORTH  = 240.0f;  // portal más al norte
    // ========================================================================
    // 5d. Aldea - Anciano
    // ========================================================================
    constexpr float VILLAGE_ELDER_OFFSET_EAST = 80.0f; 

    // ========================================================================
    // 6. Props — ancho de dibujo (multiplicador de TILE_SIZE)
    // ========================================================================
    // Solo afecta al tamaño visual del sprite, NO a la colisión.
    constexpr float PROP_TREE_WIDTH_TILES       = 1.5f;
    constexpr float PROP_BUSH_WIDTH_TILES       = 0.9f;
    constexpr float PROP_STONE_WIDTH_TILES      = 0.5f;
    constexpr float PROP_LARGE_ROCK_WIDTH_TILES = 1.2f;
    constexpr float PROP_ALTAR_WIDTH_TILES      = 1.5f;  
    constexpr float PROP_ALTAR_HEIGHT_TILES     = 1.2f; 
    constexpr float PROP_PORTAL_WIDTH_TILES     = 2.5f;
    constexpr float PROP_PORTAL_HEIGHT_TILES    = 3.0f;

    // ========================================================================
    // 7. Props — frames de sprites y lianas
    // ========================================================================
    constexpr int   TREE_NORMAL_FRAME_COUNT  = 12;
    constexpr int   TREE_MANGO_FRAME_COUNT   = 9;
    constexpr int   LIANA_TREE_FRAME_COUNT   = 0;    // reservado (no hay sheet de lianas)
    constexpr int   BUSH_FRAME_COUNT         = 16;
    constexpr int   ROCK_FRAME_COUNT         = 12;

    // Frame forzado en trees_normal cuando un árbol normal tiene lianas.
    // NO confundir con LIANA_TREE_FRAME_COUNT (que es otro tipo de prop).
    constexpr int   LIANA_TREE_FRAME         = 5;

    // Probabilidad de que un árbol normal tenga lianas
    constexpr float TREE_LIANA_PROBABILITY   = 0.30f;

    // ========================================================================
    // 8. Layouts — scatter (archipiélago aleatorio)
    // ========================================================================
    constexpr float SCATTER_MIN_DISTANCE     = 200.0f;
    constexpr float SCATTER_MAX_DISTANCE     = 1400.0f;
    constexpr float SCATTER_MIN_SEPARATION   = 180.0f;

    // ========================================================================
    // 9. Layouts — radial (parent_radial)
    // ========================================================================
    constexpr float RADIAL_BASE_DISTANCE     = 300.0f;
    constexpr float RADIAL_DEPTH_GROWTH      = 100.0f;
    constexpr float RADIAL_JITTER_ANGLE      = 0.2f;
    constexpr float RADIAL_JITTER_DIST_MIN   = 0.85f;
    constexpr float RADIAL_JITTER_DIST_MAX   = 1.15f;

    // ========================================================================
    // 10. Layouts — center_radial
    // ========================================================================
    // Valores propios (más grandes que parent_radial porque los anillos
    // son concéntricos desde el centro).
    constexpr float RADIAL_CENTER_BASE_DISTANCE    = 400.0f;
    constexpr float RADIAL_CENTER_DEPTH_GROWTH     = 300.0f;

    // ========================================================================
    // 11. Layouts — hex grid (Estrategia 4)
    // ========================================================================
    constexpr float HEX_CELL_SIZE            = 150.0f;  // distancia entre centros de celdas
    constexpr float HEX_JITTER               = 0.15f;   // ±15% (0 = sin jitter)

    // ========================================================================
    // 12. Conexiones entre islas
    // ========================================================================
    constexpr float RING_CONNECTION_PROB     = 0.4f;
    constexpr float PROXIMITY_MAX_DISTANCE   = 600.0f;
    constexpr float PROXIMITY_PROBABILITY    = 0.5f;
    constexpr float SHORTCUT_MAX_DISTANCE    = 700.0f;
    constexpr float SHORTCUT_PROBABILITY     = 0.35f;

    // Buffer mínimo alrededor de islas para validar que una cadena no las
    // atraviese (usado por segment_is_blocked en world.cpp).
    constexpr float SHORTCUT_ISLAND_MARGIN   = 50.0f;

    // Probabilidad de conectar vecinos hex (REGILLA)
    constexpr float HEX_CONNECTION_PROB      = 0.8f;

    // ========================================================================
    // 13. Debug
    // ========================================================================
    // Poner en true para visualizar rangos en pantalla durante el juego.
    constexpr bool DEBUG_DRAW_COLLISIONS  = false;  // borde rojo: zona de colisión
    constexpr bool DEBUG_DRAW_INTERACTION = false;  // borde azul: zona de interacción
    constexpr bool DEBUG_DRAW_PLAYER      = false;  // borde verde: radio del jugador
}