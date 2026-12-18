#include "../include/player.hpp"
#include "../include/config.hpp" 
#include <cmath>
#include <algorithm>
#include <iostream>

player::player(float x, float y, CharacterType type, SpriteSheet* sheet) : position(x, y), sprite_sheet(sheet), character(type), 
    speed(config::PLAYER_BASE_SPEED), radius(config::PLAYER_BASE_RADIUS), can_walk(false), inventory(get_character_def(type).inventory_slots) 
{
    const auto& def = get_character_def(type);
    
    speed = config::PLAYER_BASE_SPEED * def.speed_mult;
    climb_duration_up = config::PLAYER_CLIMB_DURATION / def.climb_speed_mult;
    climb_duration_down = config::PLAYER_CLIMB_DURATION / def.climb_speed_mult;
    
    stats.max_health = def.max_health;
    stats.health = def.max_health;
    stats.max_sanity = def.max_sanity;
    stats.sanity = def.max_sanity;
    hunger_decay_per_second = def.hunger_decay;
    
    if (sprite_sheet) 
    {
        // Crear el sprite con la textura
        sprite.emplace(sprite_sheet->get_texture());
        
        // Configurar frame inicial
        apply_frame();
        sprite->setScale(sf::Vector2f(sprite_scale, sprite_scale));
        sprite->setPosition(position);
    }
}

void player::apply_frame() 
{
    if (!sprite_sheet || !sprite) return;
    
    std::string frame_name = current_animation + "_" + std::to_string(current_frame);
    sf::IntRect rect = sprite_sheet->get_frame(frame_name);
    
    if (rect.size.x == 0) 
    {
        rect = sprite_sheet->get_frame("idle_0");
        if (rect.size.x == 0) return;
    }
    
    sprite->setTextureRect(rect);
    sprite->setOrigin(sf::Vector2f(rect.size.x / 2.0f, rect.size.y * foot_offset));
}

void player::set_animation(const std::string& anim) 
{
    if (current_animation == anim) return;
    current_animation = anim;
    current_frame = 0;
    animation_timer = 0.0f;
    apply_frame();
}

void player::update_animation(float dt) 
{
    if (!sprite_sheet) return;
    
    // Velocidad de animación por tipo
    float frame_duration = config::ANIM_IDLE_FRAME_DURATION;
    if (current_animation == "walk") frame_duration = config::ANIM_WALK_FRAME_DURATION;
    else if (current_animation == "run")  frame_duration = config::ANIM_RUN_FRAME_DURATION;
    
    animation_timer += dt;
    if (animation_timer < frame_duration) return;
    
    animation_timer -= frame_duration;
    current_frame++;
    
    // Si el siguiente frame no existe, volver al 0
    std::string next_name = current_animation + "_" + std::to_string(current_frame);
    if (!sprite_sheet->has_frame(next_name)) 
    {
        current_frame = 0;
    }
    
    apply_frame();
}

bool player::is_valid_position(float x, float y, const height_map& map, float tile_size, 
                                const Designar::DynArray<Prop>& props, const Designar::DynArray<Creature>& creatures)
{                   
    int tile_x = static_cast<int>(x / tile_size + map.width / 2.0f);
    int tile_y = static_cast<int>(y / tile_size + map.height / 2.0f);
    
    if (tile_x < 0 || tile_x >= map.width || tile_y < 0 || tile_y >= map.height) return false;
    if (map.at(tile_x, tile_y) <= 0.35f) return false;
    
    // Colisión con props (existente)
    for (const auto& prop : props) 
    {
        bool is_tree = (prop.type == PropType::TREE || prop.type == PropType::MANGO_TREE || prop.type == PropType::LIANA_TREE);

        if (is_tree) 
        {
            float tree_center_y = prop.position.y - (tile_size * 0.35f);
            float dx = x - prop.position.x;
            float dy = y - tree_center_y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < radius + prop.collision_radius) return false;
        }
        
       if (prop.type == PropType::LARGE_ROCK || prop.type == PropType::HOUSE || prop.type == PropType::ALTAR || 
                prop.type == PropType::PILA || prop.type == PropType::TEMPLE_WALL) 
        {
            float dx = x - prop.position.x;
            float dy = y - prop.position.y;
            if (std::sqrt(dx*dx + dy*dy) < radius + prop.collision_radius) return false;
        }
        
        // TEMPLE_LOCK: solo colisiona si está cerrada (AVAILABLE)
        if (prop.type == PropType::TEMPLE_LOCK && prop.state == PropState::AVAILABLE) 
        {
            float dx = x - prop.position.x;
            float dy = y - prop.position.y;
            if (std::sqrt(dx*dx + dy*dy) < radius + prop.collision_radius) return false;
        }
    }
    
    // Colisión con criaturas: sombras, iguanas y bosses vivos
    for (const auto& c : creatures) 
    {
        if (c.dead) continue;
        if (c.type != CreatureType::SHADOW && c.type != CreatureType::IGUANA && !c.is_boss()) continue;
        
        float dx = x - c.position.x;
        float dy = y - c.position.y;
        if (std::sqrt(dx*dx + dy*dy) < radius + c.get_radius()) return false;
    }
    return true;
}

void player::update(float dt, float playtime, const height_map& map, float tile_size, 
                    Designar::DynArray<Prop>& props, const Designar::DynArray<Creature>& creatures)                           
{
    if (attack_cooldown > 0.0f) attack_cooldown -= dt;
    if (attack_anim_timer > 0.0f) attack_anim_timer -= dt;

    // ===== ESTADOS DE ESCALADA =====
    if (state == PlayerState::CLIMBING) 
    {
        climb_timer += dt;
        float progress = std::min(1.0f, climb_timer / climb_duration_up);
        int alpha = (int)(255 * (1.0f - progress));
        sprite->setColor(sf::Color(255, 255, 255, alpha));
        
        if (climb_timer >= climb_duration_up) 
        {
            state = PlayerState::AT_TOP;
            climb_timer = 0.0f;
            sprite->setColor(sf::Color(255, 255, 255, 0));
        }
        sprite->setPosition(position);
        return;
    }

    if (state == PlayerState::HARVESTING) 
    {
        harvest_timer += dt;
        
        if (harvest_timer >= harvest_duration) 
        {
            if (harvest_target) 
            {
                const auto& cfg = get_prop_config(harvest_target->type);
                ItemType item = prop_type_to_item(harvest_target->type);
                
                // La flor de sueño NO recibe harvest_bonus (es ítem especial).
                // Káiser con bonus +2 daría 3 flores de 1 recolección. No queremos eso.
                int amount = cfg.harvest_amount;
                if (harvest_target->type != PropType::DREAM_FLOWER) 
                {
                    amount += get_character_def(character).harvest_bonus;
                }
                
                int added = inventory.add_item(item, amount);
                if (added > 0) 
                {
                    if (cfg.respawn_days > 0.0f) 
                    {
                        harvest_target->state = PropState::DEPLETED;
                        harvest_target->respawn_at_playtime = playtime + cfg.respawn_days * config::DAY_DURATION_SECONDS;
                    } 
                    else 
                    {
                        harvest_target->state = PropState::GONE;
                    }
                }
            }
            state = PlayerState::NORMAL;
            harvest_target = nullptr;
            harvest_timer = 0.0f;
            harvest_duration = 0.0f;
        }
        sprite->setPosition(position);
        return;
    }
    
    if (state == PlayerState::AT_TOP) 
    {
        climb_timer += dt;
        if (climb_timer >= config::PLAYER_CLIMB_TOP_DURATION)  
        {
            if (climbing_target && climbing_target->state == PropState::AVAILABLE) 
            {
                const auto& cfg = get_prop_config(climbing_target->type);
                ItemType item = prop_type_to_item(climbing_target->type);
                int total = cfg.harvest_amount + get_character_def(character).harvest_bonus;

                // Si es árbol con lianas, dar lianas en vez de ramas
                if (climbing_target->type == PropType::TREE && climbing_target->has_lianas) 
                {
                    item = ItemType::LIANA;
                }

                int added = inventory.add_item(item, total);
                if (added > 0) 
                {
                    if (cfg.respawn_days > 0.0f) 
                    {
                        climbing_target->state = PropState::DEPLETED;
                        climbing_target->respawn_at_playtime = playtime + cfg.respawn_days * config::DAY_DURATION_SECONDS;
                    } 
                    else 
                    {
                        climbing_target->state = PropState::GONE;
                    }
                }
            }
            state = PlayerState::DESCENDING;
            climb_timer = 0.0f;
        }
        sprite->setPosition(position);
        return;
    }
    
    if (state == PlayerState::DESCENDING) 
    {
        climb_timer += dt;
        float progress = std::min(1.0f, climb_timer / climb_duration_down);
        int alpha = (int)(255 * progress);
        sprite->setColor(sf::Color(255, 255, 255, alpha));
        
        if (climb_timer >= climb_duration_down) 
        {
            state = PlayerState::NORMAL;
            climbing_target = nullptr;
            sprite->setColor(sf::Color(255, 255, 255, 255));
        }
        sprite->setPosition(position);
        return;
    }
    
    // ===== ESTADO NORMAL =====

    // Input primero (para saber si corre antes de calcular hambre)
    sf::Vector2f direction(0.0f, 0.0f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))    direction.y -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))  direction.y += 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  direction.x -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) direction.x += 1.0f;


    bool is_running = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift);
    // No puedes correr con hambre baja
    if (stats.hunger < config::NO_RUN_HUNGER_THRESHOLD) is_running = false;

    float len = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    bool is_moving = (len > 0.0f);

    // Hambre baja (más rápido si corre)
    float hunger_decay = hunger_decay_per_second * hunger_mult;
    if (is_running && is_moving) hunger_decay *= config::RUN_HUNGER_MULT;
    stats.hunger = std::max(0.0f, stats.hunger - hunger_decay * dt);

    if (stats.hunger <= 0.0f) 
    {
        stats.health = std::max(0.0f, stats.health - 1.0f * dt);
    }

    // Hambre baja → cordura baja gradualmente (escala con dificultad)
    if (stats.hunger < config::LOW_HUNGER_THRESHOLD) 
    {
        stats.sanity = std::max(0.0f, stats.sanity - config::LOW_HUNGER_SANITY_DECAY * sanity_mult * dt);
    }

    // Regeneración de vida si hambre >= 90%
    if (stats.hunger >= config::HEALTH_REGEN_HUNGER_MIN && stats.health < stats.max_health) 
    {
        stats.health = std::min(stats.max_health, stats.health + config::HEALTH_REGEN_RATE * dt);
        // Mientras regenera, el hambre baja más rápido
        stats.hunger = std::max(0.0f, stats.hunger - (config::HEALTH_REGEN_HUNGER_MULT - 1.0f) * dt);
    }

    // Cordura máxima = % de vida actual
    if (stats.max_health > 0.0f) 
    {
        float health_pct = stats.health / stats.max_health;
        float max_sanity = stats.max_sanity * health_pct;
        if (stats.sanity > max_sanity) stats.sanity = max_sanity;
    }

    if (input_blocked) 
    {
        set_animation("idle");
        update_animation(dt);
        sprite->setPosition(position);
        return;
    }
    
    if (is_moving) 
    {
        direction.x /= len;
        direction.y /= len;
        last_move_direction = direction;
        
        if (is_running) 
        {
            set_animation("run");
        } 
        else 
        {
            set_animation("walk");
        }
    } 
    else 
    {
        set_animation("idle");
    }
    
    update_animation(dt);
    
    // Movimiento con velocidad multiplicada si corre
    float current_speed = speed;
    if (is_running && is_moving) current_speed *= config::PLAYER_RUN_MULTIPLIER;
    
    float nx = position.x + direction.x * current_speed * dt;
    if (is_valid_position(nx, position.y, map, tile_size, props, creatures)) position.x = nx;
    
    float ny = position.y + direction.y * current_speed * dt;
    if (is_valid_position(position.x, ny, map, tile_size, props, creatures)) position.y = ny;

    // can_walk
    int tx = static_cast<int>(position.x / tile_size + map.width / 2.0f);
    int ty = static_cast<int>(position.y / tile_size + map.height / 2.0f);
    if (tx >= 0 && tx < map.width && ty >= 0 && ty < map.height) 
    {
        can_walk = (map.at(tx, ty) > 0.35f);
    } 
    else 
    {
        can_walk = false;
    }
    
    sprite->setPosition(position);
}

bool player::try_climb(Prop* tree) 
{
    if (state != PlayerState::NORMAL) return false;
    if (!tree) return false;
    
    bool is_tree = (tree->type == PropType::TREE || tree->type == PropType::MANGO_TREE || tree->type == PropType::LIANA_TREE);
                                  
    if (!is_tree) return false;
    if (tree->state == PropState::GONE) return false;
    
    if (tree->state == PropState::AVAILABLE) 
    {
        const auto& cfg = get_prop_config(tree->type);
        ItemType item = prop_type_to_item(tree->type);
        if (inventory.free_space_for(item, cfg.harvest_amount) < cfg.harvest_amount) 
            return false;
    }
    
    climbing_target = tree;
    state = PlayerState::CLIMBING;
    climb_timer = 0.0f;
    set_animation("idle");  // Animación de reposo durante escalada
    return true;
}

bool player::eat_first_food() 
{
    const auto& slots = inventory.get_slots();
    for (int i = 0; i < slots.size(); ++i) 
    {
        if (slots[i].is_empty()) continue;
        const auto& def = get_item_def(slots[i].type);
        if (!def.is_edible()) continue;
        
        inventory.remove_item(slots[i].type, 1);
        add_hunger(def.hunger_restore);
        add_sanity(def.sanity_restore);
        return true;
    }
    return false;
}

void player::respawn(sf::Vector2f pos, float stat_pct) 
{
    position = pos;
    stats.health = stats.max_health * stat_pct;
    stats.hunger = stats.max_hunger * stat_pct;
    stats.sanity = stats.max_sanity * stat_pct;
    inventory.clear();
    state = PlayerState::NORMAL;
    climbing_target = nullptr;
    harvest_target = nullptr;
    harvest_timer = 0.0f;
    harvest_duration = 0.0f;
    attack_cooldown = 0.0f;
    attack_anim_timer = 0.0f;
    set_animation("idle");
    if (sprite) 
    {
        sprite->setColor(sf::Color::White);
        sprite->setPosition(position);
    }
}

bool player::try_harvest(Prop* prop, float duration) 
{
    if (state != PlayerState::NORMAL) return false;
    if (!prop) return false;
    if (prop->state == PropState::GONE) return false;
    
    // Verificar que cabe en el inventario ANTES de empezar la animación.
    // Si no cabe, no tiene sentido hacer al jugador esperar 2 segundos para nada.
    const auto& cfg = get_prop_config(prop->type);
    ItemType item = prop_type_to_item(prop->type);
    int amount = cfg.harvest_amount;
    if (prop->type != PropType::DREAM_FLOWER) 
    {
        amount += get_character_def(character).harvest_bonus;
    }
    if (inventory.free_space_for(item, amount) < amount) return false;
    
    // Todo listo: iniciar animación
    harvest_target = prop;
    harvest_timer = 0.0f;
    harvest_duration = duration;
    state = PlayerState::HARVESTING;
    set_animation("idle");
    return true;
}
void player::set_stats(float health, float hunger, float sanity) 
{
    stats.health = std::max(0.0f, std::min(stats.max_health, health));
    stats.hunger = std::max(0.0f, std::min(stats.max_hunger, hunger));
    stats.sanity = std::max(0.0f, std::min(stats.max_sanity, sanity));
}

void player::set_position(sf::Vector2f new_pos) 
{
    position = new_pos;
    sprite->setPosition(position);
}

void player::draw(sf::RenderWindow& window) 
{
    window.draw(*sprite);
}

UniqueAbility player::get_unique_ability() const 
{
    return get_character_def(character).ability;
}