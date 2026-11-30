# include "../include/terrain_generator.hpp"
# include "../include/sprite_sheet.hpp"
terrain_generator::terrain_generator(int width, int height, unsigned int seed)
: noise(seed), _height_map(width, height), _vertices_dirty(true), rng(seed) {}

void terrain_generator::set_grass_sheet(SpriteSheet* sheet) 
{
    _grass_sheet = sheet;
    _vertices_dirty = true;  // Forzar reconstrucción con textura
}

static sf::Color get_random_flower_color() 
{
    static const sf::Color colors[] = {
        sf::Color::Yellow,
        sf::Color(255, 105, 180),  // Rosa
        sf::Color::White,
        sf::Color(180, 120, 255),  // Púrpura
        sf::Color(255, 150, 100),  // Naranja
    };
    return colors[rand() % 5];
}
   
void terrain_generator::generate(float frequency, float seaLevel) 
{
    int octaves = 6;
    float centerX = _height_map.width / 2.0f;
    float centerY = _height_map.height / 2.0f;
    float maxDist = std::min(_height_map.width, _height_map.height) / 2.0f * 0.95f;
    
    const float SEA_LEVEL = 0.35f;

    for (int y = 0; y < _height_map.height; ++y)  
    {
        for (int x = 0; x < _height_map.width; ++x) 
        {
            // 1. Calcular coordenadas normalizadas al centro
            float dx = (x - centerX);
            float dy = (y - centerY);
            float dist = std::sqrt(dx*dx + dy*dy) / maxDist;
            
            // 2. CORTE DURO: Nada de tierra más allá del 90% del radio
            if (dist > 0.90f)
            {
                _height_map.at(x, y) = 0.0f;
                continue;
            }
            
            // 3. DEFORMACIÓN DEL RADIO (Domain Warping)
            // Usamos el ruido con frecuencia muy baja para crear formas alargadas
            float shape_noise_x = (x - centerX) * 0.01f; // Frecuencia baja
            float shape_noise_y = (y - centerY) * 0.01f;
            float shape_val = noise.fractal_brownian_motion(shape_noise_x, shape_noise_y, 8); // Solo 2 octavas para formas grandes
            
            // shape_val está entre -1 y 1, lo mapeamos a un multiplicador de radio
            // 0.6 significa que el radio puede variar entre 0.4 y 1.6 veces su valor original
            float radius_modifier = 1.0f + shape_val * 0.8f; 
            
            // Si el modificador es negativo (imposible en la práctica con 0.6, pero por seguridad)
            radius_modifier = std::max(0.3f, radius_modifier);
            
            // 4. Nueva distancia deformada
            float warped_dist = dist / radius_modifier;
            
            // 5. Máscara radial basada en la distancia deformada
            float radial_mask = 1.0f - warped_dist;
            radial_mask = std::max(0.0f, std::min(1.0f, radial_mask));
            radial_mask = radial_mask * radial_mask * (3 - 2 * radial_mask);
            
            // 6. Ruido para el terreno (montañas, valles)
            float nx = (x - centerX) * frequency;
            float ny = (y - centerY) * frequency;
            float noise_val = noise.fractal_brownian_motion(nx, ny, octaves);
            
            // 7. Combinar
            float height = radial_mask * 0.7f + (noise_val * 0.3f);
            height *= radial_mask; // Falloff extra en los bordes
            
            // 8. Asegurar rango
            height = std::max(0.0f, std::min(1.0f, height));
            
            _height_map.at(x, y) = height;
        }
    }
    _vertices_dirty = true;
}

sf::Color terrain_generator::get_color(float height) 
{
    if (height < 0.35f) 
    {
        float depth = (0.35f - height) / 0.35f;
        if (depth > 0.5f) 
        {
            return sf::Color(20, 60, 140);
        } 
        else 
        {
            return sf::Color(60, 130, 200);
        }
    } 
    else if (height < 0.42f) 
    {
        return sf::Color(194, 178, 128);
    } 
    else if (height < 0.55f) 
    {
        return sf::Color(120, 190, 80);
    } 
    else if (height < 0.65f) 
    {
        return sf::Color(80, 160, 60);
    } 
    else if (height < 0.75f) 
    {
        return sf::Color(150, 130, 90);
    } 
    else if (height < 0.85f) 
    {
        return sf::Color(180, 160, 130);
    } 
    else 
    {
        return sf::Color(240, 240, 255);
    }
}
    
void terrain_generator::rebuild_vertices(float tile_size)
{
    _vertices.clear();
    _vertices.setPrimitiveType(sf::PrimitiveType::Triangles);
    
    _vertices_colored.clear();
    _vertices_colored.setPrimitiveType(sf::PrimitiveType::Triangles);
    
    // Reservar espacio (estimación: 6 vértices por tile)
    size_t total_tiles = _height_map.width * _height_map.height;
    _vertices.resize(total_tiles * 6);
    _vertices_colored.resize(total_tiles * 6);
    
    // Offset para centrar el terreno
    float totalWidth = _height_map.width * tile_size;
    float totalHeight = _height_map.height * tile_size;
    float offsetX = -totalWidth / 2.0f;
    float offsetY = -totalHeight / 2.0f;
    
    size_t tex_index = 0;
    size_t col_index = 0;
    
    // Tamaño de la textura del sheet (para calcular UVs)
    sf::Vector2u tex_size(1, 1);
    if (_grass_sheet) {
        tex_size = _grass_sheet->get_texture().getSize();
    }
    
    for (int y = 0; y < _height_map.height; ++y) 
    {
        for (int x = 0; x < _height_map.width; ++x) 
        {
            float height = _height_map.at(x, y);
            
            // Coordenadas del tile
            float left   = x * tile_size + offsetX;
            float top    = y * tile_size + offsetY;
            float right  = left + tile_size;
            float bottom = top + tile_size;
            
            // ============ ZONAS DE TELETRANSPORTE (color) ============
            if (height > 0.35f) 
            {
                if (x < 15) 
                {
                    sf::Color color(160, 32, 240);  // Púrpura
                    _vertices_colored[col_index + 0] = sf::Vertex{sf::Vector2f(left,  top),    color};
                    _vertices_colored[col_index + 1] = sf::Vertex{sf::Vector2f(right, top),    color};
                    _vertices_colored[col_index + 2] = sf::Vertex{sf::Vector2f(left,  bottom), color};
                    _vertices_colored[col_index + 3] = sf::Vertex{sf::Vector2f(right, top),    color};
                    _vertices_colored[col_index + 4] = sf::Vertex{sf::Vector2f(right, bottom), color};
                    _vertices_colored[col_index + 5] = sf::Vertex{sf::Vector2f(left,  bottom), color};
                    col_index += 6;
                    continue;
                }
                else if (x > _height_map.width - 15) 
                {
                    sf::Color color(255, 20, 147);  // Rosa
                    _vertices_colored[col_index + 0] = sf::Vertex{sf::Vector2f(left,  top),    color};
                    _vertices_colored[col_index + 1] = sf::Vertex{sf::Vector2f(right, top),    color};
                    _vertices_colored[col_index + 2] = sf::Vertex{sf::Vector2f(left,  bottom), color};
                    _vertices_colored[col_index + 3] = sf::Vertex{sf::Vector2f(right, top),    color};
                    _vertices_colored[col_index + 4] = sf::Vertex{sf::Vector2f(right, bottom), color};
                    _vertices_colored[col_index + 5] = sf::Vertex{sf::Vector2f(left,  bottom), color};
                    col_index += 6;
                    continue;
                }
            }
            
            // ============ CÉSPED TEXTURIZADO ============
            bool is_light_grass = (height >= 0.42f && height < 0.55f);
            bool is_dark_grass  = (height >= 0.55f && height < 0.65f);
            
            if (_grass_sheet && (is_light_grass || is_dark_grass)) 
            {
                // Variación determinista según (x, y)
                int variation = ((x * 7 + y * 13) & 0x7FFFFFFF) % 4;
                
                std::string frame_name = (is_light_grass ? "grass_light_" : "grass_dark_") + std::to_string(variation);
                                         
                sf::IntRect rect = _grass_sheet->get_frame(frame_name);
                
                // Calcular UVs
                float u1 = rect.position.x / (float)tex_size.x;
                float v1 = rect.position.y / (float)tex_size.y;
                float u2 = (rect.position.x + rect.size.x) / (float)tex_size.x;
                float v2 = (rect.position.y + rect.size.y) / (float)tex_size.y;
                
                sf::Color white = sf::Color::White;  // Sin tinte
                _vertices[tex_index + 0] = sf::Vertex{sf::Vector2f(left,  top),    white, sf::Vector2f(u1, v1)};
                _vertices[tex_index + 1] = sf::Vertex{sf::Vector2f(right, top),    white, sf::Vector2f(u2, v1)};
                _vertices[tex_index + 2] = sf::Vertex{sf::Vector2f(left,  bottom), white, sf::Vector2f(u1, v2)};
                _vertices[tex_index + 3] = sf::Vertex{sf::Vector2f(right, top),    white, sf::Vector2f(u2, v1)};
                _vertices[tex_index + 4] = sf::Vertex{sf::Vector2f(right, bottom), white, sf::Vector2f(u2, v2)};
                _vertices[tex_index + 5] = sf::Vertex{sf::Vector2f(left,  bottom), white, sf::Vector2f(u1, v2)};
                tex_index += 6;
            }
            // ============ OTROS BIOMAS (color sólido) ============
            else 
            {
                sf::Color color = get_color(height);
                _vertices_colored[col_index + 0] = sf::Vertex{sf::Vector2f(left,  top),    color};
                _vertices_colored[col_index + 1] = sf::Vertex{sf::Vector2f(right, top),    color};
                _vertices_colored[col_index + 2] = sf::Vertex{sf::Vector2f(left,  bottom), color};
                _vertices_colored[col_index + 3] = sf::Vertex{sf::Vector2f(right, top),    color};
                _vertices_colored[col_index + 4] = sf::Vertex{sf::Vector2f(right, bottom), color};
                _vertices_colored[col_index + 5] = sf::Vertex{sf::Vector2f(left,  bottom), color};
                col_index += 6;
            }
        }
    }
    
    // Recortar los sobrantes de la estimación
    _vertices.resize(tex_index);
    _vertices_colored.resize(col_index);
    
    _vertices_dirty = false;
}

sf::Vector2f terrain_generator::find_spawn_point(float tile_size) const
{
    // Buscar el tile más alto en el centro del mapa (dentro de un radio)
    int center_x = _height_map.width / 2;
    int center_y = _height_map.height / 2;
    int search_radius = 50;  // Buscar en un radio de 50 tiles
    
    int best_x = center_x;
    int best_y = center_y;
    float best_height = -1.0f;
    
    for (int y = center_y - search_radius; y < center_y + search_radius; ++y)
    {
        for (int x = center_x - search_radius; x < center_x + search_radius; ++x)
        {
            if (x < 0 || x >= _height_map.width || y < 0 || y >= _height_map.height) continue;
                
            float h = _height_map.at(x, y);
            if (h > best_height)
            {
                best_height = h;
                best_x = x;
                best_y = y;
            }
        }
    }
    
    // Convertir coordenadas del mapa a coordenadas del mundo
    // El centro del mapa es (0, 0) en el mundo
    float world_x = (best_x - _height_map.width / 2.0f) * tile_size;
    float world_y = (best_y - _height_map.height / 2.0f) * tile_size;
    
    return sf::Vector2f(world_x, world_y);
}

void terrain_generator::generate_props(float tile_size, Designar::DynArray<Prop>& out) 
{
    out.clear();
    
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    
    // ✅ Primero: decidir si esta isla tiene flor de sueño (1% de probabilidad)
    bool island_has_dream_flower = (dist(rng) < 0.01f);
    bool island_has_flower_field = (dist(rng) < 0.05f);
    
    // Posición aleatoria para el campo de flores (si existe)
    int field_center_x = rng() % _height_map.width;
    int field_center_y = rng() % _height_map.height;
    
    for (int y = 0; y < _height_map.height; ++y) 
    {
        for (int x = 0; x < _height_map.width; ++x) 
        {
            float height = _height_map.at(x, y);
            float world_x = (x - _height_map.width / 2.0f) * tile_size;
            float world_y = (y - _height_map.height / 2.0f) * tile_size;
            
            float offset_x = (dist(rng) - 0.5f) * tile_size;
            float offset_y = (dist(rng) - 0.5f) * tile_size;
            sf::Vector2f pos(world_x + offset_x, world_y + offset_y);
            
            // === FLOR DE SUEÑO (1% por isla, en zona de pasto) ===
            if (island_has_dream_flower && 
                height > 0.42f && height < 0.65f && 
                dist(rng) < 0.001f) 
            {
                out.append({pos, PropType::DREAM_FLOWER, tile_size * 0.1f, sf::Color(200, 100, 255)});
                island_has_dream_flower = false; // Solo una
                continue;
            }
            
            // === CAMPO DE FLORES (grupo de flores en una zona) ===
            if (island_has_flower_field && height > 0.42f && height < 0.65f) {
                int dx = std::abs(x - field_center_x);
                int dy = std::abs(y - field_center_y);
                int radius_tiles = 8;
                
                if (dx < radius_tiles && dy < radius_tiles && dist(rng) < 0.4f) {
                    // 10% de probabilidad de flor de sueño dentro del campo
                    if (dist(rng) < 0.10f) {
                        out.append({pos, PropType::DREAM_FLOWER, tile_size * 0.1f, sf::Color(200, 100, 255)});
                    } else {
                        out.append({pos, PropType::FLOWER, 0.0f, get_random_flower_color()});
                    }
                    continue;
                }
            }
            
            // === ÁRBOLES (TREE, MANGO_TREE o LIANA_TREE) ===
            if (height > 0.42f && height < 0.75f && dist(rng) < 0.02f) 
            {
                float roll = dist(rng);
                PropType tree_type = PropType::TREE;
                sf::Color color = sf::Color::White;
                
                if (roll < 0.10f) {
                    tree_type = PropType::MANGO_TREE;
                    color = sf::Color(255, 180, 60);  // Naranja
                } else if (roll < 0.20f) {
                    tree_type = PropType::LIANA_TREE;
                    color = sf::Color(120, 180, 80);  // Verde claro
                }
                
                out.append({pos, tree_type, tile_size * 0.3f, color});
                continue;
            }
            
            // === FLORES SUELTAS (decorativas) ===
            if (height > 0.42f && height < 0.65f && dist(rng) < 0.03f) 
            {
                out.append({pos, PropType::FLOWER, 0.0f, get_random_flower_color()});
                continue;
            }
            
            // === ARBUSTO DE MORAS (30% de probabilidad por isla, aquí 3%) ===
            if (height > 0.42f && height < 0.55f && dist(rng) < 0.03f) 
            {
                out.append({pos, PropType::BERRY_BUSH, tile_size * 0.2f, sf::Color(100, 50, 150)});
                continue;
            }
            
            // === ROCA GRANDE (zonas altas, 1% de probabilidad) ===
            if (height > 0.55f && height < 0.85f && dist(rng) < 0.01f) 
            {
                out.append({pos, PropType::LARGE_ROCK, tile_size * 0.4f, sf::Color(100, 100, 110)});
                continue;
            }
            
            // === PIEDRA PEQUEÑA (zonas altas, 1.5%) ===
            if (height > 0.55f && height < 0.85f && dist(rng) < 0.015f) 
            {
                out.append({pos, PropType::STONE, tile_size * 0.25f, sf::Color(120, 120, 130)});
            }
        }
    }
}

void terrain_generator::draw_props(sf::RenderWindow& window, const Designar::DynArray<Prop>& props, float tile_size ) 
{
    // Obtenemos la vista actual para no dibujar lo que está fuera de pantalla (Culling)
    sf::FloatRect view_bounds = window.getView().getViewport();
    sf::Vector2f view_center = window.getView().getCenter();
    sf::Vector2f view_size = window.getView().getSize();
    
    float left = view_center.x - view_size.x / 2.0f;
    float right = view_center.x + view_size.x / 2.0f;
    float top = view_center.y - view_size.y / 2.0f;
    float bottom = view_center.y + view_size.y / 2.0f;
    float margin = 50.0f; // Margen extra para no verlos aparecer de golpe

    sf::CircleShape canopy;
    sf::RectangleShape trunk;
    sf::CircleShape flower;

    for (const auto& prop : props)
    {
        if (prop.state == PropState::GONE) continue;
        if (prop.state == PropState::DEPLETED) 
        {
            // Dibujar versión "talada" (tocón) o saltar
            //continue;
        }
        // Culling: Si está fuera de la pantalla, no lo dibujamos (ahorra mucha CPU)
        if (prop.position.x < left - margin || prop.position.x > right + margin || prop.position.y < top - margin || prop.position.y > bottom + margin)
        {
            continue;
        }

        if (prop.type == PropType::TREE)
        {
            trunk.setSize(sf::Vector2f(tile_size * 0.2f, tile_size * 0.7f));
            trunk.setFillColor(sf::Color(101, 67, 33)); // Marrón
            trunk.setOrigin(sf::Vector2f(tile_size * 0.1f, tile_size * 0.7f)); // Origen abajo
            trunk.setPosition(prop.position);
            window.draw(trunk);

            float canopy_radius = tile_size * 0.4f;
            canopy.setRadius(canopy_radius);
            canopy.setOrigin(sf::Vector2f(canopy_radius, canopy_radius));
            canopy.setFillColor(sf::Color(34, 139, 34)); // Verde bosque

            canopy.setPosition(sf::Vector2f(prop.position.x, prop.position.y - tile_size * 0.6f));
            window.draw(canopy);
        }
        else if (prop.type == PropType::FLOWER)
        {
            float flower_radius = tile_size * 0.08f;
            flower.setRadius(flower_radius);
            flower.setOrigin(sf::Vector2f(flower_radius, flower_radius));
            flower.setPosition(prop.position);
            
            // Colores aleatorios para las flores (amarillo, rosa, blanco)
            flower.setFillColor(prop.color);
            window.draw(flower);
        }
        else if (prop.type == PropType::MANGO_TREE) 
        {
            // Tronco (siempre)
            trunk.setSize(sf::Vector2f(tile_size * 0.2f, tile_size * 0.7f));
            trunk.setFillColor(sf::Color(101, 67, 33));
            trunk.setOrigin(sf::Vector2f(tile_size * 0.1f, tile_size * 0.7f));
            trunk.setPosition(prop.position);
            window.draw(trunk);
    
            // Copa (siempre, pero apagada si está agotado)
            float r = tile_size * 0.4f;
            canopy.setRadius(r);
            canopy.setOrigin(sf::Vector2f(r, r));
            canopy.setFillColor(prop.state == PropState::AVAILABLE 
                ? sf::Color(34, 139, 34)      // Verde brillante
                : sf::Color(60, 100, 60));    // Verde apagado
            canopy.setPosition(sf::Vector2f(prop.position.x, prop.position.y - tile_size * 0.6f));
            window.draw(canopy);
    
            // Mangos SOLO si está disponible
            if (prop.state == PropState::AVAILABLE) 
            {
                for (int i = 0; i < 3; ++i) 
                {
                    sf::CircleShape mango(tile_size * 0.08f);
                    mango.setOrigin(sf::Vector2f(tile_size * 0.08f, tile_size * 0.08f));
                    mango.setFillColor(sf::Color(255, 180, 60));
                    mango.setPosition(sf::Vector2f(prop.position.x + (i - 1) * tile_size * 0.15f, prop.position.y - tile_size * 0.7f)); 
                    window.draw(mango);
                }
            }
        }
        else if (prop.type == PropType::LIANA_TREE) 
        {
            // Tronco
            trunk.setSize(sf::Vector2f(tile_size * 0.2f, tile_size * 0.7f));
            trunk.setFillColor(sf::Color(101, 67, 33));
            trunk.setOrigin(sf::Vector2f(tile_size * 0.1f, tile_size * 0.7f));
            trunk.setPosition(prop.position);
            window.draw(trunk);
    
            // Copa (siempre, más apagada si está agotado)
            float r = tile_size * 0.4f;
            canopy.setRadius(r);
            canopy.setOrigin(sf::Vector2f(r, r));
            canopy.setFillColor(prop.state == PropState::AVAILABLE 
                ? sf::Color(120, 180, 80)     // Verde claro
                : sf::Color(80, 120, 60));    // Verde oscuro
            canopy.setPosition(sf::Vector2f(prop.position.x, prop.position.y - tile_size * 0.6f));
            window.draw(canopy);
    
            // Lianas SOLO si está disponible
            if (prop.state == PropState::AVAILABLE) 
            {
                sf::RectangleShape liana(sf::Vector2f(2.0f, tile_size * 0.5f));
                liana.setFillColor(sf::Color(80, 140, 60));
                liana.setPosition(sf::Vector2f( prop.position.x - tile_size * 0.2f, prop.position.y - tile_size * 0.4f));
                window.draw(liana);
        
                sf::RectangleShape liana2(sf::Vector2f(2.0f, tile_size * 0.4f));
                liana2.setFillColor(sf::Color(80, 140, 60));
                liana2.setPosition(sf::Vector2f (prop.position.x + tile_size * 0.2f, prop.position.y - tile_size * 0.3f));  
                window.draw(liana2);
            }
        }
        else if (prop.type == PropType::DREAM_FLOWER) 
        {
            float r = tile_size * 0.12f;
            flower.setRadius(r);
            flower.setOrigin(sf::Vector2f(r, r));
            flower.setPosition(prop.position);
            flower.setFillColor(prop.color);
            flower.setOutlineColor(sf::Color(255, 255, 255));
            flower.setOutlineThickness(2.0f);
            window.draw(flower);
        }
        else if (prop.type == PropType::LARGE_ROCK) 
        {
            float r = tile_size * 0.35f;
            sf::CircleShape rock(r, 7);
            rock.setOrigin(sf::Vector2f(r, r));
            rock.setPosition(prop.position);
            rock.setFillColor(prop.color);
            rock.setOutlineColor(sf::Color(60, 60, 70));
            rock.setOutlineThickness(2.0f);
            window.draw(rock);
        }
        else if (prop.type == PropType::BERRY_BUSH) 
        {
            // Arbusto (círculo verde oscuro)
            float r = tile_size * 0.25f;
            sf::CircleShape bush(r, 6);
            bush.setOrigin(sf::Vector2f(r, r));
            bush.setPosition(prop.position);
            bush.setFillColor(prop.color);
            window.draw(bush);
            
            // Moras (puntos rojos si está disponible)
            if (prop.state == PropState::AVAILABLE) {
                for (int i = 0; i < 3; ++i) {
                    sf::CircleShape berry(tile_size * 0.05f);
                    berry.setOrigin(sf::Vector2f(tile_size * 0.05f, tile_size * 0.05f));
                    berry.setFillColor(sf::Color(200, 50, 100));
                    berry.setPosition(sf::Vector2f(
                        prop.position.x + (i - 1) * tile_size * 0.1f,
                        prop.position.y - tile_size * 0.1f));
                    window.draw(berry);
                }
            }
        }
    }
}

sf::Vector2f terrain_generator::find_edge(float dir_x, float dir_y, float tile_size) const
{
    // Normalizar la dirección
    float length = std::sqrt(dir_x * dir_x + dir_y * dir_y);
    if (length > 0.0f) 
    {
        dir_x /= length;
        dir_y /= length;
    }

    float centerX = _height_map.width / 2.0f;
    float centerY = _height_map.height / 2.0f;
    
    float current_x = centerX;
    float current_y = centerY;
    
    // Avanzamos en pasos pequeños (0.5 tiles) hasta encontrar agua
    float step = 0.5f; 
    
    while (true)  
    {
        current_x += dir_x * step;
        current_y += dir_y * step;
        
        int tile_x = static_cast<int>(current_x);
        int tile_y = static_cast<int>(current_y);
        
        // Si nos salimos del mapa, nos detenemos
        if (tile_x < 0 || tile_x >= _height_map.width || tile_y < 0 || tile_y >= _height_map.height)     
        {
            break;
        }
        
        // Si encontramos cielo/agua, retrocedemos un paso (para quedarnos en tierra)
        if (_height_map.at(tile_x, tile_y) <= 0.35f) 
        {
            current_x -= dir_x * step;
            current_y -= dir_y * step;
            break;
        }
    }
    
    // Convertir a coordenadas del mundo
    float world_x = (current_x - _height_map.width / 2.0f) * tile_size;
    float world_y = (current_y - _height_map.height / 2.0f) * tile_size;
    
    return sf::Vector2f(world_x, world_y);
}

void terrain_generator::draw(sf::RenderWindow& window, float tileSize) 
{
    if (_vertices_dirty) 
    {
        rebuild_vertices(tileSize);
    }
    
    // 1. Biomas con color (sin textura)
    if (_vertices_colored.getVertexCount() > 0) 
    {
        window.draw(_vertices_colored);
    }
    
    // 2. Césped con textura
    if (_grass_sheet && _vertices.getVertexCount() > 0) 
    {
        sf::RenderStates states;
        states.texture = &_grass_sheet->get_texture();
        window.draw(_vertices, states);
    }
}

void terrain_generator::clear() 
{
    _vertices.clear();
    _vertices_colored.clear();
    _vertices_dirty = true;
}

const height_map& terrain_generator::get_height_map() const { return _height_map; }


