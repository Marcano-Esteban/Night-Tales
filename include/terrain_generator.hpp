#pragma once

#include <SFML/Graphics.hpp>
#include "noise_generator.hpp"
#include "../include/height_map.hpp"
#include "../include/prop.hpp"


class SpriteSheet;  // Forward declaration

class terrain_generator 
{
private:
    noise_generator noise;
    height_map _height_map;

    // Dos VertexArrays: uno para césped (texturizado), otro para el resto (color)
    sf::VertexArray _vertices;          // Césped (con textura)
    sf::VertexArray _vertices_colored;  // Otros biomas (sin textura)
    bool _vertices_dirty;
    
    SpriteSheet* _grass_sheet = nullptr;  // Puntero al sheet del césped
    
    std::mt19937 rng;
    
public:
    terrain_generator(int width, int height, unsigned int seed = 42);

    void clear();
    void generate(float frequency = 0.05f, float seaLevel = 0.04f);
    void rebuild_vertices(float tile_size);
    void draw(sf::RenderWindow& window, float tileSize);

    void generate_props(float tile_size, Designar::DynArray<Prop>& out);
    void draw_props(sf::RenderWindow& window, const Designar::DynArray<Prop>& props, float tile_size);

    // asigna el sheet del césped
    void set_grass_sheet(SpriteSheet* sheet);

    sf::Color get_color(float height);
    const height_map& get_height_map() const;

    sf::Vector2f find_spawn_point(float tile_size) const;
    sf::Vector2f find_edge(float dir_x, float dir_y, float tile_size) const;
};