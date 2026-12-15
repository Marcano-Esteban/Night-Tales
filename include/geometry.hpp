#pragma once
#include <SFML/System/Vector2.hpp>
#include <array.hpp>

namespace geom 
{

// Umbral de igualdad para comparaciones con float
constexpr float EPSILON = 1e-4f;

// Distancia mínima del punto p al segmento a→b
float point_to_segment_distance(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b);

// ¿Se cruzan los segmentos a1→a2 y b1→b2?
// Incluye extremos como intersección (con tolerancia EPSILON).
bool segments_intersect(sf::Vector2f a1, sf::Vector2f a2, sf::Vector2f b1, sf::Vector2f b2);

// ========== Hex grid (Estrategia 4 del documento) ==========

// Genera 'n' celdas hexagonales en espiral desde el centro (0,0).
// Orden: primero el centro, luego anillo 1 (6 celdas), anillo 2 (12), ...
Designar::DynArray<sf::Vector2i> hex_spiral(int n);

// Convierte coordenada axial (q, r) a posición en píxeles (pointy-top).
sf::Vector2f hex_to_pixel(sf::Vector2i cell, float cell_size);

// Llena 'out' con las 6 celdas vecinas de 'cell' (en coords axiales).
void hex_neighbors(sf::Vector2i cell, sf::Vector2i out[6]);

} // namespace geom