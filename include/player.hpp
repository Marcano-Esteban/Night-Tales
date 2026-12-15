#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include "height_map.hpp"
#include "terrain_generator.hpp"
#include "inventory.hpp"
#include "character.hpp"
#include "sprite_sheet.hpp"
#include "config.hpp"  

enum class PlayerState { NORMAL, CLIMBING, AT_TOP, DESCENDING };

struct PlayerStats 
{
    float health = 100.0f;
    float hunger = 100.0f;
    float sanity = 100.0f;
    float max_health = 100.0f;
    float max_hunger = 100.0f;
    float max_sanity = 100.0f;
};
 
class player 
{
private:
    sf::Vector2f position;
    
    std::optional<sf::Sprite> sprite;  
    SpriteSheet* sprite_sheet = nullptr;
    float sprite_scale = config::PLAYER_SPRITE_SCALE;
    float foot_offset  = config::PLAYER_FOOT_OFFSET;
    
    // Animación
    std::string current_animation = "idle";
    int current_frame = 0;
    float animation_timer = 0.0f;
    
    float speed;
    float radius;
    bool can_walk;

    PlayerStats stats;
    float hunger_decay_per_second = 0.3f;
    float hunger_mult = 1.0f;    //  multiplicador de dificultad
    float sanity_mult = 1.0f;    // multiplicador de dificultad (reservado)

    Inventory inventory;
    PlayerState state = PlayerState::NORMAL;

    float climb_timer = 0.0f;
    Prop* climbing_target = nullptr;
    float climb_duration_up;
    float climb_duration_down;
    
    CharacterType character;
    bool input_blocked = false;
    
    bool is_valid_position(float x, float y, const height_map& map, float tile_size, const Designar::DynArray<Prop>& props);                      
    void set_animation(const std::string& anim);
    void update_animation(float dt);
    void apply_frame();

public:
    player(float x, float y, CharacterType type, SpriteSheet* sheet = nullptr);
    void update(float dt, float playtime, const height_map& map, float tile_size, Designar::DynArray<Prop>& props);

    void set_position(sf::Vector2f new_pos);
    void draw(sf::RenderWindow& window);
    
    sf::Vector2f get_position() const { return position; }
    float get_radius() const { return radius; }
    bool can_walk_here() const { return can_walk; }
    const PlayerStats& get_stats() const { return stats; }
    Inventory& get_inventory() { return inventory; }
    const Inventory& get_inventory() const { return inventory; }
    bool is_busy() const { return state != PlayerState::NORMAL; }
    
    bool try_climb(Prop* tree);
    bool eat_first_food();
    void add_hunger(float amount) { stats.hunger = std::min(stats.max_hunger, stats.hunger + amount); }
    void reduce_hunger(float amount) { stats.hunger = std::max(0.0f, stats.hunger - amount); }
    void add_sanity(float amount) { stats.sanity = std::min(stats.max_sanity, stats.sanity + amount); }

    void damage(float amount) 
    {
        stats.health = std::max(0.0f, stats.health - amount);
        stats.sanity = std::max(0.0f, stats.sanity - config::DAMAGE_SANITY_COST);
    }

    void reduce_sanity(float amount) { stats.sanity = std::max(0.0f, stats.sanity - amount); }

    void set_input_blocked(bool blocked) { input_blocked = blocked; }
    bool is_input_blocked() const { return input_blocked; }
    UniqueAbility get_unique_ability() const;

    void set_stat_multipliers(float hunger, float sanity) 
    {
        hunger_mult = hunger;
        sanity_mult = sanity;
    }

    bool is_dead() const { return stats.health <= 0.0f || stats.sanity <= 0.0f; }
    void respawn(sf::Vector2f pos, float stat_pct);
    void set_stats(float health, float hunger, float sanity); 
};