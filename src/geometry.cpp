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

// ========== Hex grid ==========

// Direcciones axiales estándar (redblobgames), empezando por E y en sentido horario:
// 0:E(+1,0) 1:SE(0,+1) 2:SW(-1,+1) 3:W(-1,0) 4:NW(0,-1) 5:NE(+1,-1)
static const int HEX_DQ[6] = {+1,  0, -1, -1,  0, +1};
static const int HEX_DR[6] = { 0, +1, +1,  0, -1, -1};

Designar::DynArray<sf::Vector2i> hex_spiral(int n) 
{
    Designar::DynArray<sf::Vector2i> result;
    if (n <= 0) return result;
    
    result.append(sf::Vector2i(0, 0));
    if (n == 1) return result;
    
    // Anillo k: empezar en (0,0) + k pasos en dirección NW (4),
    // luego recorrer el anillo con k pasos en cada una de las 6 direcciones.
    for (int k = 1; (int)result.size() < n; ++k) 
    {
        int q = 0, r = 0;
        for (int s = 0; s < k; ++s) 
        { 
            q += HEX_DQ[4]; 
            r += HEX_DR[4]; 
        }
        
        for (int side = 0; side < 6; ++side) 
        {
            for (int step = 0; step < k; ++step) 
            {
                if ((int)result.size() >= n) return result;
                result.append(sf::Vector2i(q, r));
                q += HEX_DQ[side];
                r += HEX_DR[side];
            }
        }
    }
    return result;
}

sf::Vector2f hex_to_pixel(sf::Vector2i cell, float cell_size) 
{
    const float sqrt3 = 1.7320508f;
    float x = cell_size * sqrt3 * (cell.x + cell.y * 0.5f);
    float y = cell_size * 1.5f * cell.y;
    return sf::Vector2f(x, y);
}

void hex_neighbors(sf::Vector2i cell, sf::Vector2i out[6]) 
{
    for (int i = 0; i < 6; ++i) 
    {
        out[i] = sf::Vector2i(cell.x + HEX_DQ[i], cell.y + HEX_DR[i]);
    }
}

} // namespace geom