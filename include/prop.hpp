#pragma once
#include <SFML/Graphics.hpp>
#include "item.hpp"

enum class PropType 
{
    TREE,           // Árbol normal (ramas)
    MANGO_TREE,     // Árbol de mango
    LIANA_TREE,     // Árbol con lianas
    FLOWER,         // Flor decorativa
    DREAM_FLOWER,   // Flor de sueño (rara)
    STONE,          // Piedra
    LARGE_ROCK,     // Roca grande
    BERRY_BUSH,     // Arbusto de moras
};

enum class PropState 
{
    AVAILABLE,      // Disponible para recolectar
    DEPLETED,       // Recolectado, esperando respawn
    GONE            // Recolectado permanentemente (no renovable)
};

struct PropDelta 
{
    int prop_index;         // Índice en el arreglo original
    PropState state;
    float respawn_at_playtime;
};

struct Prop 
{
    sf::Vector2f position;
    PropType type;
    float collision_radius;
    sf::Color color;

    PropState state = PropState::AVAILABLE;
    float respawn_at_playtime = 0.0f; 

    bool has_lianas = false;
};

// Configuración por tipo (la "tabla" que permite extensibilidad)
struct PropConfig 
{
    float respawn_days;       // 0.0 = no renovable
    int harvest_amount;       // Cuánto recurso da
    const char* resource;     // "madera", "piedra", "baya"
    float render_radius;      // reservado para futuro (visual/debug)
};

const PropConfig& get_prop_config(PropType type);
ItemType prop_type_to_item(PropType type);  