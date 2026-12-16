#pragma once
#include <SFML/Graphics.hpp>
#include <array.hpp>
#include <random>
#include "config.hpp"
#include "height_map.hpp"

class player;

enum class CreatureType { SQUIRREL = 0, BIRD = 1, SHADOW = 2 };
enum class CreatureState { IDLE, WANDER, FLEE, CHASE, ATTACK, DEAD };

struct Creature 
{
    int id = 0;
    CreatureType type = CreatureType::SQUIRREL;
    sf::Vector2f position = {0.0f, 0.0f};
    sf::Vector2f velocity = {0.0f, 0.0f};
    
    float hp = 10.0f;
    float max_hp = 10.0f;
    
    CreatureState state = CreatureState::IDLE;
    float state_timer = 0.0f;
    sf::Vector2f wander_target = {0.0f, 0.0f};
    
    bool damaged = false;
    bool dead = false;
    float respawn_at = 0.0f;
    
    float attack_cooldown = 0.0f;
    
    bool is_alive() const { return !dead; }
    bool is_hostile() const { return type == CreatureType::SHADOW; }
    float get_radius() const;
    float get_speed() const;
    float get_max_hp() const;
    const char* get_name() const;
};

class CreatureManager 
{
private:
    Designar::DynArray<Creature> creatures;
    int next_id = 0;
    std::mt19937 rng;
    
public:
    CreatureManager();
    
    void clear() { creatures.clear(); next_id = 0; }
    
    void generate_for_island(unsigned int island_seed, const height_map& map, float tile_size, bool is_central, bool is_temple);              
    void update(float dt, float playtime, player& player_ref, const height_map& map, float tile_size, bool is_night);          
    void draw(sf::RenderWindow& window, float playtime);
    
    Designar::DynArray<Creature>& get_all() { return creatures; }
    const Designar::DynArray<Creature>& get_all() const { return creatures; }
    
    Creature* find_attackable(sf::Vector2f player_pos, float player_radius);
    bool damage_creature(Creature* c, float damage);
    
    int count_alive() const;
};