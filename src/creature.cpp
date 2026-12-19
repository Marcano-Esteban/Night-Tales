#include "../include/creature.hpp"
#include "../include/player.hpp"
#include "../include/creature_ai.hpp"
#include <cmath>

float Creature::get_radius() const 
{
    switch (type) 
    {
        case CreatureType::SQUIRREL: return 10.0f;
        case CreatureType::BIRD:     return 8.0f;
        case CreatureType::SHADOW:   return 18.0f;
        case CreatureType::BOSS_1:   return config::BOSS_1_RADIUS;
        case CreatureType::BOSS_2:   return config::BOSS_2_RADIUS;
        case CreatureType::BOSS_3:   return config::BOSS_3_RADIUS;
        case CreatureType::IGUANA:   return config::IGUANA_RADIUS;
    }
    return 10.0f;
}

float Creature::get_speed() const 
{
    switch (type) 
    {
        case CreatureType::SQUIRREL: return 60.0f;
        case CreatureType::BIRD:     return 100.0f;
        case CreatureType::SHADOW:   return 80.0f;
        case CreatureType::BOSS_1:   return config::BOSS_1_SPEED;
        case CreatureType::BOSS_2:   return config::BOSS_2_SPEED;
        case CreatureType::BOSS_3:   return config::BOSS_3_SPEED;
        case CreatureType::IGUANA:   return config::IGUANA_SPEED;
    }
    return 60.0f;
}

float Creature::get_max_hp() const 
{
    switch (type) 
    {
        case CreatureType::SQUIRREL: return 10.0f;
        case CreatureType::BIRD:     return 5.0f;
        case CreatureType::SHADOW:   return 30.0f;
        case CreatureType::BOSS_1:   return config::BOSS_1_MAX_HP;
        case CreatureType::BOSS_2:   return config::BOSS_2_MAX_HP;
        case CreatureType::BOSS_3:   return config::BOSS_3_MAX_HP;
        case CreatureType::IGUANA:   return config::IGUANA_MAX_HP;
    }
    return 10.0f;
}

const char* Creature::get_name() const 
{
    switch (type) 
    {
        case CreatureType::SQUIRREL: return "Ardilla";
        case CreatureType::BIRD:     return "Ave";
        case CreatureType::SHADOW:   return "Sombra";
        case CreatureType::BOSS_1:   return "Guardian Rojo";
        case CreatureType::BOSS_2:   return "Guardian Verde";
        case CreatureType::BOSS_3:   return "Guardian Azul";
        case CreatureType::IGUANA:   return "Iguana";
    }
    return "Criatura";
}

int Creature::get_boss_variant() const 
{
    if (type == CreatureType::BOSS_1) return 1;
    if (type == CreatureType::BOSS_2) return 2;
    if (type == CreatureType::BOSS_3) return 3;
    return 0;
}

float Creature::get_melee_damage() const 
{
    switch (type) 
    {
        case CreatureType::BOSS_1:  return config::BOSS_1_MELEE_DAMAGE;
        case CreatureType::BOSS_2:  return config::BOSS_2_MELEE_DAMAGE;
        case CreatureType::BOSS_3:  return config::BOSS_3_MELEE_DAMAGE;
        case CreatureType::SHADOW:  return config::SHADOW_ATTACK_DAMAGE;
        case CreatureType::IGUANA:  return config::IGUANA_MELEE_DAMAGE;
        default:                    return 0.0f;
    }
}

float Creature::get_tackle_damage() const 
{
    switch (type) {
        case CreatureType::BOSS_1: return config::BOSS_1_TACKLE_DAMAGE;
        case CreatureType::BOSS_2: return config::BOSS_2_TACKLE_DAMAGE;
        case CreatureType::BOSS_3: return config::BOSS_3_TACKLE_DAMAGE;
        default: return 0.0f;
    }
}

float Creature::get_chase_radius() const 
{
    switch (type) 
    {
        case CreatureType::SHADOW:  return config::SHADOW_CHASE_RADIUS;
        case CreatureType::IGUANA:  return config::IGUANA_CHASE_RADIUS;
        case CreatureType::BOSS_1:
        case CreatureType::BOSS_2:
        case CreatureType::BOSS_3:  return config::BOSS_CHASE_RADIUS;
        default:                    return 0.0f;
    }
}

float Creature::get_attack_radius() const 
{
    switch (type) 
    {
        case CreatureType::SHADOW:  return config::SHADOW_ATTACK_RADIUS;
        case CreatureType::IGUANA:  return config::IGUANA_ATTACK_RADIUS;
        case CreatureType::BOSS_1:
        case CreatureType::BOSS_2:
        case CreatureType::BOSS_3:  return config::BOSS_MELEE_RANGE;
        default:                    return 0.0f;
    }
}

float Creature::get_attack_cooldown() const 
{
    switch (type) 
    {
        case CreatureType::SHADOW:  return config::SHADOW_ATTACK_COOLDOWN;
        case CreatureType::IGUANA:  return config::IGUANA_ATTACK_COOLDOWN;
        case CreatureType::BOSS_1:
        case CreatureType::BOSS_2:
        case CreatureType::BOSS_3:  return config::BOSS_MELEE_COOLDOWN;
        default:                    return 1.5f;
    }
}

bool Creature::is_hostile() const 
{
    return type == CreatureType::SHADOW 
        || type == CreatureType::IGUANA 
        || is_boss();
}

CreatureManager::CreatureManager() 
{
    rng.seed(42);
}

void CreatureManager::generate_for_island(unsigned int island_seed, const height_map& map, float tile_size, bool is_central, bool is_temple)                                
{
    std::mt19937 local_rng(island_seed + 77777u);
    
    auto pick_pos = [&]() -> sf::Vector2f {
        std::uniform_int_distribution<int> tx_dist(0, map.width - 1);
        std::uniform_int_distribution<int> ty_dist(0, map.height - 1);
        for (int attempt = 0; attempt < 100; ++attempt) 
        {
            int tx = tx_dist(local_rng);
            int ty = ty_dist(local_rng);
            float h = map.at(tx, ty);
            if (h > 0.42f && h < 0.65f) 
            {
                return sf::Vector2f(
                    (tx - map.width / 2.0f) * tile_size,
                    (ty - map.height / 2.0f) * tile_size
                );
            }
        }
        return sf::Vector2f(0.0f, 0.0f);
    };
    
    // --- Ardillas (1-2 por isla, no en templo) ---
    if (!is_temple) 
    {
        std::uniform_int_distribution<int> sq_dist(1, 2);
        int sq_count = sq_dist(local_rng);
        for (int i = 0; i < sq_count; ++i) 
        {
            Creature c;
            c.id = next_id++;
            c.type = CreatureType::SQUIRREL;
            c.max_hp = c.get_max_hp();
            c.hp = c.max_hp;
            c.state = CreatureState::IDLE;
            c.state_timer = 1.0f + (local_rng() % 3);
            c.position = pick_pos();
            creatures.append(c);
        }
    }
    
    // --- Aves (50% prob, no en templo) ---
    if (!is_temple) 
    {
        std::uniform_real_distribution<float> prob(0.0f, 1.0f);
        if (prob(local_rng) < 0.5f) 
        {
            Creature c;
            c.id = next_id++;
            c.type = CreatureType::BIRD;
            c.max_hp = c.get_max_hp();
            c.hp = c.max_hp;
            c.state = CreatureState::IDLE;
            c.state_timer = 1.0f;
            c.position = pick_pos();
            creatures.append(c);
        }
    }
}

void CreatureManager::respawn_for_time(bool is_night,unsigned int island_seed,const height_map& map, float tile_size, bool is_central, sf::Vector2f player_pos)
{
    // Drop existing SHADOW and IGUANA (keep squirrels, birds, bosses)
    Designar::DynArray<Creature> filtered;
    for (const auto& c : creatures) 
    {
        if (c.type == CreatureType::SHADOW || c.type == CreatureType::IGUANA) continue;
        filtered.append(c);
    }
    creatures = filtered;
    
    // Central island has no hostiles
    if (is_central) return;
    
    std::mt19937 local_rng(island_seed + (is_night ? 55555u : 99999u));
    
    auto pick_pos = [&]() -> sf::Vector2f {
        std::uniform_int_distribution<int> tx_dist(0, map.width - 1);
        std::uniform_int_distribution<int> ty_dist(0, map.height - 1);
        for (int attempt = 0; attempt < 100; ++attempt) 
        {
            int tx = tx_dist(local_rng);
            int ty = ty_dist(local_rng);
            float h = map.at(tx, ty);
            if (h > 0.42f && h < 0.65f) 
            {
                sf::Vector2f pos(
                    (tx - map.width / 2.0f) * tile_size,
                    (ty - map.height / 2.0f) * tile_size
                );
                float dx = pos.x - player_pos.x;
                float dy = pos.y - player_pos.y;
                if (std::sqrt(dx*dx + dy*dy) < 100.0f) continue;   // avoid spawn on player
                return pos;
            }
        }
        return sf::Vector2f(0.0f, 0.0f);
    };
    
    CreatureType type;
    int min_c, max_c;
    if (is_night) 
    {
        type = CreatureType::SHADOW;
        min_c = config::SHADOW_COUNT_MIN;
        max_c = config::SHADOW_COUNT_MAX;
    } 
    else 
    {
        type = CreatureType::IGUANA;
        min_c = config::IGUANA_COUNT_MIN;
        max_c = config::IGUANA_COUNT_MAX;
    }
    
    std::uniform_int_distribution<int> count_dist(min_c, max_c);
    int count = count_dist(local_rng);
    
    for (int i = 0; i < count; ++i) 
    {
        Creature c;
        c.id = next_id++;
        c.type = type;
        c.max_hp = c.get_max_hp();
        c.hp = c.max_hp;
        c.state = CreatureState::IDLE;
        c.state_timer = 1.0f + (local_rng() % 3);
        c.position = pick_pos();
        creatures.append(c);
    }
}

void CreatureManager::update(float dt, float playtime, player& player_ref, const height_map& map, float tile_size, bool is_night, const Designar::DynArray<Prop>& props) 
{
    (void)playtime;
    
    sf::Vector2f player_pos = player_ref.get_position();
    
    for (auto& c : creatures) 
    {
        if (c.dead) continue;
        
        if (c.attack_cooldown > 0.0f) c.attack_cooldown -= dt;
        if (c.tackle_cooldown > 0.0f) c.tackle_cooldown -= dt;
        
        // Decrementar timer del estado actual
        if (c.state == CreatureState::TACKLE_PREP || c.state == CreatureState::TACKLE_JUMP) 
        {
            if (c.tackle_timer > 0.0f) c.tackle_timer -= dt;
        } 
        else 
        {
            if (c.state_timer > 0.0f) c.state_timer -= dt;
        }
        
        // Contexto para la IA
        ai::AIContext ctx;
        ctx.player_pos = player_pos;
        ctx.dist_to_player = std::sqrt(
            (c.position.x - player_pos.x) * (c.position.x - player_pos.x) +
            (c.position.y - player_pos.y) * (c.position.y - player_pos.y)
        );
        ctx.is_night = is_night;
        
        // 1. Decidir (pura)
        CreatureState next = ai::decide_next_state(c, ctx);
        
        // 2. Transición (side effects)
        if (next != c.state) 
        {
            ai::on_state_exit(c, c.state);
            ai::on_state_enter(c, next, ctx, rng, map, tile_size);
            c.state = next;
        }
        
        // 3. Ejecutar acción del estado actual
        ai::execute_state(c, ctx, player_ref, dt, map, tile_size, is_night, props, creatures, rng);
    }
}

void CreatureManager::draw_one(sf::RenderWindow& window, const Creature& c) 
{
    if (c.dead) return;
    
    switch (c.type) 
    {
        case CreatureType::SQUIRREL: 
        {
            float r = c.get_radius();
            sf::CircleShape body(r);
            body.setOrigin(sf::Vector2f(r, r));
            body.setPosition(c.position);
            body.setFillColor(sf::Color(139, 90, 43));
            body.setOutlineColor(sf::Color(60, 40, 20));
            body.setOutlineThickness(1.5f);
            window.draw(body);
            break;
        }
        case CreatureType::BIRD: 
        {
            float r = c.get_radius();
            sf::ConvexShape bird;
            bird.setPointCount(3);
            bird.setPoint(0, sf::Vector2f(-r, 0));
            bird.setPoint(1, sf::Vector2f(r, 0));
            bird.setPoint(2, sf::Vector2f(0, -r * 1.5f));
            bird.setPosition(c.position);
            bird.setFillColor(sf::Color(140, 180, 220));
            bird.setOutlineColor(sf::Color(60, 80, 120));
            bird.setOutlineThickness(1.5f);
            window.draw(bird);
            break;
        }
        case CreatureType::SHADOW: 
        {
            float w = 30.0f;
            float h = 50.0f;
            
            sf::RectangleShape body(sf::Vector2f(w, h));
            body.setOrigin(sf::Vector2f(w / 2.0f, h));
            body.setPosition(c.position);
            body.setFillColor(sf::Color(20, 10, 30, 230));
            body.setOutlineColor(sf::Color(80, 40, 120));
            body.setOutlineThickness(1.5f);
            window.draw(body);
            
            float head_r = 12.0f;
            sf::CircleShape head(head_r);
            head.setOrigin(sf::Vector2f(head_r, head_r));
            head.setPosition(sf::Vector2f(c.position.x, c.position.y - h - head_r * 0.5f));
            head.setFillColor(sf::Color(20, 10, 30, 230));
            head.setOutlineColor(sf::Color(80, 40, 120));
            head.setOutlineThickness(1.5f);
            window.draw(head);
            
            float eye_r = 2.5f;
            float eye_offset = 5.0f;
            float eye_y = c.position.y - h - head_r * 0.5f;
            for (int i = -1; i <= 1; i += 2) 
            {
                sf::CircleShape eye(eye_r);
                eye.setOrigin(sf::Vector2f(eye_r, eye_r));
                eye.setPosition(sf::Vector2f(c.position.x + i * eye_offset, eye_y));
                eye.setFillColor(sf::Color(200, 100, 255));
                window.draw(eye);
            }
            break;
        }
        case CreatureType::BOSS_1:
        case CreatureType::BOSS_2:
        case CreatureType::BOSS_3:
        {
            // Colores por variante
            sf::Color body_color(30, 20, 40, 240);
            sf::Color outline_color(200, 50, 50);   // rojo por defecto
            sf::Color eye_color(255, 80, 80);
            
            if (c.type == CreatureType::BOSS_2) 
            {
                outline_color = sf::Color(50, 200, 50);
                eye_color = sf::Color(80, 255, 80);
            } 
            else if (c.type == CreatureType::BOSS_3) 
            {
                outline_color = sf::Color(50, 50, 200);
                eye_color = sf::Color(80, 80, 255);
            }
            
            // Preparación del tackle: boss más oscuro (telegraph)
            if (c.state == CreatureState::TACKLE_PREP) 
            {
                body_color = sf::Color(10, 5, 15, 255);
                outline_color = sf::Color(outline_color.r / 2, outline_color.g / 2, outline_color.b / 2);
            }
            
            // Cuerpo (rectángulo vertical, más grande que sombra)
            float w = 42.0f;
            float h = 68.0f;
            sf::RectangleShape body(sf::Vector2f(w, h));
            body.setOrigin(sf::Vector2f(w / 2.0f, h));
            body.setPosition(c.position);
            body.setFillColor(body_color);
            body.setOutlineColor(outline_color);
            body.setOutlineThickness(3.0f);
            window.draw(body);
            
            // Cabeza (círculo)
            float head_r = 16.0f;
            sf::CircleShape head(head_r);
            head.setOrigin(sf::Vector2f(head_r, head_r));
            head.setPosition(sf::Vector2f(c.position.x, c.position.y - h - head_r * 0.5f));
            head.setFillColor(body_color);
            head.setOutlineColor(outline_color);
            head.setOutlineThickness(3.0f);
            window.draw(head);
            
            // Ojos brillantes
            float eye_r = 3.5f;
            float eye_offset = 7.0f;
            float eye_y = c.position.y - h - head_r * 0.5f;
            for (int i = -1; i <= 1; i += 2) 
            {
                sf::CircleShape eye(eye_r);
                eye.setOrigin(sf::Vector2f(eye_r, eye_r));
                eye.setPosition(sf::Vector2f(c.position.x + i * eye_offset, eye_y));
                eye.setFillColor(eye_color);
                window.draw(eye);
            }
            break;
        }
        case CreatureType::IGUANA:
        {
            float w = 20.0f;
            float h = 28.0f;
            
            // Tail (small triangle pointing down)
            sf::ConvexShape tail;
            tail.setPointCount(3);
            tail.setPoint(0, sf::Vector2f(-5.0f, 0.0f));
            tail.setPoint(1, sf::Vector2f( 5.0f, 0.0f));
            tail.setPoint(2, sf::Vector2f( 0.0f, 12.0f));
            tail.setPosition(sf::Vector2f(c.position.x, c.position.y));
            tail.setFillColor(sf::Color(60, 140, 60));
            tail.setOutlineColor(sf::Color(30, 70, 30));
            tail.setOutlineThickness(1.5f);
            window.draw(tail);
            
            // Body
            sf::RectangleShape body(sf::Vector2f(w, h));
            body.setOrigin(sf::Vector2f(w / 2.0f, h));
            body.setPosition(c.position);
            body.setFillColor(sf::Color(60, 140, 60));
            body.setOutlineColor(sf::Color(30, 70, 30));
            body.setOutlineThickness(1.5f);
            window.draw(body);
            
            // Legs (4 small rectangles)
            sf::RectangleShape leg(sf::Vector2f(8.0f, 4.0f));
            leg.setFillColor(sf::Color(60, 140, 60));
            leg.setOutlineColor(sf::Color(30, 70, 30));
            leg.setOutlineThickness(1.0f);
            
            leg.setPosition(sf::Vector2f(c.position.x - w / 2.0f - 6.0f, c.position.y - h + 6.0f));
            window.draw(leg);
            leg.setPosition(sf::Vector2f(c.position.x + w / 2.0f - 2.0f, c.position.y - h + 6.0f));
            window.draw(leg);
            leg.setPosition(sf::Vector2f(c.position.x - w / 2.0f - 6.0f, c.position.y - 8.0f));
            window.draw(leg);
            leg.setPosition(sf::Vector2f(c.position.x + w / 2.0f - 2.0f, c.position.y - 8.0f));
            window.draw(leg);
            
            // Head
            float head_r = 8.0f;
            sf::CircleShape head(head_r);
            head.setOrigin(sf::Vector2f(head_r, head_r));
            head.setPosition(sf::Vector2f(c.position.x, c.position.y - h - head_r * 0.5f));
            head.setFillColor(sf::Color(60, 140, 60));
            head.setOutlineColor(sf::Color(30, 70, 30));
            head.setOutlineThickness(1.5f);
            window.draw(head);
            
            // Yellow eyes
            float eye_r = 2.5f;
            float eye_offset = 4.0f;
            float eye_y = c.position.y - h - head_r * 0.5f;
            for (int i = -1; i <= 1; i += 2) 
            {
                sf::CircleShape eye(eye_r);
                eye.setOrigin(sf::Vector2f(eye_r, eye_r));
                eye.setPosition(sf::Vector2f(c.position.x + i * eye_offset, eye_y));
                eye.setFillColor(sf::Color(240, 220, 60));
                window.draw(eye);
            }
            break;
        }
    }

}

void CreatureManager::draw(sf::RenderWindow& window, float playtime) 
{
    (void)playtime;
    for (const auto& c : creatures) 
    {
        draw_one(window, c);
    }
}

Creature* CreatureManager::find_attackable(sf::Vector2f player_pos, float player_radius) 
{
    Creature* best = nullptr;
    float min_dist = 1e9f;
    for (auto& c : creatures) 
    {
        if (c.dead) continue;
        float dx = player_pos.x - c.position.x;
        float dy = player_pos.y - c.position.y;
        float dist = std::sqrt(dx*dx + dy*dy);
        if (dist < player_radius + c.get_radius() + config::PLAYER_ATTACK_RANGE && dist < min_dist) 
        {
            best = &c;
            min_dist = dist;
        }
    }
    return best;
}

bool CreatureManager::damage_creature(Creature* c, float damage) 
{
    if (!c || c->dead) return false;
    c->hp -= damage;
    c->damaged = true;
    if (c->hp <= 0.0f) 
    {
        c->hp = 0.0f;
        c->dead = true;
        return true;
    }
    return false;
}

int CreatureManager::count_alive() const 
{
    int n = 0;
    for (const auto& c : creatures) if (!c.dead) n++;
    return n;
}

void CreatureManager::spawn_boss(CreatureType type, sf::Vector2f pos) 
{
    Creature c;
    c.id = next_id++;
    c.type = type;
    c.max_hp = c.get_max_hp();
    c.hp = c.max_hp;
    c.state = CreatureState::IDLE;
    c.state_timer = 1.5f;
    c.position = pos;
    creatures.append(c);
}