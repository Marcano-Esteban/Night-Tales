#include "../include/geometry.hpp"
#include <cmath>
#include <algorithm>

namespace geom {

float point_to_segment_distance(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b) 
{
    sf::Vector2f ab = b - a;
    sf::Vector2f ap = p - a;
    
    float len_sq = ab.x * ab.x + ab.y * ab.y;
    if (len_sq < EPSILON * EPSILON) 
    {
        // a == b (segmento degenerado), distancia al punto
        return std::sqrt(ap.x * ap.x + ap.y * ap.y);
    }
    
    // Proyección de p sobre la recta a→b
    float t = (ap.x * ab.x + ap.y * ab.y) / len_sq;
    t = std::max(0.0f, std::min(1.0f, t));  // clamp al segmento
    
    sf::Vector2f closest = a + t * ab;
    float dx = p.x - closest.x;
    float dy = p.y - closest.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Producto cruz 2D (componente z): útil para el test de intersección
static float cross2d(sf::Vector2f a, sf::Vector2f b) 
{
    return a.x * b.y - a.y * b.x;
}

bool segments_intersect(sf::Vector2f a1, sf::Vector2f a2, 
                        sf::Vector2f b1, sf::Vector2f b2) 
{
    sf::Vector2f d1 = a2 - a1;   // dirección del segmento 1
    sf::Vector2f d2 = b2 - b1;   // dirección del segmento 2
    sf::Vector2f r  = b1 - a1;   // vector entre puntos de inicio
    
    float denom = cross2d(d1, d2);
    
    // Caso 1: segmentos paralelos o colineales
    if (std::abs(denom) < EPSILON) 
    {
        // Si no son colineales, no se cruzan
        if (std::abs(cross2d(r, d1)) > EPSILON) 
        {
            return false;
        }
        // Colineales: comprobar si se superponen
        float t0 = (r.x * d1.x + r.y * d1.y);
        float t1 = t0 + (d2.x * d1.x + d2.y * d1.y);
        if (t0 > t1) std::swap(t0, t1);
        float len_sq = d1.x * d1.x + d1.y * d1.y;
        return t1 >= 0.0f && t0 <= len_sq;
    }
    
    // Caso 2: no paralelos — calcular parámetros de intersección
    float t = cross2d(r, d2) / denom;
    float u = cross2d(r, d1) / denom;
    
    // Con tolerancia EPSILON para incluir extremos
    return (t >= -EPSILON && t <= 1.0f + EPSILON && 
            u >= -EPSILON && u <= 1.0f + EPSILON);
}

} // namespace geom