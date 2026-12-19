#pragma once

#include <SFML/Graphics.hpp>
#include "noise_generator.hpp"
#include "../include/height_map.hpp"
#include "../include/prop.hpp"
#include "../include/config.hpp"

class SpriteSheet;

// Estructura para agrupar todos los sheets de props
struct PropSheets 
{
    SpriteSheet* trees_normal = nullptr;
    SpriteSheet* trees_mango  = nullptr;
    SpriteSheet* trees_liana  = nullptr;  // futuro
    SpriteSheet* bushes       = nullptr;
    SpriteSheet* rocks        = nullptr;
    SpriteSheet* flowers      = nullptr;  // futuro
};

class terrain_generator 
{
private:
    noise_generator noise;
    height_map _height_map;
    unsigned int _seed;

    sf::VertexArray _vertices;
    sf::VertexArray _vertices_colored;
    bool _vertices_dirty;
    
    SpriteSheet* _grass_sheet = nullptr;
    PropSheets _prop_sheets;
    
    std::mt19937 rng;
    
    // Helpers internos (UNA sola declaración de cada uno)
    sf::Color get_random_flower_color();
    void draw_prop_fallback(sf::RenderWindow& window, const Prop& prop, float tile_size, unsigned char alpha = 255, bool altar_active = false);
                        

public:
    terrain_generator(int width, int height, unsigned int seed = 42);

    void clear();
    void generate(float frequency = 0.05f, float seaLevel = 0.04f);
    void rebuild_vertices(float tile_size);
    void draw(sf::RenderWindow& window, float tileSize);

    void generate_props(float tile_size, Designar::DynArray<Prop>& out);
    void draw_props(sf::RenderWindow& window, const Designar::DynArray<Prop>& props, float tile_size, bool altar_active, bool is_night);
    // Dibuja una sola prop (con culling y skip integrados).
    // alpha < 255 aplica transparencia al sprite (fade del Y-sort).
    void draw_prop(sf::RenderWindow& window, const Prop& prop, float tile_size, bool altar_active, bool is_night, unsigned char alpha = 255);
                

    // Setters de sheets
    void set_grass_sheet(SpriteSheet* sheet);
    void set_prop_sheets(const PropSheets& sheets) { _prop_sheets = sheets; }

    sf::Color get_color(float height);
    const height_map& get_height_map() const;

    sf::Vector2f find_spawn_point(float tile_size) const;
    sf::Vector2f find_edge(float dir_x, float dir_y, float tile_size) const;
};