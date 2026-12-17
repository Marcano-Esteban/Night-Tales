#pragma once
#include "island.hpp"
#include <array.hpp>
#include <random>

enum class LayoutStyle 
{
    PARENT_RADIAL,     // Alrededor del padre (con jitter)
    CENTER_RADIAL,     // Anillos concéntricos desde el centro
    RANDOM_SCATTER,     // Archipiélago aleatorio
    HEX_GRID 
};

enum class ConnectionStyle 
{
    TREE_ONLY,         // Solo padre-hijo
    TREE_SHORTCUTS,    // Árbol + atajos
    RINGS,             // Anillos + puentes
    PROXIMITY,         // Proximidad + BFS (archipiélago)
    REGILLA
};

class World {
private:
    Designar::DynArray<Island*> all_islands;
    Designar::DynArray<sf::Vector2i> hex_coords;
    Island* central;
    Island* current;
    int next_island_id;
    std::mt19937 rng;

    // === Generación de estructura (islas y jerarquía) ===
    void generate_tree_structure(Island* parent, int max_depth);

    // === Layouts (asignan posiciones) ===
    void layout_parent_radial();
    void layout_center_radial();      
    void layout_random_scatter();   

    // === Conexiones (rellenan vecinas) ===
    void connect_tree_only();
    void add_shortcuts(float max_distance, float probability);   
    void add_ring_connections(float probability);                
    void connect_proximity(float max_distance, float probability);

    void layout_hex_grid();
    void connect_hex_grid(float probability);


public:
    World();
    ~World();
    
    void create_world(unsigned int seed, LayoutStyle layout = LayoutStyle::CENTER_RADIAL, ConnectionStyle connection = ConnectionStyle::RINGS);
    void travel_to(Island* target_island);

    Island* create_island(IslandType tipo, int w, int h, unsigned int semilla);
    const Designar::DynArray<Island*>& get_all_islands() const;
    Island* get_current_island() { return current; } 
    int get_current_id() const { return current ? current->id : -1; }
    
    Island* get_central_island() { return central; }
    const Island* get_central_island() const { return central; }
    
    // Isla del templo (o nullptr si no existe)
    Island* get_temple_island();
    const Island* get_temple_island() const;
    Island* get_portal_island();             
    const Island* get_portal_island() const; 
    Designar::DynArray<Island*> get_temple_islands();      
    Designar::DynArray<const Island*> get_temple_islands() const;
};