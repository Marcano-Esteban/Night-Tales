#include "../include/creature_ai.hpp"
#include "../include/player.hpp"
#include "../include/config.hpp"
#include <cmath>

namespace ai 
{

    namespace 
    {

        // Radio de huida para pasivas (BIRD vs SQUIRREL). Evita tocar creature.hpp.
        float get_flee_radius(const Creature& c) 
        {
            return (c.type == CreatureType::BIRD)
                ? config::BIRD_FLEE_RADIUS
                : config::SQUIRREL_FLEE_RADIUS;
        }

        bool creature_collides_with(const Creature& mover, const Creature& other)
        {
            if (other.dead) return false;
            if (other.id == mover.id) return false;
            if (!mover.is_hostile() && !other.is_hostile()) return false;
            return true;
        }

        // ============================================================================
        // BOSS — árbol de decisión (FSM reorganizado)
        // ============================================================================
        CreatureState decide_boss_action(const Creature& c, const AIContext& ctx)
        {
            // --- Guardia de aggro ---
            if (!c.boss_aggro_enabled) return CreatureState::IDLE;

            // --- Estados bloqueados (no se re-decidir a mitad de acción) ---
            if (c.state == CreatureState::TACKLE_PREP) 
            {
                return (c.tackle_timer <= 0.0f)
                    ? CreatureState::TACKLE_JUMP
                    : CreatureState::TACKLE_PREP;
            }
            if (c.state == CreatureState::TACKLE_JUMP) 
            {
                sf::Vector2f to_target = c.tackle_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                if (c.tackle_timer <= 0.0f || t_dist < 15.0f) return CreatureState::CHASE;
                return CreatureState::TACKLE_JUMP;
            }

            // --- ATTACK: salir a CHASE si el jugador se alejó ---
            if (c.state == CreatureState::ATTACK) 
            {
                return (ctx.dist_to_player > config::BOSS_MELEE_RANGE * 1.5f)
                    ? CreatureState::CHASE
                    : CreatureState::ATTACK;
            }

            // --- CHASE: decisión principal de combate ---
            if (c.state == CreatureState::CHASE) 
            {
                if (ctx.dist_to_player <= config::BOSS_MELEE_RANGE)
                    return CreatureState::ATTACK;
                if (ctx.dist_to_player >= config::BOSS_TACKLE_RANGE_MIN &&
                    ctx.dist_to_player <= config::BOSS_TACKLE_RANGE_MAX &&
                    c.tackle_cooldown <= 0.0f)
                    return CreatureState::TACKLE_PREP;
                if (ctx.dist_to_player > config::BOSS_CHASE_RADIUS * 1.5f)
                    return CreatureState::IDLE;
                return CreatureState::CHASE;
            }

            // --- WANDER: llegar al target → IDLE, ver jugador → CHASE ---
            if (c.state == CreatureState::WANDER) 
            {
                sf::Vector2f to_target = c.wander_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                if (t_dist <= 5.0f) return CreatureState::IDLE;
                if (ctx.dist_to_player < config::BOSS_CHASE_RADIUS)
                    return CreatureState::CHASE;
                return CreatureState::WANDER;
            }

            // --- IDLE (default) ---
            if (ctx.dist_to_player < config::BOSS_CHASE_RADIUS)
                return CreatureState::CHASE;
            if (c.state_timer <= 0.0f) return CreatureState::WANDER;
            return CreatureState::IDLE;
        }

        // ============================================================================
        // HOSTIL — sombras e iguanas comparten lógica (radios/daños vía getters)
        // ============================================================================
        CreatureState decide_hostile_action(const Creature& c, const AIContext& ctx)
        {
            // --- ATTACK: salir a CHASE si el jugador se alejó o timeout ---
            if (c.state == CreatureState::ATTACK) 
            {
                if (ctx.dist_to_player > c.get_attack_radius() * 1.5f)
                    return CreatureState::CHASE;
                if (c.state_timer <= 0.0f) return CreatureState::CHASE;
                return CreatureState::ATTACK;
            }

            // --- CHASE ---
            if (c.state == CreatureState::CHASE) 
            {
                if (ctx.dist_to_player <= c.get_attack_radius())
                    return CreatureState::ATTACK;
                if (c.state_timer <= 0.0f ||
                    ctx.dist_to_player > c.get_chase_radius() * 1.5f)
                    return CreatureState::WANDER;
                return CreatureState::CHASE;
            }

            // --- WANDER: llegar → IDLE; ver jugador → CHASE; timeout → IDLE ---
            if (c.state == CreatureState::WANDER) 
            {
                sf::Vector2f to_target = c.wander_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                if (t_dist <= 5.0f) return CreatureState::IDLE;
                if (ctx.dist_to_player < c.get_chase_radius())
                    return CreatureState::CHASE;
                if (c.state_timer <= 0.0f) return CreatureState::IDLE;
                return CreatureState::WANDER;
            }

            // --- IDLE (default) ---
            if (ctx.dist_to_player < c.get_chase_radius())
                return CreatureState::CHASE;
            if (c.state_timer <= 0.0f) return CreatureState::WANDER;
            return CreatureState::IDLE;
        }

        // ============================================================================
        // PASIVA — ardillas y aves comparten lógica (radio de huida vía helper)
        // ============================================================================
        CreatureState decide_passive_action(const Creature& c, const AIContext& ctx)
        {
            const float flee_r = get_flee_radius(c);

            // --- FLEE: calmarse si pasó el timer o el jugador se alejó ---
            if (c.state == CreatureState::FLEE) 
            {
                if (c.state_timer <= 0.0f || ctx.dist_to_player > flee_r * 1.5f)
                    return CreatureState::WANDER;
                return CreatureState::FLEE;
            }

            // --- WANDER: llegar → IDLE; ver jugador → FLEE; timeout → IDLE ---
            if (c.state == CreatureState::WANDER) 
            {
                sf::Vector2f to_target = c.wander_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                if (t_dist <= 5.0f) return CreatureState::IDLE;
                if (ctx.dist_to_player < flee_r) return CreatureState::FLEE;
                if (c.state_timer <= 0.0f) return CreatureState::IDLE;
                return CreatureState::WANDER;
            }

            // --- IDLE (default) ---
            if (ctx.dist_to_player < flee_r) return CreatureState::FLEE;
            if (c.state_timer <= 0.0f) return CreatureState::WANDER;
            return CreatureState::IDLE;
        }

    } // anonymous namespace

    // ============================================================================
    // Dispatcher público
    // ============================================================================
    CreatureState decide_next_state(const Creature& c, const AIContext& ctx)
    {
        if (c.dead) return c.state;
        if (c.is_boss()) return decide_boss_action(c, ctx);
        if (c.is_hostile()) return decide_hostile_action(c, ctx);
        return decide_passive_action(c, ctx);
    }

    void on_state_exit(Creature& c, CreatureState old_state) 
    {
        if (old_state == CreatureState::TACKLE_JUMP) 
        {
            c.tackle_cooldown = config::BOSS_TACKLE_COOLDOWN;
            c.tackle_hit = false;
        }
    }

    void on_state_enter(Creature& c, CreatureState new_state, const AIContext& ctx, std::mt19937& rng, const height_map& map, float tile_size) 
    {
        switch (new_state) 
        {
            case CreatureState::IDLE:
                c.state_timer = 1.0f + (float)(rng() % 3);
                break;
            
            case CreatureState::WANDER:
                c.state_timer = 3.0f;
                pick_wander_target(c, map, tile_size, rng);
                break;
            
            case CreatureState::FLEE:
                c.state_timer = 2.0f;
                break;
            
            case CreatureState::CHASE:
                c.state_timer = 5.0f;
                break;
            
            case CreatureState::ATTACK:
                c.state_timer = 3.0f;
                break;
            
            case CreatureState::TACKLE_PREP:
                c.tackle_timer = config::BOSS_TACKLE_TELEGRAPH;
                c.tackle_target = ctx.player_pos;
                c.tackle_hit = false;
                break;
            
            case CreatureState::TACKLE_JUMP:
                c.tackle_timer = config::BOSS_TACKLE_JUMP_TIME;
                break;
            
            default:
                break;
        }
    }

    void execute_state(Creature& c, const AIContext& ctx, player& player_ref, float dt, const height_map& map, float tile_size, bool is_night, const Designar::DynArray<Prop>& props, const Designar::DynArray<Creature>& creatures, std::mt19937& rng) 
    {
        sf::Vector2f to_player = ctx.player_pos - c.position;
        
        switch (c.state)
        {
            case CreatureState::IDLE:
                break;
            
            case CreatureState::WANDER: 
            {
                sf::Vector2f to_target = c.wander_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                if (t_dist > 5.0f) 
                {
                    move_creature(c, to_target, dt, map, tile_size, is_night, props, creatures);
                }
                break;
            }
            
            case CreatureState::FLEE: 
            {
                if (ctx.dist_to_player > 0.001f) 
                {
                    sf::Vector2f away = -to_player;
                    move_creature(c, away, dt, map, tile_size, is_night, props, creatures);
                }
                break;
            }
            
            case CreatureState::CHASE: 
            {
                if (c.is_boss()) 
                {
                    if (ctx.dist_to_player >= config::BOSS_MELEE_RANGE) 
                    {
                        move_creature(c, to_player, dt, map, tile_size, is_night, props, creatures);
                    }
                } 
                else 
                {
                    if (ctx.dist_to_player > c.get_attack_radius()) 
                    {
                        move_creature(c, to_player, dt, map, tile_size, is_night, props, creatures);
                    }
                }
                break;
            }
            
            case CreatureState::ATTACK: 
            {
                if (c.attack_cooldown <= 0.0f) 
                {
                    player_ref.damage(c.get_melee_damage());
                    c.attack_cooldown = c.get_attack_cooldown();
                }
                break;
            }
            
            case CreatureState::TACKLE_PREP:
                break;
            
            case CreatureState::TACKLE_JUMP: 
            {
                sf::Vector2f to_target = c.tackle_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                if (t_dist > 10.0f) 
                {
                    // move_creature_fast NO cambia: el tackle sigue siendo un lunge directo
                    move_creature_fast(c, to_target, config::BOSS_TACKLE_JUMP_SPEED, dt, map, tile_size);
                }
                if (!c.tackle_hit && ctx.dist_to_player < config::BOSS_TACKLE_HIT_RADIUS) 
                {
                    player_ref.damage(c.get_tackle_damage());
                    c.tackle_hit = true;
                }
                break;
            }
            
            default:
                break;
        }
    }

    void move_creature(Creature& c, sf::Vector2f dir, float dt, const height_map& map, float tile_size, bool is_night, const Designar::DynArray<Prop>& props, const Designar::DynArray<Creature>& creatures) 
    {
        if (dir.x == 0.0f && dir.y == 0.0f) return;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len < 0.001f) return;
        dir.x /= len;
        dir.y /= len;
        
        float speed = c.get_speed();
        if (is_night && c.type == CreatureType::SHADOW) speed *= 1.5f;
        float step = speed * dt;
        
        const float mover_radius = c.get_radius();
        
        auto walkable = [&](float nx, float ny) -> bool {
            int tx = (int)(nx / tile_size + map.width / 2.0f);
            int ty = (int)(ny / tile_size + map.height / 2.0f);
            if (tx < 0 || tx >= map.width || ty < 0 || ty >= map.height) return false;
            if (map.at(tx, ty) <= 0.35f) return false;
            
            // Props: el boss los ignora (atraviesa), el resto colisiona.
            if (!c.is_boss()) 
            {
                for (const auto& prop : props) 
                {
                    if (prop.state == PropState::GONE) continue;
                    
                    bool is_tree = (prop.type == PropType::TREE ||
                                    prop.type == PropType::MANGO_TREE ||
                                    prop.type == PropType::LIANA_TREE);
                    if (is_tree) 
                    {
                        float tree_center_y = prop.position.y - (tile_size * 0.35f);
                        float pdx = nx - prop.position.x;
                        float pdy = ny - tree_center_y;
                        if (std::sqrt(pdx * pdx + pdy * pdy) < mover_radius + prop.collision_radius) return false;
                        continue;
                    }
                    
                    bool is_solid = (prop.type == PropType::LARGE_ROCK ||
                                    prop.type == PropType::HOUSE ||
                                    prop.type == PropType::ALTAR ||
                                    prop.type == PropType::PILA ||
                                    prop.type == PropType::TEMPLE_WALL ||
                                    (prop.type == PropType::TEMPLE_LOCK && prop.state == PropState::AVAILABLE));
                    if (!is_solid) continue;
                    
                    float pdx = nx - prop.position.x;
                    float pdy = ny - prop.position.y;
                    if (std::sqrt(pdx * pdx + pdy * pdy) < mover_radius + prop.collision_radius) return false;
                }
            }
            
            // NUEVO: criatura↔criatura. Boss también colisiona aquí (a diferencia de props).
            for (const auto& other : creatures) 
            {
                if (!creature_collides_with(c, other)) continue;
                float cdx = nx - other.position.x;
                float cdy = ny - other.position.y;
                float min_d = mover_radius + other.get_radius();
                if (cdx * cdx + cdy * cdy < min_d * min_d) return false;
            }
            
            return true;
        };
        
        // 1. Dirección directa
        if (walkable(c.position.x + dir.x * step, c.position.y + dir.y * step)) {
            c.position.x += dir.x * step;
            c.position.y += dir.y * step;
            return;
        }
        
        // 2. Steering (sin cambios)
        const float DEG2RAD = 3.14159265f / 180.0f;
        const float base_angle = std::atan2(dir.y, dir.x);
        const float offsets_deg[] = {
            20.0f, -20.0f, 40.0f, -40.0f, 60.0f, -60.0f, 80.0f, -80.0f,
            100.0f, -100.0f, 120.0f, -120.0f, 140.0f, -140.0f, 160.0f, -160.0f
        };
        
        for (float off_deg : offsets_deg) 
        {
            float a = base_angle + off_deg * DEG2RAD;
            float ddx = std::cos(a);
            float ddy = std::sin(a);
            float nx = c.position.x + ddx * step;
            float ny = c.position.y + ddy * step;
            if (walkable(nx, ny)) 
            {
                c.position.x = nx;
                c.position.y = ny;
                return;
            }
        }
    }

    void move_creature_fast(Creature& c, sf::Vector2f dir, float speed_override, float dt, const height_map& map, float tile_size) 
    {
        if (dir.x == 0.0f && dir.y == 0.0f) return;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len < 0.001f) return;
        dir.x /= len;
        dir.y /= len;
        
        float nx = c.position.x + dir.x * speed_override * dt;
        float ny = c.position.y + dir.y * speed_override * dt;
        
        int tx = (int)(nx / tile_size + map.width / 2.0f);
        int ty = (int)(ny / tile_size + map.height / 2.0f);
        if (tx >= 0 && tx < map.width && ty >= 0 && ty < map.height && map.at(tx, ty) > 0.35f) 
        {
            c.position.x = nx;
            c.position.y = ny;
        }
    }

    void pick_wander_target(Creature& c, const height_map& map, float tile_size, std::mt19937& rng) 
    {
        std::uniform_int_distribution<int> tx_dist(0, map.width - 1);
        std::uniform_int_distribution<int> ty_dist(0, map.height - 1);
        for (int i = 0; i < 50; ++i) 
        {
            int tx = tx_dist(rng);
            int ty = ty_dist(rng);
            if (map.at(tx, ty) > 0.42f) 
            {
                c.wander_target = sf::Vector2f(
                    (tx - map.width / 2.0f) * tile_size,
                    (ty - map.height / 2.0f) * tile_size
                );
                return;
            }
        }
    }

} // namespace ai