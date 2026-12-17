#include <cmath>
#include <functional>
#include <iostream>
#include <algorithm> 
#include "../include/world.hpp"
#include "../include/config.hpp"
#include "../include/geometry.hpp"  

// ¿Está la isla en el arreglo?
static bool contains(Designar::DynArray<Island*>& arr, Island* isla) 
{
    for (auto* x : arr) if (x == isla) return true;
    return false;
}

// Distancia entre dos islas
static float distance_between(Island* a, Island* b) 
{
    float dx = b->posicion.x - a->posicion.x;
    float dy = b->posicion.y - a->posicion.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Devuelve true si el segmento a→b está bloqueado por otra cadena o isla.
// Se excluyen las islas 'skip_a' y 'skip_b' (las del atajo en evaluación).
static bool segment_is_blocked(sf::Vector2f a, sf::Vector2f b,Island* skip_a, Island* skip_b,                               
                                Designar::DynArray<Island*>& all_islands, float island_margin)                              
{
    // 1. ¿Cruza alguna cadena existente?
    for (auto* isla : all_islands) 
    {
        for (const auto& con : isla->vecinas) 
        {
            // Ignorar cadenas que involucren a las islas del atajo
            if (isla == skip_a || isla == skip_b) continue;
            if (con.destino == skip_a || con.destino == skip_b) continue;
            
            // Solo cadenas físicas (no portales)
            if (con.tipo != ConnectionType::CHAIN) continue;
            
            if (geom::segments_intersect(a, b, isla->posicion, con.destino->posicion)) 
            {
                return true;
            }
        }
    }
    
    // 2. ¿Atraviesa una isla intermedia?
    for (auto* isla : all_islands) 
    {
        if (isla == skip_a || isla == skip_b) continue;
        float d = geom::point_to_segment_distance(isla->posicion, a, b);
        if (d < isla->radio + island_margin) 
        {
            return true;
        }
    }
    
    return false;
}

World::World() : central(nullptr), current(nullptr), next_island_id(0) {}

World::~World() 
{
    for (auto* isla : all_islands) delete isla;
}

Island* World::create_island(IslandType tipo, int w, int h, unsigned int semilla) 
{
    Island* isla = new Island(next_island_id++, tipo, w, h, semilla, sf::Vector2f(0, 0));
    all_islands.append(isla);
    return isla;
}

// Genera SOLO la estructura (islas y jerarquía), sin aristas
void World::generate_tree_structure(Island* parent, int max_depth) 
{
    if (parent->profundidad >= max_depth) return;

    int min_h = 0, max_h = 0;
    if (parent->profundidad == 0)      
    { 
        min_h = 3; max_h = 5; 
    }
    else if (parent->profundidad == 1) 
    { 
        min_h = 1; max_h = 3; 
    }
    else if (parent->profundidad == 2) 
    { 
        min_h = 0; max_h = 2; 
    }
    else return;

    int n = min_h + (rng() % (max_h - min_h + 1));

    for (int i = 0; i < n; ++i) 
    {
        Island* hija = create_island(IslandType::RANDOM, 150, 150, rng());
        parent->add_child(hija);
        generate_tree_structure(hija, max_depth);
    }
}

void World::layout_parent_radial() // Layout alrededor del padre con jitter
{
    central->posicion = sf::Vector2f(0, 0);
    central->radio = config::ISLAND_BASE_RADIUS;

    std::uniform_real_distribution<float> jitter_angle(-config::RADIAL_JITTER_ANGLE, config::RADIAL_JITTER_ANGLE); 
    std::uniform_real_distribution<float> jitter_dist(config::RADIAL_JITTER_DIST_MIN, config::RADIAL_JITTER_DIST_MAX);

        
    std::function<void(Island*)> posicionar = [&](Island* isla) {
        int n = isla->hijas.size();
        if (n == 0) return;

        float paso = 2.0f * 3.14159265f / n;
        for (int i = 0; i < n; ++i) 
        {
            float angulo = i * paso + jitter_angle(rng);
            float distancia = (config::RADIAL_BASE_DISTANCE + isla->profundidad * config::RADIAL_DEPTH_GROWTH) * jitter_dist(rng);

            Island* hija = isla->hijas[i];
            hija->posicion = isla->posicion + sf::Vector2f(
                std::cos(angulo) * distancia,
                std::sin(angulo) * distancia
            );
            hija->radio = config::ISLAND_BASE_RADIUS;
            posicionar(hija);
        }
    };
    posicionar(central);
}

void World::layout_center_radial() 
{
    central->posicion = sf::Vector2f(0, 0);
    central->radio =config::ISLAND_BASE_RADIUS;

    // Radios base por profundidad
    auto radio_de_profundidad = [&](int depth) {
        return config::RADIAL_CENTER_BASE_DISTANCE + depth * config::RADIAL_CENTER_DEPTH_GROWTH;
    };
        
    // Repartición recursiva del sector angular
    std::function<void(Island*, float, float)> posicionar = [&](Island* isla, float angulo_inicio, float angulo_fin) {
        int n = isla->hijas.size();
        if (n == 0) return;

        float ancho = (angulo_fin - angulo_inicio) / n;

        for (int i = 0; i < n; ++i) 
        {
            Island* hija = isla->hijas[i];
            float angulo_centro = angulo_inicio + ancho * (i + 0.5f);
            float radio = radio_de_profundidad(hija->profundidad);

            hija->posicion = sf::Vector2f(
                std::cos(angulo_centro) * radio,
                std::sin(angulo_centro) * radio
            );
            hija->radio = config::ISLAND_BASE_RADIUS;

            // Las hijas de esta hija heredan un sub-sector
            float margen = ancho * 0.4f;
            posicionar(hija, angulo_centro - margen, angulo_centro + margen);
        }
    };

    // La central reparte los 360° entre sus hijas
    posicionar(central, 0.0f, 2.0f * 3.14159265f);
}

void World::layout_random_scatter() 
{
    central->posicion = sf::Vector2f(0, 0);
    central->radio = config::ISLAND_BASE_RADIUS;

    std::uniform_real_distribution<float> ang_dist(0.0f, 2.0f * 3.14159265f);
    std::uniform_real_distribution<float> dist_dist( config::SCATTER_MIN_DISTANCE, config::SCATTER_MAX_DISTANCE);

    // Distancia mínima entre islas (para no solaparse)
    const float MIN_SEPARATION = config::SCATTER_MIN_SEPARATION;
    const int MAX_INTENTOS = 80;

    // Recorrer todas las islas del árbol y colocar cada una al azar
    for (auto* isla : all_islands) 
    {
        if (isla == central) continue;

        bool colocado = false;
        for (int intento = 0; intento < MAX_INTENTOS; ++intento) 
        {
            float ang = ang_dist(rng);
            float dist = dist_dist(rng);
            sf::Vector2f pos(std::cos(ang) * dist, std::sin(ang) * dist);

            // ¿Se solapa con otra isla?
            bool overlap = false;
            for (auto* otra : all_islands) 
            {
                if (otra == isla) continue;
                if (otra == central) continue; // La central ya está
                float dx = pos.x - otra->posicion.x;
                float dy = pos.y - otra->posicion.y;
                float d = std::sqrt(dx * dx + dy * dy);
                if (d < MIN_SEPARATION) { overlap = true; break; }
            }
            // También chequear contra la central
            float dxc = pos.x - central->posicion.x;
            float dyc = pos.y - central->posicion.y;
            if (std::sqrt(dxc*dxc + dyc*dyc) < MIN_SEPARATION) overlap = true;

            if (!overlap) 
            {
                isla->posicion = pos;
                isla->radio = config::ISLAND_BASE_RADIUS;
                colocado = true;
                break;
            }
        }

        // Si no encontró hueco tras 80 intentos, la coloca igual
        if (!colocado) 
        {
            float ang = ang_dist(rng);
            float dist = dist_dist(rng);
            isla->posicion = sf::Vector2f(std::cos(ang) * dist, std::sin(ang) * dist);
            isla->radio = config::ISLAND_BASE_RADIUS;
        }
    }
}

void World::connect_tree_only() 
{
    for (auto* isla : all_islands) 
    {
        for (auto* hija : isla->hijas) 
        {
            Conexion c1;
            c1.destino = hija;
            c1.tipo = ConnectionType::CHAIN;
            c1.longitud = 0.0f;
            c1.estado_intacta = true;
            isla->add_neighbor(hija, c1);

            Conexion c2;
            c2.destino = isla;
            c2.tipo = ConnectionType::CHAIN;
            c2.longitud = 0.0f;
            c2.estado_intacta = true;
            hija->add_neighbor(isla, c2);
        }
    }
}

void World::add_shortcuts(float max_distance, float probability) 
{
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    
    for (int i = 0; i < all_islands.size(); ++i) 
    {
        for (int j = i + 1; j < all_islands.size(); ++j) 
        {
            Island* a = all_islands[i];
            Island* b = all_islands[j];
            
            // ¿Ya están conectadas? (por árbol o por un atajo previo)
            bool already = false;
            for (const auto& con : a->vecinas) 
            {
                if (con.destino == b) { already = true; break; }
            }
            if (already) continue;
            
            // ¿Distancia aceptable?
            float d = distance_between(a, b);
            if (d > max_distance) continue;
            
            // ¿Probabilidad?
            if (dist01(rng) >= probability) continue;
            
            // ¿Validación geométrica?
            if (segment_is_blocked(a->posicion, b->posicion, a, b, all_islands, config::SHORTCUT_ISLAND_MARGIN))                       
            {
                continue;
            }
            
            // Añadir conexión bidireccional
            Conexion c1;
            c1.destino = b;
            c1.tipo = ConnectionType::CHAIN;
            c1.longitud = d;
            c1.estado_intacta = true;
            a->add_neighbor(b, c1);
            
            Conexion c2;
            c2.destino = a;
            c2.tipo = ConnectionType::CHAIN;
            c2.longitud = d;
            c2.estado_intacta = true;
            b->add_neighbor(a, c2);
        }
    }
}

void World::add_ring_connections(float probability) 
{
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

    // Recorrer cada profundidad
    for (int depth = 1; depth <= 3; ++depth) 
    {
        // 1. Recopilar islas de este anillo
        Designar::DynArray<Island*> group;
        for (auto* isla : all_islands) 
        {
            if (isla->profundidad == depth) group.append(isla);
        }
        if (group.size() < 2) continue;

        // 2. Ordenar por ángulo desde el centro
        std::sort(group.begin(), group.end(), [](Island* a, Island* b) {
            return std::atan2(a->posicion.y, a->posicion.x) <
                   std::atan2(b->posicion.y, b->posicion.x);
        });

        // 3. Conectar adyacentes (anillo cerrado)
        for (int i = 0; i < group.size(); ++i) 
        {
            Island* a = group[i];
            Island* b = group[(i + 1) % group.size()];
            if (a == b) continue;

            // ¿Probabilidad?
            if (dist01(rng) >= probability) continue;

            // ¿Ya están conectadas? (evitar duplicados del árbol)
            bool already = false;
            for (const auto& con : a->vecinas) 
            {
                if (con.destino == b) { already = true; break; }
            }
            if (already) continue;

            // Distancia entre ambas
            float dx = b->posicion.x - a->posicion.x;
            float dy = b->posicion.y - a->posicion.y;
            float distance = std::sqrt(dx * dx + dy * dy);

            // validación geométrica
            if (segment_is_blocked(a->posicion, b->posicion, a, b, all_islands, config::SHORTCUT_ISLAND_MARGIN)) continue;

            // Añadir conexión bidireccional
            Conexion c1;
            c1.destino = b;
            c1.tipo = ConnectionType::CHAIN;
            c1.longitud = distance;
            c1.estado_intacta = true;
            a->add_neighbor(b, c1);

            Conexion c2;
            c2.destino = a;
            c2.tipo = ConnectionType::CHAIN;
            c2.longitud = distance;
            c2.estado_intacta = true;
            b->add_neighbor(a, c2);
        }
    }
}

void World::connect_proximity(float max_distance, float probability) 
{
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

    // ============ 1. Conectar pares cercanos ============
    for (int i = 0; i < all_islands.size(); ++i) 
    {
        for (int j = i + 1; j < all_islands.size(); ++j) 
        {
            Island* a = all_islands[i];
            Island* b = all_islands[j];

            float d = distance_between(a, b);
            if (d > max_distance) continue;
            if (dist01(rng) >= probability) continue;
            if (segment_is_blocked(a->posicion, b->posicion, a, b, all_islands, config::SHORTCUT_ISLAND_MARGIN)) continue;               

            Conexion c1;
            c1.destino = b;
            c1.tipo = ConnectionType::CHAIN;
            c1.longitud = d;
            c1.estado_intacta = true;
            a->add_neighbor(b, c1);

            Conexion c2;
            c2.destino = a;
            c2.tipo = ConnectionType::CHAIN;
            c2.longitud = d;
            c2.estado_intacta = true;
            b->add_neighbor(a, c2);
        }
    }

    // ============ 2. BFS para saber qué islas son alcanzables ============
    Designar::DynArray<Island*> visitadas;
    Designar::DynArray<Island*> cola;
    cola.append(central);

    int head = 0;
    while (head < cola.size()) 
    {
        Island* actual = cola[head++];
        if (contains(visitadas, actual)) continue;
        visitadas.append(actual);

        for (const auto& con : actual->vecinas) 
        {
            if (!contains(visitadas, con.destino)) 
            {
                cola.append(con.destino);
            }
        }
    }

    // ============ 3. Reconectar islas huérfanas ============
    // Recorremos todas las islas. Si no están en visitadas, las conectamos
    // a la isla ya-alcanzable más cercana, y añadimos al BFS.
    for (auto* isla : all_islands) 
    {
        if (contains(visitadas, isla)) continue;

        Island* nearest = nullptr;
        float min_d = 1e9f;
        for (auto* v : visitadas) 
        {
            float d = distance_between(v, isla);
            if (d < min_d) { min_d = d; nearest = v; }
        }
        if (!nearest) continue;

        Conexion c1;
        c1.destino = nearest;
        c1.tipo = ConnectionType::CHAIN;
        c1.longitud = min_d;
        c1.estado_intacta = true;
        isla->add_neighbor(nearest, c1);

        Conexion c2;
        c2.destino = isla;
        c2.tipo = ConnectionType::CHAIN;
        c2.longitud = min_d;
        c2.estado_intacta = true;
        nearest->add_neighbor(isla, c2);

        visitadas.append(isla);
    }
}

void World::create_world(unsigned int seed, LayoutStyle layout, ConnectionStyle connection) 
{
    for (auto* isla : all_islands) delete isla;

    all_islands.clear();
    central = nullptr;
    current = nullptr;
    
    rng.seed(seed);
    next_island_id = 0;

    // 1. Crear isla central
    central = create_island(IslandType::CENTRAL, 200, 200, seed);
    central->explorada = true;

    // 2. Generar estructura (islas y jerarquía)
    generate_tree_structure(central, 3);

    // Asignar el templo a cualquier isla no-central (profundidad 1, 2 o 3)
    Designar::DynArray<Island*> temple_candidates;
    for (auto* isla : all_islands) 
    {
        if (isla != central) temple_candidates.append(isla);
    }

    // Asignar 4 islas especiales: 1 PORTAL + 3 TEMPLE (v1.3.0)
    Designar::DynArray<Island*> candidates;
    for (auto* isla : all_islands) 
    {
        if (isla != central) candidates.append(isla);
    }
    
    int need = 1 + config::TEMPLE_COUNT;  // 1 PORTAL + 3 TEMPLE = 4
    Designar::DynArray<Island*> picked;
    
    for (int i = 0; i < need && !candidates.is_empty(); ++i) 
    {
        std::uniform_int_distribution<int> pick_dist(0, (int)candidates.size() - 1);
        int idx = pick_dist(rng);
        picked.append(candidates[idx]);
        
        // Quitar picked de candidates
        Designar::DynArray<Island*> remaining;
        for (int j = 0; j < (int)candidates.size(); ++j) 
        {
            if (j != idx) remaining.append(candidates[j]);
        }
        candidates = remaining;
    }
    
    if (picked.size() >= 1) 
    {
        picked[0]->tipo = IslandType::PORTAL;
    }
    for (int i = 1; i < (int)picked.size(); ++i) 
    {
        picked[i]->tipo = IslandType::TEMPLE;
        picked[i]->boss_variant = i;  // 1, 2, 3
    }

    // Si el layout es HEX_GRID, forzar REGILLA (el hex grid sin conexiones hex no tiene sentido)
    if (layout == LayoutStyle::HEX_GRID) 
    {
        connection = ConnectionStyle::REGILLA;
    }
        
    hex_coords.clear(); // Limpiar hex_coords de mundos anteriores

    // 3. Aplicar layout
    switch (layout) 
    {
        case LayoutStyle::PARENT_RADIAL:  layout_parent_radial();  break;
        case LayoutStyle::CENTER_RADIAL:  layout_center_radial();  break;
        case LayoutStyle::RANDOM_SCATTER: layout_random_scatter(); break;
        case LayoutStyle::HEX_GRID:       layout_hex_grid();       break;
    }

    // 4. Aplicar conexiones
    switch (connection) 
    {
        case ConnectionStyle::TREE_ONLY:
            connect_tree_only();
            break;
        case ConnectionStyle::TREE_SHORTCUTS:
            connect_tree_only();
            add_shortcuts(config::SHORTCUT_MAX_DISTANCE, config::SHORTCUT_PROBABILITY); 
            break;
        case ConnectionStyle::RINGS:
            connect_tree_only();
            add_ring_connections(config::RING_CONNECTION_PROB); 
            break;
        case ConnectionStyle::PROXIMITY:
            connect_proximity(config::PROXIMITY_MAX_DISTANCE, config::PROXIMITY_PROBABILITY); 
            break;
        case ConnectionStyle::REGILLA:    
            connect_hex_grid(config::HEX_CONNECTION_PROB); 
            break;

    }

    // 5. Conectar portales físicos (bucle existente, sin cambios)
    const float TILE_SIZE = config::TILE_SIZE;
    for (auto* isla : all_islands) 
    {
        for (auto& conexion : isla->vecinas) 
        {
            isla->load();
            conexion.destino->load();

            sf::Vector2f dir = conexion.destino->posicion - isla->posicion;
            float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
            if (len > 0) 
            { 
                dir.x /= len; 
                dir.y /= len; 
            }

            sf::Vector2f borde = isla->terrain.find_edge(dir.x, dir.y, TILE_SIZE);
            conexion.position = borde;
            conexion.radius = config::PORTAL_RADIUS;

            sf::Vector2f borde_destino = conexion.destino->terrain.find_edge(-dir.x, -dir.y, TILE_SIZE);
            conexion.spawn_position = borde_destino + (dir * 100.0f);

            isla->unload();
            conexion.destino->unload();
        }
    }

    central->load();
    current = central;
}

void World::layout_hex_grid() 
{
    central->radio = config::ISLAND_BASE_RADIUS;
    
    int n = (int)all_islands.size();
    hex_coords = geom::hex_spiral(n);
    
    std::uniform_real_distribution<float> jitter_dist(
        -config::HEX_CELL_SIZE * config::HEX_JITTER,
        +config::HEX_CELL_SIZE * config::HEX_JITTER);
    
    for (int i = 0; i < n; ++i) 
    {
        sf::Vector2f base = geom::hex_to_pixel(hex_coords[i], config::HEX_CELL_SIZE);
        sf::Vector2f pos = base + sf::Vector2f(jitter_dist(rng), jitter_dist(rng));
        all_islands[i]->posicion = pos;
        all_islands[i]->radio = config::ISLAND_BASE_RADIUS;
    }
    
    // La central siempre en el origen exacto (hub)
    central->posicion = sf::Vector2f(0, 0);
}

void World::connect_hex_grid(float probability) 
{
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    
    // Para cada isla, mirar sus 6 vecinos hex
    for (int i = 0; i < (int)all_islands.size(); ++i) 
    {
        sf::Vector2i neighbors[6];
        geom::hex_neighbors(hex_coords[i], neighbors);
        
        for (int k = 0; k < 6; ++k) 
        {
            // Buscar si el vecino está ocupado
            for (int j = 0; j < (int)all_islands.size(); ++j) 
            {
                if (j == i) continue;
                if (hex_coords[j] != neighbors[k]) continue;
                
                Island* a = all_islands[i];
                Island* b = all_islands[j];
                
                // ¿Ya conectadas? (por el árbol o por otra dirección del bucle)
                bool already = false;
                for (const auto& con : a->vecinas) 
                {
                    if (con.destino == b) { already = true; break; }
                }
                if (already) break;
                
                // Probabilidad
                if (dist01(rng) >= probability) break;
                
                // Validación geométrica (por seguridad, aunque en hex rara vez bloquea)
                if (segment_is_blocked(a->posicion, b->posicion, a, b, all_islands, config::SHORTCUT_ISLAND_MARGIN))                     
                {
                    break;
                }
                
                float d = distance_between(a, b);
                
                Conexion c1;
                c1.destino = b;
                c1.tipo = ConnectionType::CHAIN;
                c1.longitud = d;
                c1.estado_intacta = true;
                a->add_neighbor(b, c1);
                
                Conexion c2;
                c2.destino = a;
                c2.tipo = ConnectionType::CHAIN;
                c2.longitud = d;
                c2.estado_intacta = true;
                b->add_neighbor(a, c2);
                
                break;  // vecino encontrado y procesado
            }
        }
    }
    
    // BFS de reconexión: si alguna isla quedó huérfana (jitter extremo + validación),
    // la conectamos a la más cercana ya alcanzable.
    Designar::DynArray<Island*> visitadas;
    Designar::DynArray<Island*> cola;
    cola.append(central);
    int head = 0;
    while (head < (int)cola.size()) 
    {
        Island* actual = cola[head++];
        if (contains(visitadas, actual)) continue;
        visitadas.append(actual);
        for (const auto& con : actual->vecinas) 
        {
            if (!contains(visitadas, con.destino)) cola.append(con.destino);
        }
    }
    
    for (auto* isla : all_islands) 
    {
        if (contains(visitadas, isla)) continue;
        
        Island* nearest = nullptr;
        float min_d = 1e9f;
        for (auto* v : visitadas) 
        {
            float d = distance_between(v, isla);
            if (d < min_d) { min_d = d; nearest = v; }
        }
        if (!nearest) continue;
        
        Conexion c1;
        c1.destino = nearest;
        c1.tipo = ConnectionType::CHAIN;
        c1.longitud = min_d;
        c1.estado_intacta = true;
        isla->add_neighbor(nearest, c1);
        
        Conexion c2;
        c2.destino = isla;
        c2.tipo = ConnectionType::CHAIN;
        c2.longitud = min_d;
        c2.estado_intacta = true;
        nearest->add_neighbor(isla, c2);
        
        visitadas.append(isla);
    }
}

Island* World::get_temple_island() 
{
    for (auto* isla : all_islands) 
    {
        if (isla->tipo == IslandType::TEMPLE) return isla;
    }
    return nullptr;
}

const Island* World::get_temple_island() const 
{
    for (auto* isla : all_islands) 
    {
        if (isla->tipo == IslandType::TEMPLE) return isla;
    }
    return nullptr;
}

Island* World::get_portal_island() 
{
    for (auto* isla : all_islands) 
    {
        if (isla->tipo == IslandType::PORTAL) return isla;
    }
    return nullptr;
}

const Island* World::get_portal_island() const 
{
    for (auto* isla : all_islands) 
    {
        if (isla->tipo == IslandType::PORTAL) return isla;
    }
    return nullptr;
}

Designar::DynArray<Island*> World::get_temple_islands() 
{
    Designar::DynArray<Island*> result;
    for (auto* isla : all_islands) 
    {
        if (isla->tipo == IslandType::TEMPLE) result.append(isla);
    }
    return result;
}

Designar::DynArray<const Island*> World::get_temple_islands() const 
{
    Designar::DynArray<const Island*> result;
    for (auto* isla : all_islands) 
    {
        if (isla->tipo == IslandType::TEMPLE) result.append(isla);
    }
    return result;
}

void World::travel_to(Island* target_island) 
{
    if (current) current->unload();
    target_island->load();
    current = target_island;
}

const Designar::DynArray<Island*>& World::get_all_islands() const 
{
    return all_islands;
}