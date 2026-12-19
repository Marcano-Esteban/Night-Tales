#pragma once
#include <SFML/Graphics.hpp>
#include <array.hpp>
#include <random>
#include "config.hpp"
#include "height_map.hpp"
#include "prop.hpp"

class player;

enum class CreatureType { 
    SQUIRREL = 0, 
    BIRD = 1, 
    SHADOW = 2, 
    BOSS_1 = 3, 
    BOSS_2 = 4, 
    BOSS_3 = 5, 
    IGUANA = 6 
};
enum class CreatureState { IDLE, WANDER, FLEE, CHASE, ATTACK, TACKLE_PREP, TACKLE_JUMP, DEAD };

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
    bool is_boss() const {  return type == CreatureType::BOSS_1 || type == CreatureType::BOSS_2 || type == CreatureType::BOSS_3; }
    int get_boss_variant() const;   // 1, 2, 3, o 0 si no es boss
    float get_melee_damage() const;
    float get_tackle_damage() const;
    bool is_hostile() const;
 
    float get_radius() const;
    float get_speed() const;
    float get_max_hp() const;
    const char* get_name() const;

    float get_chase_radius() const;
    float get_attack_radius() const;
    float get_attack_cooldown() const;

    // Boss (v1.3.0)
    float tackle_cooldown = 0.0f;          // cooldown del tackle
    float tackle_timer = 0.0f;             // timer del estado actual (prep o jump)
    sf::Vector2f tackle_target = {0.0f, 0.0f};  // posición target del salto
    bool tackle_hit = false;               // ya golpeó en este salto
    bool boss_aggro_enabled = true;        // false si la cerradura está cerrada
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
    void respawn_for_time(bool is_night, unsigned int island_seed, const height_map& map, float tile_size, bool is_central, sf::Vector2f player_pos);
    void update(float dt, float playtime, player& player_ref, const height_map& map, float tile_size, bool is_night, const Designar::DynArray<Prop>& props);
       
    void draw(sf::RenderWindow& window, float playtime);
    void draw_one(sf::RenderWindow& window, const Creature& c);
    
    Designar::DynArray<Creature>& get_all() { return creatures; }
    const Designar::DynArray<Creature>& get_all() const { return creatures; }
    
    Creature* find_attackable(sf::Vector2f player_pos, float player_radius);
    bool damage_creature(Creature* c, float damage);
    void spawn_boss(CreatureType type, sf::Vector2f pos); 
    
    int count_alive() const;
};