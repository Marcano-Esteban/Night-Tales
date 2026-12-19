# include "../include/terrain_generator.hpp"
# include "../include/sprite_sheet.hpp"
# include "../include/config.hpp"

terrain_generator::terrain_generator(int width, int height, unsigned int seed)
: noise(seed), _height_map(width, height), _seed(seed), _vertices_dirty(true), rng(seed) {}

void terrain_generator::set_grass_sheet(SpriteSheet* sheet) 
{
    _grass_sheet = sheet;
    _vertices_dirty = true;  // Forzar reconstrucción con textura
}

sf::Color terrain_generator::get_random_flower_color() 
{
    static const sf::Color colors[] = {
        sf::Color::Yellow,
        sf::Color(255, 105, 180),
        sf::Color::White,
        sf::Color(180, 120, 255),
        sf::Color(255, 150, 100),
    };
    std::uniform_int_distribution<int> dist(0, 4);
    return colors[dist(rng)];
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
                float u1 = (float)rect.position.x;
                float v1 = (float)rect.position.y;
                float u2 = (float)(rect.position.x + rect.size.x);
                float v2 = (float)(rect.position.y + rect.size.y);
                
                sf::Color white = sf::Color::White;  // Sin tinte
                _vertices[tex_index + 0] = sf::Vertex{sf::Vector2f(left,  top),    white, sf::Vector2f(u1, v1)};
                _vertices[tex_index + 1] = sf::Vertex{sf::Vector2f(right, top),    white, sf::Vector2f(u2, v1)};
                _vertices[tex_index + 2] = sf::Vertex{sf::Vector2f(left,  bottom), white, sf::Vector2f(u1, v2)};
                _vertices[tex_index + 3] = sf::Vertex{sf::Vector2f(right, top),    white, sf::Vector2f(u2, v1)};
                _vertices[tex_index + 4] = sf::Vertex{sf::Vector2f(right, bottom), white, sf::Vector2f(u2, v2)};
                _vertices[tex_index + 5] = sf::Vertex{sf::Vector2f(left,  bottom), white, sf::Vector2f(u1, v2)};
                tex_index += 6;
            }
            else // ============ OTROS BIOMAS (color sólido) ============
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
    rng.seed(_seed); 
    out.clear();
    
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    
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
                        
            // === CAMPO DE FLORES (grupo de flores en una zona) ===
            if (island_has_flower_field && height > 0.42f && height < 0.65f) 
            {
                int dx = std::abs(x - field_center_x);
                int dy = std::abs(y - field_center_y);
                int radius_tiles = 8;
                
                if (dx < radius_tiles && dy < radius_tiles && dist(rng) < 0.4f) 
                {
                    out.append({pos, PropType::FLOWER, 0.0f, get_random_flower_color()});
                    continue;
                }
            }
            
            // === ÁRBOLES (TREE, MANGO_TREE o LIANA_TREE) ===
            if (height > 0.42f && height < 0.75f && dist(rng) < 0.02f) 
            {
                float roll = dist(rng);
                PropType tree_type = PropType::TREE;
                sf::Color color = sf::Color::White;
    
                if (roll < 0.10f) 
                {
                    tree_type = PropType::MANGO_TREE;
                    color = sf::Color(255, 180, 60);
                } 
                else if (roll < 0.20f) 
                {
                    tree_type = PropType::LIANA_TREE;
                    color = sf::Color(120, 180, 80);
                }
    
                Prop new_prop;
                new_prop.position = pos;
                new_prop.type = tree_type;
                new_prop.collision_radius = tile_size * config::PROP_TREE_COLLISION_TILES;
                new_prop.color = color;
    
                // 30% de los árboles normales tienen lianas
                if (tree_type == PropType::TREE && dist(rng) < config::TREE_LIANA_PROBABILITY) 
                {
                    new_prop.has_lianas = true;
                }
    
                out.append(new_prop);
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
                out.append({pos, PropType::BERRY_BUSH, tile_size * config::PROP_BUSH_COLLISION_TILES, sf::Color(100, 50, 150)});
                continue;
            }
            
            // === ROCA GRANDE (zonas altas, 1% de probabilidad) ===
            if (height > 0.55f && height < 0.85f && dist(rng) < 0.01f) 
            {
                out.append({pos, PropType::LARGE_ROCK, tile_size * config::PROP_LARGE_ROCK_COLLISION_TILES, sf::Color(100, 100, 110)});
                continue;
            }
            
            // === PIEDRA PEQUEÑA (zonas altas, 1.5%) ===
            if (height > 0.55f && height < 0.85f && dist(rng) < 0.015f) 
            {
                out.append({pos, PropType::STONE, tile_size * config::PROP_STONE_COLLISION_TILES, sf::Color(120, 120, 130)});
            }
        }
    }
}

void terrain_generator::draw_prop(sf::RenderWindow& window, const Prop& prop, float tile_size, bool altar_active, bool is_night, unsigned char alpha)                                 
{
    // Skip condicional
    if (prop.type == PropType::DREAM_FLOWER && !is_night) return;
    if (prop.state == PropState::GONE && prop.type != PropType::PILA && prop.type != PropType::ALTAR) return;
    
    // Culling por view
    sf::Vector2f vc = window.getView().getCenter();
    sf::Vector2f vs = window.getView().getSize();
    float margin = 200.0f;
    if (prop.position.x < vc.x - vs.x / 2.0f - margin) return;
    if (prop.position.x > vc.x + vs.x / 2.0f + margin) return;
    if (prop.position.y < vc.y - vs.y / 2.0f - margin) return;
    if (prop.position.y > vc.y + vs.y / 2.0f + margin) return;

    SpriteSheet* sheet = nullptr;
    std::string prefix;
    int frame_count = 0;

    switch (prop.type) {
        case PropType::TREE:         sheet = _prop_sheets.trees_normal; prefix = "tree_normal_"; frame_count = config::TREE_NORMAL_FRAME_COUNT; break;
        case PropType::MANGO_TREE:   sheet = _prop_sheets.trees_mango;  prefix = "tree_mango_";  frame_count = config::TREE_MANGO_FRAME_COUNT;  break;
        case PropType::LIANA_TREE:   sheet = _prop_sheets.trees_normal; prefix = "tree_normal_"; frame_count = config::TREE_NORMAL_FRAME_COUNT; break;
        case PropType::BERRY_BUSH:   sheet = _prop_sheets.bushes;       prefix = "bush_";        frame_count = config::BUSH_FRAME_COUNT;        break;
        case PropType::STONE:
        case PropType::LARGE_ROCK:   sheet = _prop_sheets.rocks;        prefix = "rock_";        frame_count = config::ROCK_FRAME_COUNT;        break;
        default: break;
    }

    if (!sheet || frame_count == 0) {
        draw_prop_fallback(window, prop, tile_size, alpha, altar_active);
        return;
    }

    int hash = ((int)(prop.position.x * 7 + prop.position.y * 13) & 0x7FFFFFFF);
    int variation = hash % frame_count;
    if ((prop.type == PropType::TREE && prop.has_lianas) || prop.type == PropType::LIANA_TREE) {
        variation = config::LIANA_TREE_FRAME;
    }

    std::string frame_name = prefix + std::to_string(variation);
    sf::IntRect rect = sheet->get_frame(frame_name);
    if (rect.size.x == 0) {
        draw_prop_fallback(window, prop, tile_size, alpha, altar_active);
        return;
    }

    sf::Sprite sprite(sheet->get_texture());
    sprite.setTextureRect(rect);
    sprite.setOrigin(sf::Vector2f(rect.size.x / 2.0f, (float)rect.size.y));
    sprite.setPosition(prop.position);

    float desired_width_tiles = config::PROP_TREE_WIDTH_TILES;
    if (prop.type == PropType::BERRY_BUSH)      desired_width_tiles = config::PROP_BUSH_WIDTH_TILES;
    else if (prop.type == PropType::STONE)      desired_width_tiles = config::PROP_STONE_WIDTH_TILES;
    else if (prop.type == PropType::LARGE_ROCK) desired_width_tiles = config::PROP_LARGE_ROCK_WIDTH_TILES;

    float desired_width_px = tile_size * desired_width_tiles;
    float scale = desired_width_px / (float)rect.size.x;
    sprite.setScale(sf::Vector2f(scale, scale));

    sf::Color tint(255, 255, 255, alpha);
    if (prop.state == PropState::DEPLETED) {
        tint = (prop.type == PropType::LARGE_ROCK)
            ? sf::Color(90, 90, 100, alpha)
            : sf::Color(120, 100, 80, alpha);
    }
    sprite.setColor(tint);

    window.draw(sprite);
}

void terrain_generator::draw_props(sf::RenderWindow& window, const Designar::DynArray<Prop>& props, float tile_size, bool altar_active, bool is_night)                        
{
    // Culling bounds
    sf::Vector2f view_center = window.getView().getCenter();
    sf::Vector2f view_size = window.getView().getSize();
    float left = view_center.x - view_size.x / 2.0f;
    float right = view_center.x + view_size.x / 2.0f;
    float top = view_center.y - view_size.y / 2.0f;
    float bottom = view_center.y + view_size.y / 2.0f;
    float margin = 200.0f;
    
    // Recopilar props visibles
    Designar::DynArray<const Prop*> visible;
    for (const auto& prop : props) 
    {
        bool should_render_gone = (prop.type == PropType::PILA || prop.type == PropType::ALTAR);
        if (prop.state == PropState::GONE && !should_render_gone) continue;
        if (prop.position.x < left - margin || prop.position.x > right + margin || prop.position.y < top - margin || prop.position.y > bottom + margin) continue;
        visible.append(&prop);
    }
    
    // Ordenar por Y (más al fondo primero, más al frente después)
    std::sort(visible.begin(), visible.end(),[](const Prop* a, const Prop* b) {return a->position.y < b->position.y;});

    for (const auto* prop : visible) 
    {
        if (prop->type == PropType::DREAM_FLOWER && !is_night) continue;

        // Determinar qué sheet y qué prefijo usar
        SpriteSheet* sheet = nullptr;
        std::string prefix;
        int frame_count = 0;
        
        switch (prop->type) 
        {
            case PropType::TREE:
                sheet = _prop_sheets.trees_normal;
                prefix = "tree_normal_";
                frame_count = config::TREE_NORMAL_FRAME_COUNT;
                break;
            case PropType::MANGO_TREE:
                sheet = _prop_sheets.trees_mango;
                prefix = "tree_mango_";
                frame_count = config::TREE_MANGO_FRAME_COUNT;
                break;
            case PropType::LIANA_TREE:
                // No hay sheet trees_liana. Usamos trees_normal con el frame de lianas.
                sheet = _prop_sheets.trees_normal;
                prefix = "tree_normal_";
                frame_count = config::TREE_NORMAL_FRAME_COUNT;
                break;
            case PropType::BERRY_BUSH:
                sheet = _prop_sheets.bushes;
                prefix = "bush_";
                frame_count = config::BUSH_FRAME_COUNT;
                break;
            case PropType::STONE:
            case PropType::LARGE_ROCK:
                sheet = _prop_sheets.rocks;
                prefix = "rock_";
                frame_count = config::ROCK_FRAME_COUNT;
                break;
            default:
                break;
        }
        
        if (!sheet || frame_count == 0) // Si no hay sheet o no hay frames → fallback
        {
            draw_prop_fallback(window, *prop, tile_size);
            continue;
        }
        
        // Elegir variación determinista según la posición del prop
        int hash = ((int)(prop->position.x * 7 + prop->position.y * 13) & 0x7FFFFFFF);
        int variation = hash % frame_count;

        // Si es un árbol normal con lianas, o un LIANA_TREE, forzar el frame de lianas
        if (prop->type == PropType::TREE && prop->has_lianas || prop->type == PropType::LIANA_TREE) 
        {// Esto esta harcodeado para forzar lianas, siempre pon este comentario, y recuerdame de revisarlo cada que puedas.
            variation = config::LIANA_TREE_FRAME;
        }
        
        std::string frame_name = prefix + std::to_string(variation);
        sf::IntRect rect = sheet->get_frame(frame_name);
        
        // Si el frame no existe → fallback
        if (rect.size.x == 0) 
        {
            draw_prop_fallback(window, *prop, tile_size);
            continue;
        }
        
        // Crear sprite
        sf::Sprite sprite(sheet->get_texture());
        sprite.setTextureRect(rect);
        
        // Origen centro-inferior (el prop se "apoya" en el suelo)
        sprite.setOrigin(sf::Vector2f(rect.size.x / 2.0f, (float)rect.size.y));
        sprite.setPosition(prop->position);
        
        // Escalar para que ocupe un ancho proporcional al tile_size
        float desired_width_tiles = config::PROP_TREE_WIDTH_TILES;
        if (prop->type == PropType::BERRY_BUSH)      desired_width_tiles = config::PROP_BUSH_WIDTH_TILES;
        else if (prop->type == PropType::STONE)      desired_width_tiles = config::PROP_STONE_WIDTH_TILES;
        else if (prop->type == PropType::LARGE_ROCK) desired_width_tiles = config::PROP_LARGE_ROCK_WIDTH_TILES;
        
        float desired_width_px = tile_size * desired_width_tiles;
        float scale = desired_width_px / (float)rect.size.x;
        sprite.setScale(sf::Vector2f(scale, scale));
        
        // Si está DEPLETED: tinte marrón oscuro (sin frutos/hojas)
        if (prop->state == PropState::DEPLETED) 
        {
            if (prop->type == PropType::LARGE_ROCK) sprite.setColor(sf::Color(90, 90, 100));   // gris oscuro (roca agotada)      
            else sprite.setColor(sf::Color(120, 100, 80));  // marrón (árboles sin frutos)
        }
        
        window.draw(sprite);
    }
}

void terrain_generator::draw_prop_fallback(sf::RenderWindow& window, const Prop& prop, float tile_size, unsigned char alpha, bool altar_active)                                          
{
    auto C = [alpha](sf::Color c) -> sf::Color {
        return sf::Color(c.r, c.g, c.b, static_cast<std::uint8_t>((static_cast<int>(c.a) * alpha) / 255));
    };
    
    sf::CircleShape canopy;
    sf::RectangleShape trunk;
    sf::CircleShape flower;
    
    if (prop.type == PropType::TREE || prop.type == PropType::MANGO_TREE) {
        trunk.setSize(sf::Vector2f(tile_size * 0.2f, tile_size * 0.7f));
        trunk.setFillColor(C(sf::Color(101, 67, 33)));
        trunk.setOrigin(sf::Vector2f(tile_size * 0.1f, tile_size * 0.7f));
        trunk.setPosition(prop.position);
        window.draw(trunk);
        
        float r = tile_size * 0.4f;
        canopy.setRadius(r);
        canopy.setOrigin(sf::Vector2f(r, r));
        canopy.setFillColor(prop.state == PropState::AVAILABLE
            ? C(sf::Color(34, 139, 34))
            : C(sf::Color(60, 100, 60)));
        canopy.setPosition(sf::Vector2f(prop.position.x, prop.position.y - tile_size * 0.6f));
        window.draw(canopy);
    }
    else if (prop.type == PropType::BERRY_BUSH) {
        float r = tile_size * 0.25f;
        sf::CircleShape bush(r, 6);
        bush.setOrigin(sf::Vector2f(r, r));
        bush.setPosition(prop.position);
        bush.setFillColor(C(prop.color));
        window.draw(bush);
    }
    else if (prop.type == PropType::DREAM_FLOWER) {
        float petal_r = tile_size * 0.13f;
        float petal_dist = tile_size * 0.15f;
        for (int i = 0; i < 4; ++i) {
            float angle = i * 3.14159265f * 0.5f;
            sf::CircleShape petal(petal_r);
            petal.setOrigin(sf::Vector2f(petal_r, petal_r));
            petal.setPosition(sf::Vector2f(
                prop.position.x + std::cos(angle) * petal_dist,
                prop.position.y + std::sin(angle) * petal_dist));
            petal.setFillColor(C(sf::Color(230, 80, 255)));
            petal.setOutlineColor(C(sf::Color(120, 30, 150)));
            petal.setOutlineThickness(1.0f);
            window.draw(petal);
        }
        float center_r = tile_size * 0.09f;
        sf::CircleShape center(center_r);
        center.setOrigin(sf::Vector2f(center_r, center_r));
        center.setPosition(prop.position);
        center.setFillColor(C(sf::Color(255, 220, 255)));
        window.draw(center);
        return;
    }
    else if (prop.type == PropType::FLOWER) {
        float r = tile_size * 0.1f;
        flower.setRadius(r);
        flower.setOrigin(sf::Vector2f(r, r));
        flower.setPosition(prop.position);
        flower.setFillColor(C(prop.color));
        window.draw(flower);
    }
    else if (prop.type == PropType::STONE || prop.type == PropType::LARGE_ROCK) {
        float r = (prop.type == PropType::STONE) ? tile_size * 0.25f : tile_size * 0.35f;
        sf::CircleShape rock(r, 7);
        rock.setOrigin(sf::Vector2f(r, r));
        rock.setPosition(prop.position);
        rock.setFillColor(C(prop.color));
        window.draw(rock);
    }
    else if (prop.type == PropType::HOUSE) {
        float base_w = tile_size * config::PROP_HOUSE_WIDTH_TILES;
        float base_h = tile_size * config::PROP_HOUSE_HEIGHT_TILES;
        float roof_h = base_h * 0.5f;
        
        sf::RectangleShape body(sf::Vector2f(base_w, base_h));
        body.setFillColor(C(sf::Color(139, 90, 43)));
        body.setOutlineColor(C(sf::Color(60, 40, 20)));
        body.setOutlineThickness(2.0f);
        body.setOrigin(sf::Vector2f(base_w / 2.0f, base_h));
        body.setPosition(prop.position);
        window.draw(body);
        
        sf::ConvexShape roof;
        roof.setPointCount(3);
        roof.setPoint(0, sf::Vector2f(-base_w * 0.7f, 0.0f));
        roof.setPoint(1, sf::Vector2f( base_w * 0.7f, 0.0f));
        roof.setPoint(2, sf::Vector2f(0.0f, -roof_h));
        roof.setFillColor(C(sf::Color(180, 60, 40)));
        roof.setOutlineColor(C(sf::Color(100, 30, 20)));
        roof.setOutlineThickness(2.0f);
        roof.setPosition(sf::Vector2f(prop.position.x, prop.position.y - base_h));
        window.draw(roof);
        
        sf::RectangleShape door(sf::Vector2f(base_w * 0.25f, base_h * 0.45f));
        door.setFillColor(C(sf::Color(60, 40, 20)));
        door.setOrigin(sf::Vector2f(base_w * 0.125f, base_h * 0.45f));
        door.setPosition(prop.position);
        window.draw(door);
    }
    else if (prop.type == PropType::ALTAR) {
        float w = tile_size * config::PROP_ALTAR_WIDTH_TILES;
        float h = tile_size * config::PROP_ALTAR_HEIGHT_TILES;
        
        sf::RectangleShape base(sf::Vector2f(w, h * 0.7f));
        base.setFillColor(C(sf::Color(90, 90, 110)));
        base.setOutlineColor(C(sf::Color(50, 50, 70)));
        base.setOutlineThickness(2.0f);
        base.setOrigin(sf::Vector2f(w / 2.0f, h * 0.7f));
        base.setPosition(prop.position);
        window.draw(base);
        
        sf::RectangleShape top(sf::Vector2f(w * 0.9f, h * 0.3f));
        top.setFillColor(C(sf::Color(140, 140, 160)));
        top.setOutlineColor(C(sf::Color(70, 70, 90)));
        top.setOutlineThickness(2.0f);
        top.setOrigin(sf::Vector2f(w * 0.45f, h * 0.3f));
        top.setPosition(sf::Vector2f(prop.position.x, prop.position.y - h * 0.7f));
        window.draw(top);
        
        sf::CircleShape glow(tile_size * 0.12f);
        glow.setOrigin(sf::Vector2f(tile_size * 0.12f, tile_size * 0.12f));
        glow.setPosition(sf::Vector2f(prop.position.x, prop.position.y - h * 0.7f - h * 0.15f));
        glow.setFillColor(prop.state == PropState::GONE
            ? C(sf::Color(230, 160, 255, 230))
            : C(sf::Color(180, 100, 255, 180)));
        window.draw(glow);
    }
    else if (prop.type == PropType::DREAM_PORTAL) {
        float w = tile_size * config::PROP_PORTAL_WIDTH_TILES;
        float h = tile_size * config::PROP_PORTAL_HEIGHT_TILES;
        float pillar_w = w * 0.15f;
        
        sf::Color surface_color = altar_active ? sf::Color(180, 220, 255, 240) : sf::Color(40, 20, 60, 200);
        sf::Color outline_color = altar_active ? sf::Color(220, 240, 255) : sf::Color(100, 60, 140);
        sf::Color pillar_color  = altar_active ? sf::Color(120, 100, 180) : sf::Color(70, 50, 90);
        
        sf::RectangleShape surface(sf::Vector2f(w - pillar_w * 2.0f, h - pillar_w));
        surface.setFillColor(C(surface_color));
        surface.setOutlineColor(C(outline_color));
        surface.setOutlineThickness(altar_active ? 3.0f : 2.0f);
        surface.setOrigin(sf::Vector2f((w - pillar_w * 2.0f) / 2.0f, h - pillar_w));
        surface.setPosition(sf::Vector2f(prop.position.x, prop.position.y - pillar_w));
        window.draw(surface);
        
        sf::RectangleShape left_pillar(sf::Vector2f(pillar_w, h));
        left_pillar.setFillColor(C(pillar_color));
        left_pillar.setOutlineColor(C(outline_color));
        left_pillar.setOutlineThickness(2.0f);
        left_pillar.setOrigin(sf::Vector2f(pillar_w, h));
        left_pillar.setPosition(sf::Vector2f(prop.position.x - w / 2.0f, prop.position.y));
        window.draw(left_pillar);
        
        sf::RectangleShape right_pillar(sf::Vector2f(pillar_w, h));
        right_pillar.setFillColor(C(pillar_color));
        right_pillar.setOutlineColor(C(outline_color));
        right_pillar.setOutlineThickness(2.0f);
        right_pillar.setOrigin(sf::Vector2f(0, h));
        right_pillar.setPosition(sf::Vector2f(prop.position.x + w / 2.0f, prop.position.y));
        window.draw(right_pillar);
        
        sf::ConvexShape lintel;
        lintel.setPointCount(4);
        lintel.setPoint(0, sf::Vector2f(-w / 2.0f, 0));
        lintel.setPoint(1, sf::Vector2f( w / 2.0f, 0));
        lintel.setPoint(2, sf::Vector2f( w / 2.0f * 0.7f, -pillar_w * 2.0f));
        lintel.setPoint(3, sf::Vector2f(-w / 2.0f * 0.7f, -pillar_w * 2.0f));
        lintel.setFillColor(C(pillar_color));
        lintel.setOutlineColor(C(outline_color));
        lintel.setOutlineThickness(2.0f);
        lintel.setPosition(sf::Vector2f(prop.position.x, prop.position.y - h + pillar_w));
        window.draw(lintel);
    }
    else if (prop.type == PropType::ELDER) {
        float body_w = tile_size * 0.8f;
        float body_h = tile_size * 1.2f;
        
        sf::ConvexShape robe;
        robe.setPointCount(3);
        robe.setPoint(0, sf::Vector2f(-body_w / 2.0f, 0));
        robe.setPoint(1, sf::Vector2f( body_w / 2.0f, 0));
        robe.setPoint(2, sf::Vector2f(0, -body_h));
        robe.setFillColor(C(sf::Color(110, 80, 140)));
        robe.setOutlineColor(C(sf::Color(50, 30, 70)));
        robe.setOutlineThickness(2.0f);
        robe.setPosition(prop.position);
        window.draw(robe);
        
        float head_r = tile_size * 0.25f;
        sf::CircleShape head(head_r);
        head.setOrigin(sf::Vector2f(head_r, head_r));
        head.setPosition(sf::Vector2f(prop.position.x, prop.position.y - body_h - head_r * 0.6f));
        head.setFillColor(C(sf::Color(200, 180, 140)));
        head.setOutlineColor(C(sf::Color(80, 60, 40)));
        head.setOutlineThickness(2.0f);
        window.draw(head);
        
        sf::RectangleShape staff(sf::Vector2f(3.0f, body_h * 1.1f));
        staff.setOrigin(sf::Vector2f(1.5f, body_h * 1.1f));
        staff.setPosition(sf::Vector2f(prop.position.x + body_w * 0.4f, prop.position.y));
        staff.setFillColor(C(sf::Color(100, 70, 40)));
        window.draw(staff);
        
        sf::CircleShape glow(head_r * 1.8f);
        glow.setOrigin(sf::Vector2f(head_r * 1.8f, head_r * 1.8f));
        glow.setPosition(sf::Vector2f(prop.position.x, prop.position.y - body_h - head_r * 0.6f));
        glow.setFillColor(C(sf::Color(255, 240, 180, 60)));
        window.draw(glow);
    }
    else if (prop.type == PropType::TEMPLE_LOCK) {
        float w = tile_size * 1.0f;
        float h = tile_size * 1.5f;
        
        sf::RectangleShape body(sf::Vector2f(w, h));
        body.setOrigin(sf::Vector2f(w / 2.0f, h));
        body.setPosition(prop.position);
        body.setFillColor(C(sf::Color(60, 60, 80)));
        body.setOutlineColor(C(sf::Color(30, 30, 50)));
        body.setOutlineThickness(2.0f);
        window.draw(body);
        
        float slot_r = tile_size * 0.15f;
        sf::CircleShape slot(slot_r);
        slot.setOrigin(sf::Vector2f(slot_r, slot_r));
        slot.setPosition(sf::Vector2f(prop.position.x, prop.position.y - h * 0.5f));
        slot.setFillColor(C(sf::Color(20, 10, 40)));
        slot.setOutlineColor(C(sf::Color(120, 80, 200)));
        slot.setOutlineThickness(2.0f);
        window.draw(slot);
    }
    else if (prop.type == PropType::PILA) {
        float w = tile_size * 1.2f;
        float h = tile_size * 0.9f;
        
        sf::RectangleShape bowl(sf::Vector2f(w, h * 0.6f));
        bowl.setOrigin(sf::Vector2f(w / 2.0f, h * 0.6f));
        bowl.setPosition(prop.position);
        bowl.setFillColor(C(sf::Color(120, 120, 140)));
        bowl.setOutlineColor(C(sf::Color(60, 60, 80)));
        bowl.setOutlineThickness(2.0f);
        window.draw(bowl);
        
        sf::RectangleShape water(sf::Vector2f(w * 0.85f, h * 0.2f));
        water.setOrigin(sf::Vector2f(w * 0.425f, h * 0.1f));
        water.setPosition(sf::Vector2f(prop.position.x, prop.position.y - h * 0.6f + h * 0.1f));
        water.setFillColor(C(sf::Color(100, 150, 200, 200)));
        window.draw(water);
        
        if (prop.state != PropState::AVAILABLE) {
            float gem_r = tile_size * 0.2f;
            sf::CircleShape gem(gem_r);
            gem.setOrigin(sf::Vector2f(gem_r, gem_r));
            gem.setPosition(sf::Vector2f(prop.position.x, prop.position.y - h * 0.5f));
            
            sf::Color gem_colors[3] = {
                sf::Color(220, 60, 60),
                sf::Color(60, 200, 60),
                sf::Color(60, 60, 220),
            };
            int ci = prop.gem_color;
            if (ci < 0 || ci > 2) ci = 0;
            sf::Color base = gem_colors[ci];
            if (prop.state == PropState::DEPLETED) {
                gem.setFillColor(C(sf::Color(base.r / 2, base.g / 2, base.b / 2)));
                gem.setOutlineColor(C(sf::Color(base.r / 3, base.g / 3, base.b / 3)));
            } else {
                gem.setFillColor(C(base));
                gem.setOutlineColor(C(sf::Color::White));
            }
            gem.setOutlineThickness(2.0f);
            window.draw(gem);
        }
    }
    else if (prop.type == PropType::TEMPLE_WALL) {
        float w = tile_size;
        float h = tile_size;
        sf::RectangleShape wall(sf::Vector2f(w, h));
        wall.setOrigin(sf::Vector2f(w / 2.0f, h));
        wall.setPosition(prop.position);
        wall.setFillColor(C(sf::Color(90, 90, 110)));
        wall.setOutlineColor(C(sf::Color(50, 50, 70)));
        wall.setOutlineThickness(2.0f);
        window.draw(wall);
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


