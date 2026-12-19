#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include "creature.hpp"
#include "height_map.hpp"
#include "prop.hpp"

class player;

namespace ai 
{

    // Contexto que la IA necesita del exterior. Puro (no referencias a objetos con estado).
    struct AIContext {
        sf::Vector2f player_pos;
        float dist_to_player = 0.0f;
        bool is_night = false;
    };

    // Pura: solo decide el próximo estado. No modifica `c`. No usa SFML.
    CreatureState decide_next_state(const Creature& c, const AIContext& ctx);

    // Side effects al cambiar de estado (timers, tackle fields, etc).
    void on_state_exit(Creature& c, CreatureState old_state);
    void on_state_enter(
        Creature& c,
        CreatureState new_state,
        const AIContext& ctx,
        std::mt19937& rng,
        const height_map& map,
        float tile_size
    );

    // Acción del estado actual (mover, atacar, etc).
    void execute_state(
        Creature& c,
        const AIContext& ctx,
        player& player_ref,
        float dt,
        const height_map& map,
        float tile_size,
        bool is_night,
        const Designar::DynArray<Prop>& props,
        const Designar::DynArray<Creature>& creatures,
        std::mt19937& rng
    );

    // Helpers (movimiento con colisión, wander target).
    void move_creature(
        Creature& c,
        sf::Vector2f dir,
        float dt,
        const height_map& map,
        float tile_size,
        bool is_night,
        const Designar::DynArray<Prop>& props,
        const Designar::DynArray<Creature>& creatures
    );

    void move_creature_fast(
        Creature& c,
        sf::Vector2f dir,
        float speed_override,
        float dt,
        const height_map& map,
        float tile_size
    );

    void pick_wander_target(
        Creature& c,
        const height_map& map,
        float tile_size,
        std::mt19937& rng
    );

} // namespace ai