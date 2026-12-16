#include "../include/creature.hpp"
#include "../include/player.hpp"
#include <cmath>

float Creature::get_radius() const 
{
    switch (type) {
        case CreatureType::SQUIRREL: return 10.0f;
        case CreatureType::BIRD:     return 8.0f;
        case CreatureType::SHADOW:   return 18.0f;
    }
    return 10.0f;
}

float Creature::get_speed() const 
{
    switch (type) {
        case CreatureType::SQUIRREL: return 60.0f;
        case CreatureType::BIRD:     return 100.0f;
        case CreatureType::SHADOW:   return 80.0f;
    }
    return 60.0f;
}

float Creature::get_max_hp() const 
{
    switch (type) {
        case CreatureType::SQUIRREL: return 10.0f;
        case CreatureType::BIRD:     return 5.0f;
        case CreatureType::SHADOW:   return 30.0f;
    }
    return 10.0f;
}

const char* Creature::get_name() const 
{
    switch (type) {
        case CreatureType::SQUIRREL: return "Ardilla";
        case CreatureType::BIRD:     return "Ave";
        case CreatureType::SHADOW:   return "Sombra";
    }
    return "Criatura";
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
    
    // --- Sombras (3-5 por isla, no en central) ---
    if (!is_central) 
    {
        std::uniform_int_distribution<int> sh_dist(config::SHADOW_COUNT_MIN, config::SHADOW_COUNT_MAX);
        int sh_count = sh_dist(local_rng);
        for (int i = 0; i < sh_count; ++i) 
        {
            Creature c;
            c.id = next_id++;
            c.type = CreatureType::SHADOW;
            c.max_hp = c.get_max_hp();
            c.hp = c.max_hp;
            c.state = CreatureState::IDLE;
            c.state_timer = 1.0f + (local_rng() % 3);
            c.position = pick_pos();
            creatures.append(c);
        }
    }
}


void CreatureManager::update(float dt, float playtime, player& player_ref, const height_map& map, float tile_size, bool is_night)                                      
{
    // =====================================================================
    // FSM (Finite State Machine) para IA de criaturas.
    // Estados: IDLE, WANDER, FLEE, CHASE, ATTACK, DEAD.
    //
    // Para migrar a árbol de decisión en el futuro:
    //   Cada caso del switch es una función que recibe el estado actual
    //   y devuelve el siguiente. Basta reemplazar el switch por una
    //   llamada a decide_next_state(creature, player, world_state).
    // =====================================================================

    (void)playtime;
    sf::Vector2f player_pos = player_ref.get_position();
    
    auto move_creature = [&](Creature& c, sf::Vector2f dir) 
    {
        if (dir.x == 0.0f && dir.y == 0.0f) return;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len < 0.001f) return;
        dir.x /= len;
        dir.y /= len;
        
        float speed = c.get_speed();
        // Buff de noche para sombras
        if (is_night && c.type == CreatureType::SHADOW) speed *= 1.5f;
        
        float nx = c.position.x + dir.x * speed * dt;
        float ny = c.position.y + dir.y * speed * dt;
        
        int tx = (int)(nx / tile_size + map.width / 2.0f);
        int ty = (int)(ny / tile_size + map.height / 2.0f);
        if (tx >= 0 && tx < map.width && ty >= 0 && ty < map.height && map.at(tx, ty) > 0.35f) 
        {
            c.position.x = nx;
            c.position.y = ny;
        }
    };
    
    auto pick_wander_target = [&](Creature& c) 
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
    };
    
    for (auto& c : creatures) 
    {
        if (c.dead) continue;
        if (c.attack_cooldown > 0.0f) c.attack_cooldown -= dt;
        
        // Distancia al jugador
        sf::Vector2f to_player = player_pos - c.position;
        float dist_to_player = std::sqrt(to_player.x * to_player.x + to_player.y * to_player.y);
        
        switch (c.state) 
        {
            case CreatureState::IDLE:
            {
                c.state_timer -= dt;
                if (c.state_timer <= 0.0f) 
                {
                    pick_wander_target(c);
                    c.state = CreatureState::WANDER;
                    c.state_timer = 3.0f;
                }
                // Si jugador se acerca, huir (pasivas) o perseguir (hostiles)
                if (c.is_hostile() && dist_to_player < config::SHADOW_CHASE_RADIUS) 
                {
                    c.state = CreatureState::CHASE;
                    c.state_timer = 5.0f;
                } 
                else if (!c.is_hostile()) 
                {
                    float flee_r = (c.type == CreatureType::BIRD) ? config::BIRD_FLEE_RADIUS : config::SQUIRREL_FLEE_RADIUS;
                    if (dist_to_player < flee_r) 
                    {
                        c.state = CreatureState::FLEE;
                        c.state_timer = 2.0f;
                    }
                }
                break;
            }
            case CreatureState::WANDER:
            {
                // Moverse hacia wander_target
                sf::Vector2f to_target = c.wander_target - c.position;
                float t_dist = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
                
                if (t_dist > 5.0f) 
                {
                    move_creature(c, to_target);
                } 
                else 
                {
                    c.state = CreatureState::IDLE;
                    c.state_timer = 1.0f + (rng() % 3);
                    break;
                }
                
                c.state_timer -= dt;
                if (c.state_timer <= 0.0f) 
                {
                    c.state = CreatureState::IDLE;
                    c.state_timer = 2.0f;
                }
                
                // Chequeos de jugador
                if (c.is_hostile() && dist_to_player < config::SHADOW_CHASE_RADIUS) 
                {
                    c.state = CreatureState::CHASE;
                    c.state_timer = 5.0f;
                } 
                else if (!c.is_hostile()) 
                {
                    float flee_r = (c.type == CreatureType::BIRD) ? config::BIRD_FLEE_RADIUS : config::SQUIRREL_FLEE_RADIUS;
                    if (dist_to_player < flee_r) 
                    {
                        c.state = CreatureState::FLEE;
                        c.state_timer = 2.0f;
                    }
                }
                break;
            }
            case CreatureState::FLEE:
            {
                // Huir: moverse en dirección opuesta al jugador
                if (dist_to_player > 0.001f) 
                {
                    sf::Vector2f away = -to_player;
                    move_creature(c, away);
                }
                
                c.state_timer -= dt;
                float flee_r = (c.type == CreatureType::BIRD) ? config::BIRD_FLEE_RADIUS : config::SQUIRREL_FLEE_RADIUS;
                
                if (c.state_timer <= 0.0f || dist_to_player > flee_r * 1.5f) 
                {
                    pick_wander_target(c);
                    c.state = CreatureState::WANDER;
                    c.state_timer = 3.0f;
                }
                break;
            }
            case CreatureState::CHASE:
            {
                // Perseguir al jugador
                if (dist_to_player > config::SHADOW_ATTACK_RADIUS) 
                {
                    move_creature(c, to_player);
                } 
                else 
                {
                    // Muy cerca: pasar a ATTACK (aunque el daño no se aplica aún)
                    c.state = CreatureState::ATTACK;
                    c.state_timer = 3.0f;
                }
                
                c.state_timer -= dt;
                if (c.state_timer <= 0.0f || dist_to_player > config::SHADOW_CHASE_RADIUS * 1.5f) 
                {
                    pick_wander_target(c);
                    c.state = CreatureState::WANDER;
                    c.state_timer = 3.0f;
                }
                break;
            }
            case CreatureState::ATTACK:
            {
                // En rango de ataque: golpear si cooldown listo
                if (dist_to_player > config::SHADOW_ATTACK_RADIUS * 1.5f) 
                {
                    c.state = CreatureState::CHASE;
                    c.state_timer = 5.0f;
                } 
                else if (c.attack_cooldown <= 0.0f) 
                {
                    // Golpear al jugador
                    player_ref.damage(config::SHADOW_ATTACK_DAMAGE);
                    c.attack_cooldown = config::SHADOW_ATTACK_COOLDOWN;
                }
                
                c.state_timer -= dt;
                if (c.state_timer <= 0.0f) 
                {
                    c.state = CreatureState::CHASE;
                    c.state_timer = 5.0f;
                }
                break;
            }
            default:
                break;
        }
    }
}

void CreatureManager::draw(sf::RenderWindow& window, float playtime) 
{
    (void)playtime;
    for (const auto& c : creatures) 
    {
        if (c.dead) continue;
        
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
        }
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