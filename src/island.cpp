#include "../include/island.hpp"
#include "../include/config.hpp"
#include <iostream>

Island::Island(int id, IslandType tipo, int width, int height, unsigned int semilla, sf::Vector2f pos)
    : id(id), tipo(tipo), semilla(semilla), profundidad(0), posicion(pos), radio(config::ISLAND_BASE_RADIUS),
      padre(nullptr), terrain(width, height, semilla), generated(false), is_loaded(false),
      explorada(false), modificada(false) 
{
    // EMPTY
}

void Island::load() 
{
    if (is_loaded) return;
    if (!generated) 
    {
        terrain.generate();
        generated = true;
    }

    terrain.generate_props(config::TILE_SIZE, this->props);
    generate_village_structures();
    generate_temple_structures();
    creature_manager.clear();
    creature_manager.generate_for_island(semilla, terrain.get_height_map(), config::TILE_SIZE, tipo == IslandType::CENTRAL, tipo == IslandType::TEMPLE);                            

    for (const auto& delta : prop_deltas) 
    {
        if (delta.prop_index < props.size()) 
        {
            props[delta.prop_index].state = delta.state;
            props[delta.prop_index].respawn_at_playtime = delta.respawn_at_playtime;
        }
    }
    terrain.rebuild_vertices(config::TILE_SIZE);
    is_loaded = true;
}

void Island::unload() 
{
    if (!is_loaded) return;
    prop_deltas.clear();
    
    for (int i = 0; i < props.size(); ++i) 
    {
        if (props[i].type == PropType::DREAM_FLOWER) continue;
        if (props[i].state != PropState::AVAILABLE) 
        {
            prop_deltas.append({i, props[i].state, props[i].respawn_at_playtime});
        }
    }
    props.clear();
    creature_manager.clear();
    terrain.clear();
    is_loaded = false;
}

void Island::update_props(float playtime, float day_duration)
{
    if (!is_loaded) return;   // Solo actualiza la isla activa
    for (auto& prop : props) 
    {
        if (prop.state != PropState::DEPLETED) continue;
        if (playtime >= prop.respawn_at_playtime) 
        {
            prop.state = PropState::AVAILABLE;
            prop.respawn_at_playtime = 0.0f;
        }
    }
}

void Island::generate_village_structures() 
{
    if (tipo != IslandType::CENTRAL) return;
    
    // Plaza: el punto más alto cerca del centro (donde también spawnea el jugador)
    sf::Vector2f plaza = terrain.find_spawn_point(config::TILE_SIZE);
    
    // RNG determinista por isla
    std::mt19937 local_rng(semilla + 12345u);
    
    std::uniform_int_distribution<int> count_dist( config::VILLAGE_HOUSE_COUNT_MIN, config::VILLAGE_HOUSE_COUNT_MAX);
    int num_houses = count_dist(local_rng);
    
    std::uniform_real_distribution<float> angle_jitter(-0.15f, 0.15f);
    std::uniform_real_distribution<float> dist_var(0.85f, 1.15f);
    
    const auto& hmap = terrain.get_height_map();
    const int MAX_ATTEMPTS_PER_HOUSE = 12;
    
    int placed_count = 0;
    
    for (int i = 0; i < num_houses; ++i) 
    {
        bool placed = false;
        
        for (int attempt = 0; attempt < MAX_ATTEMPTS_PER_HOUSE && !placed; ++attempt) 
        {
            float base_angle = (2.0f * 3.14159265f * i) / num_houses;
            float angle = base_angle + angle_jitter(local_rng) + (attempt * 2.0f * 3.14159265f / MAX_ATTEMPTS_PER_HOUSE);
            float base_dist = (config::VILLAGE_HOUSE_MIN_DIST_FROM_PLAZA + config::VILLAGE_HOUSE_MAX_DIST_FROM_PLAZA) * 0.5f;              
            float dist = base_dist * dist_var(local_rng);
            
            float px = plaza.x + std::cos(angle) * dist;
            float py = plaza.y + std::sin(angle) * dist;
            
            // Solo rechazar agua/cielo (no arena)
            int tx = (int)(px / config::TILE_SIZE + hmap.width / 2.0f);
            int ty = (int)(py / config::TILE_SIZE + hmap.height / 2.0f);
            if (tx < 0 || tx >= hmap.width || ty < 0 || ty >= hmap.height) continue;
            if (hmap.at(tx, ty) <= 0.35f) continue;
            
            // Overlap SOLO contra otras casas (no contra árboles)
            bool overlaps = false;
            for (const auto& existing : props) 
            {
                if (existing.type != PropType::HOUSE) continue;
                float dx = px - existing.position.x;
                float dy = py - existing.position.y;
                if (std::sqrt(dx*dx + dy*dy) < config::TILE_SIZE * 2.5f) 
                {
                    overlaps = true;
                    break;
                }
            }
            if (overlaps) continue;
            
            Prop casa;
            casa.position = sf::Vector2f(px, py);
            casa.type = PropType::HOUSE;
            casa.collision_radius = config::TILE_SIZE * config::PROP_HOUSE_COLLISION_TILES;
            casa.color = sf::Color(139, 90, 43);
            casa.state = PropState::AVAILABLE;
            props.append(casa);
            placed = true;
            placed_count++;
        }
    }

    // Anciano (solo si la historia está activa)
    if (bool story_enabled = true) 
    {
        sf::Vector2f elder_pos = plaza + sf::Vector2f(config::VILLAGE_ELDER_OFFSET_EAST, 0.0f);
        
        int etx = (int)(elder_pos.x / config::TILE_SIZE + hmap.width / 2.0f);
        int ety = (int)(elder_pos.y / config::TILE_SIZE + hmap.height / 2.0f);
        
        if (etx >= 0 && etx < hmap.width && ety >= 0 && ety < hmap.height && 
            hmap.at(etx, ety) > 0.35f) 
        {
            Prop elder;
            elder.position = elder_pos;
            elder.type = PropType::ELDER;
            elder.collision_radius = config::TILE_SIZE * config::PROP_ELDER_COLLISION_TILES;
            elder.color = sf::Color(180, 160, 130);
            elder.state = PropState::AVAILABLE;
            props.append(elder);
        }
    }
}

void Island::generate_temple_structures() 
{
    if (tipo != IslandType::TEMPLE) return;
    
    // Referencia: punto de spawn (donde el jugador aparecería por primera vez)
    sf::Vector2f ref = terrain.find_spawn_point(config::TILE_SIZE);
    const auto& hmap = terrain.get_height_map();
    
    auto is_valid_land = [&](sf::Vector2f pos) -> bool {
        int tx = (int)(pos.x / config::TILE_SIZE + hmap.width / 2.0f);
        int ty = (int)(pos.y / config::TILE_SIZE + hmap.height / 2.0f);
        if (tx < 0 || tx >= hmap.width || ty < 0 || ty >= hmap.height) return false;
        if (hmap.at(tx, ty) <= 0.35f) return false;
        return true;
    };
    
    // Altar: 100 unidades al norte del spawn
    sf::Vector2f altar_pos = ref + sf::Vector2f(0, -config::TEMPLE_ALTAR_OFFSET_NORTH);
    if (is_valid_land(altar_pos)) 
    {
        Prop altar;
        altar.position = altar_pos;
        altar.type = PropType::ALTAR;
        altar.collision_radius = config::TILE_SIZE * config::PROP_ALTAR_COLLISION_TILES;
        altar.color = sf::Color(140, 140, 160);
        altar.state = PropState::AVAILABLE;
        props.append(altar);
    }
    
    // Portal: 240 unidades al norte (más allá del altar)
    sf::Vector2f portal_pos = ref + sf::Vector2f(0, -config::TEMPLE_PORTAL_OFFSET_NORTH);
    if (is_valid_land(portal_pos)) 
    {
        Prop portal;
        portal.position = portal_pos;
        portal.type = PropType::DREAM_PORTAL;
        portal.collision_radius = 0.0f;   // sin colisión: se puede atravesar
        portal.color = sf::Color(80, 40, 120);
        portal.state = PropState::AVAILABLE;
        props.append(portal);
    }
}

void Island::draw_props(sf::RenderWindow& window, float tile_size, bool is_night) 
{
    bool altar_active = false;
    for (const auto& p : props) 
    {
        if (p.type == PropType::ALTAR && p.state == PropState::GONE) 
        {
            altar_active = true;
            break;
        }
    }
    terrain.draw_props(window, props, tile_size, altar_active, is_night);
}

void Island::add_child(Island* child) 
{
    hijas.append(child);
    child->padre = this;
    child->profundidad = profundidad + 1;
}

void Island::add_neighbor(Island* neighbor, const Conexion& conexion) 
{
    vecinas.append(conexion);
}

void Island::update_creatures(float dt, float playtime, player& player_ref, bool is_night) 
{
    creature_manager.update(dt, playtime, player_ref, terrain.get_height_map(), config::TILE_SIZE, is_night);
                             
}

void Island::draw_creatures(sf::RenderWindow& window, float playtime) 
{
    creature_manager.draw(window, playtime);
}