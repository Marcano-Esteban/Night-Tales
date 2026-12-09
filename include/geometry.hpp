#pragma once
#include <SFML/System/Vector2.hpp>

namespace geom 
{

// Umbral de igualdad para comparaciones con float
constexpr float EPSILON = 1e-4f;

// Distancia mínima del punto p al segmento a→b
float point_to_segment_distance(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b);

// ¿Se cruzan los segmentos a1→a2 y b1→b2?
// Incluye extremos como intersección (con tolerancia EPSILON).
bool segments_intersect(sf::Vector2f a1, sf::Vector2f a2, sf::Vector2f b1, sf::Vector2f b2);

} // namespace geom