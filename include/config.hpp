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
    constexpr bool STORY_MARK_PORTAL_ON_DIALOGUE = true;

    // ========================================================================
    // 1c. Cordura y vidas (v1.1.0)
    // ========================================================================
    // Costos de viaje
    constexpr float CHAIN_SANITY_COST       = 60.0f;   // -60% cordura al cruzar cadena
    constexpr float CHAIN_HUNGER_COST       = 75.0f;   // -75% hambre al cruzar cadena
    constexpr float PORTAL_SANITY_COST      = 15.0f;   // -15% cordura al cruzar portal
    constexpr float PORTAL_HUNGER_COST      = 20.0f;   // -20% hambre al cruzar portal
    constexpr float MIN_SANITY_AFTER_CROSS  = 5.0f;    // % mínimo restante tras cruzar

    // Cordura
    constexpr float DAMAGE_SANITY_COST      = 5.0f;    // cordura perdida por golpe
    constexpr float LOW_HUNGER_THRESHOLD    = 30.0f;   // % hambre bajo el cual baja cordura
    constexpr float LOW_HUNGER_SANITY_DECAY = 1.0f;    // cordura/s con hambre baja

    // Regeneración de vida
    constexpr float HEALTH_REGEN_HUNGER_MIN  = 90.0f;  // % hambre mínimo para regenerar
    constexpr float HEALTH_REGEN_RATE        = 1.0f;   // vida/s mientras regenera
    constexpr float HEALTH_REGEN_HUNGER_MULT = 2.0f;   // multiplicador de hambre al regenerar

    // Correr
    constexpr float RUN_HUNGER_MULT          = 2.0f;   // multiplicador de hambre al correr
    constexpr float NO_RUN_HUNGER_THRESHOLD  = 50.0f;  // % hambre bajo el cual no puedes correr

    // Voz (para v1.1.0)
    constexpr const char* VOICE_NAME         = "Eco"; 

    // ========================================================================
    // 1d. Noche y flores de sueño
    // ========================================================================
    constexpr float NIGHT_START = 0.5f;                     // inicio noche (time_of_day)
    constexpr float NIGHT_END   = 1.0f;                     // fin noche
    constexpr int   DREAM_FLOWER_COUNT = 3;                 // flores simultáneas en el mundo
    constexpr float DREAM_FLOWER_RESPAWN_DAYS = 1.0f;       // días para respawnear

    // ========================================================================
    // 1e. Criaturas y combate (v1.2.0)
    // ========================================================================
    constexpr int   SHADOW_COUNT_MIN          = 3;     // sombras por isla (min)
    constexpr int   SHADOW_COUNT_MAX          = 5;     // sombras por isla (max)

    // Iguanas — criatura diurna hostil
    constexpr int   IGUANA_COUNT_MIN          = 3;
    constexpr int   IGUANA_COUNT_MAX          = 5;
    constexpr float IGUANA_MAX_HP             = 25.0f;
    constexpr float IGUANA_SPEED              = 90.0f;
    constexpr float IGUANA_RADIUS             = 15.0f;
    constexpr float IGUANA_MELEE_DAMAGE       = 8.0f;
    constexpr float IGUANA_ATTACK_RADIUS      = 30.0f;
    constexpr float IGUANA_ATTACK_COOLDOWN    = 1.5f;
    constexpr float IGUANA_CHASE_RADIUS       = 200.0f;

    // Combate
    constexpr float PLAYER_ATTACK_COOLDOWN    = 0.5f;
    constexpr float PLAYER_ATTACK_RANGE       = 40.0f;
    constexpr float PLAYER_ATTACK_DAMAGE_PUNCH = 3.0f;
    constexpr float PLAYER_ATTACK_DAMAGE_KNIFE = 7.0f;
    constexpr float PLAYER_ATTACK_DAMAGE_SPEAR = 20.0f;

    // Recolección con animación: lento sin herramienta, rápido con ella.
    // La idea: tener fuerza (Káiser sin pico) no significa poder romper
    // una roca de un golpe. Todo tiene tiempo de ejecución.
    constexpr float HARVEST_DURATION_BUSH_SLOW  = 1.5f;   // arbusto sin cuchillo
    constexpr float HARVEST_DURATION_BUSH_FAST  = 0.4f;   // arbusto con cuchillo
    constexpr float HARVEST_DURATION_STONE_SLOW = 1.0f;   // piedra sin pico
    constexpr float HARVEST_DURATION_STONE_FAST = 0.4f;   // piedra con pico
    constexpr float HARVEST_DURATION_ROCK_SLOW  = 2.0f;   // roca grande: Káiser sin pico (fuerza bruta)
    constexpr float HARVEST_DURATION_ROCK_FAST  = 0.8f;   // roca grande: con pico
    constexpr float HARVEST_DURATION_FLOWER     = 0.5f;   // flor de sueño (rápida, es una flor)

    // IA de criaturas
    constexpr float SQUIRREL_FLEE_RADIUS      = 150.0f;
    constexpr float BIRD_FLEE_RADIUS          = 200.0f;
    constexpr float SHADOW_CHASE_RADIUS       = 300.0f;
    constexpr float SHADOW_ATTACK_RADIUS      = 40.0f;

    // Combate — daño de monstruos
    constexpr float SHADOW_ATTACK_DAMAGE     = 10.0f;
    constexpr float SHADOW_ATTACK_COOLDOWN   = 1.5f;

    // Combate — visual
    constexpr float ATTACK_ANIM_DURATION     = 0.15f;

    // Portales activables
    constexpr int   PORTAL_FRAGMENT_COST      = 3;
    constexpr float PORTAL_DURATION_DAYS      = 10.0f;
    constexpr float CHAIN_VISUAL_RADIUS_MULT  = 0.5f;

    // ========================================================================
    // 1f. Templos y gemas
    // ========================================================================
    // Cada templo tiene una cerradura que consume fragmentos para abrirse.
    constexpr int   TEMPLE_LOCK_FRAGMENT_COST = 1;
    constexpr int   TEMPLE_COUNT              = 3;    // 3 templos en el mundo

    // Estructura del templo
    // Cuadrado 6x6 tiles con paredes de 1 tile. Hueco de 2 tiles en la pared
    // sur (entrada). El TEMPLE_LOCK va en el hueco. El interior (4x4) tiene
    // la PILA al norte y el BOSS al sur.
    constexpr int   TEMPLE_SIZE_TILES                = 10;      // 6x6 tiles exterior
    constexpr int   TEMPLE_GAP_TILES                 = 2;      // hueco en pared sur
    constexpr float TEMPLE_CENTER_OFFSET_NORTH = (TEMPLE_SIZE_TILES / 2.0f + 1.5f) * TILE_SIZE; // centro del templo al norte del spawn
    constexpr float PROP_TEMPLE_WALL_COLLISION_TILES = 0.6f;

    // Colisiones de props nuevos
    constexpr float PROP_TEMPLE_LOCK_COLLISION_TILES = 0.6f;
    constexpr float PROP_PILA_COLLISION_TILES        = 0.4f;

    // ========================================================================
    // 1g. Jefes (v1.3.0 Sub-fase 2)
    // ========================================================================
    // Stats por variante
    constexpr float BOSS_1_MAX_HP            = 80.0f;
    constexpr float BOSS_1_MELEE_DAMAGE      = 12.0f;
    constexpr float BOSS_1_TACKLE_DAMAGE     = 20.0f;
    constexpr float BOSS_1_SPEED             = 75.0f;
    constexpr float BOSS_1_RADIUS            = 25.0f;

    constexpr float BOSS_2_MAX_HP            = 100.0f;
    constexpr float BOSS_2_MELEE_DAMAGE      = 15.0f;
    constexpr float BOSS_2_TACKLE_DAMAGE     = 25.0f;
    constexpr float BOSS_2_SPEED             = 100.0f;
    constexpr float BOSS_2_RADIUS            = 25.0f;

    constexpr float BOSS_3_MAX_HP            = 120.0f;
    constexpr float BOSS_3_MELEE_DAMAGE      = 18.0f;
    constexpr float BOSS_3_TACKLE_DAMAGE     = 30.0f;
    constexpr float BOSS_3_SPEED             = 85.0f;
    constexpr float BOSS_3_RADIUS            = 28.0f;

    // Comportamiento
    constexpr float BOSS_CHASE_RADIUS        = 350.0f;
    constexpr float BOSS_MELEE_RANGE         = 40.0f;
    constexpr float BOSS_MELEE_COOLDOWN      = 1.5f;
    constexpr float BOSS_TACKLE_RANGE_MIN    = 80.0f;
    constexpr float BOSS_TACKLE_RANGE_MAX    = 200.0f;
    constexpr float BOSS_TACKLE_TELEGRAPH    = 0.5f;
    constexpr float BOSS_TACKLE_JUMP_TIME    = 0.3f;
    constexpr float BOSS_TACKLE_COOLDOWN     = 3.0f;
    constexpr float BOSS_TACKLE_HIT_RADIUS   = 50.0f;
    constexpr float BOSS_TACKLE_JUMP_SPEED   = 400.0f;   // px/s durante el salto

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

    // Pensamientos del jugador
    constexpr float THOUGHT_DURATION = 5.0f;
    constexpr float THOUGHT_BOX_MAX_WIDTH = 300.0f;   // ancho máximo de la caja
    constexpr float ECO_COOLDOWN = 60.0f;             // cooldown entre mensajes de Eco 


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

    // ========================================================================
    // 14. Y-sort y transparencia de props
    // ========================================================================
    constexpr unsigned char PROP_FADE_ALPHA = 100;  // alpha cuando el prop cubre al jugador (0-255)
}