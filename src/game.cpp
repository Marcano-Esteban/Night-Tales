#include "../include/game.hpp"
#include "../include/utilyties.hpp"
#include "../include/config.hpp"
#include <cmath>
#include <ctime>
#include <iostream>

// Altura visual aproximada de una prop (para detectar si cubre al jugador)
static float prop_visual_height(PropType type, float tile_size) 
{
    switch (type) {
        case PropType::TREE:
        case PropType::MANGO_TREE:
        case PropType::LIANA_TREE:  return tile_size * 3.5f;
        case PropType::HOUSE:       return tile_size * 4.0f;
        case PropType::DREAM_PORTAL:return tile_size * 3.0f;
        case PropType::ELDER:       return tile_size * 2.5f;
        case PropType::ALTAR:       return tile_size * 2.0f;
        case PropType::TEMPLE_LOCK: return tile_size * 2.0f;
        case PropType::TEMPLE_WALL: return tile_size * 1.5f;
        case PropType::PILA:        return tile_size * 1.5f;
        case PropType::BERRY_BUSH:  return tile_size * 1.0f;
        case PropType::LARGE_ROCK:  return tile_size * 1.0f;
        case PropType::STONE:       return tile_size * 0.5f;
        case PropType::FLOWER:
        case PropType::DREAM_FLOWER:return tile_size * 0.3f;
        default:                    return 0.0f;
    }
}

// ¿La prop se dibuja encima del jugador y lo cubre visualmente?
static bool prop_covers_player(const Prop& prop, sf::Vector2f player_pos, float tile_size) 
{
    if (prop.position.y <= player_pos.y) return false;   // prop detrás del jugador, no cubre
    float dy = prop.position.y - player_pos.y;
    float dx = std::abs(prop.position.x - player_pos.x);
    float vh = prop_visual_height(prop.type, tile_size);
    if (vh <= 0.0f || dy > vh) return false;
    float vw = tile_size * 1.5f;
    if (dx > vw * 0.5f + 20.0f) return false;
    return true;
}

Game::Game() 
{
    fade_rect.setSize(sf::Vector2f(config::WINDOW_WIDTH, config::WINDOW_HEIGHT));
    fade_rect.setFillColor(sf::Color(0, 0, 0, 0));

    // Mensajes rotativos de "demasiado agotado"
    tired_messages.append("Estoy demasiado agotado... no puedo cruzar ahora.");
    tired_messages.append("Mi mente no aguanta otro salto. Necesito descansar.");
    tired_messages.append("Si cruzo ahora, mi alma se dispersara.");
    tired_messages.append("El vacio... no, aun no. Necesito recuperarme.");
    tired_messages.append("Necesito comer algo primero. No aguanto el esfuerzo.");
    tired_messages.append("Mi cabeza da vueltas. Cruzar seria una sentencia.");
    tired_messages.append("La cadena se balancea... y yo apenas puedo mantenerme en pie.");

    flower_rng.seed(42);
}

void Game::init(sf::Font& f) 
{
    font = &f;
    info_text = create_info_text(f, "");
    
    sprites.load_folder("assets/sheets/");
    
    if (!minimap_texture.resize(sf::Vector2u(config::MINIMAP_WIDTH, config::MINIMAP_HEIGHT))) 
    {
        std::cerr << "[Game] Error al crear la textura del minimapa" << std::endl;
    }
    minimap_texture.setSmooth(false);

    minimap_sprite.emplace(minimap_texture.getTexture());  // Inicializar optional
    minimap_sprite->setPosition(sf::Vector2f(config::WINDOW_WIDTH - config::MINIMAP_WIDTH, 0));
}

void Game::attach_sheets_to_world() 
{
    PropSheets prop_sheets;
    prop_sheets.trees_normal = sprites.get("trees_normal");
    prop_sheets.trees_mango  = sprites.get("trees_mango");
    prop_sheets.bushes       = sprites.get("bushes");
    prop_sheets.rocks        = sprites.get("rocks");
    
    SpriteSheet* grass = sprites.get("tileset");
    
    for (auto* isla : world.get_all_islands()) 
    {
        if (grass) isla->terrain.set_grass_sheet(grass);
        isla->terrain.set_prop_sheets(prop_sheets);
    }
}

void Game::setup_player(sf::Vector2f spawn) 
{
    players.clear();
    
    std::string sheet_name = (current_character == CharacterType::MANGA) ? "manga" : "kaiser";
    SpriteSheet* char_sheet = sprites.get(sheet_name);
    if (!char_sheet) 
    {
        std::cerr << "[Game] No se encontró sheet del personaje: " << sheet_name << "\n";
    }
    
    players.append(player(spawn.x, spawn.y, current_character, char_sheet));
}

void Game::start_new_game(const NewGameParams& params) 
{
    current_island = nullptr;
    current_world_name = params.world_name;
    player_name = params.player_name;
    current_seed = params.seed;
    current_layout = params.layout;
    current_connection = params.connection;
    current_character = params.character;
    current_difficulty = params.difficulty;
    current_story_enabled = params.story_enabled;

    world.create_world(params.seed, params.layout, params.connection);
    
    backpack.clear();
    hub_tab = 0;
    selected_hub_slot = 0;

    attach_sheets_to_world();
    
    current_island = world.get_current_island();
    current_island->explorada = true;
    
    sf::Vector2f spawn = current_island->terrain.find_spawn_point(config::TILE_SIZE);
    setup_player(spawn);
    
    camera.setSize(sf::Vector2f(config::WINDOW_WIDTH, config::WINDOW_HEIGHT));
    camera.setCenter(get_player_position()); 
    time_of_day = 0.25f;
    playtime = 0.0f;
    is_transitioning = false;
    show_big_map = false;

    const auto& diff = get_difficulty_config(current_difficulty);
    current_lives = diff.lives;
    death_phase = DeathPhase::NONE;
    death_timer = 0.0f;
    
    if (player* p = get_primary_player()) 
    {
        p->set_stat_multipliers(diff.hunger_mult, diff.sanity_mult);
    }

    flower_rng.seed(params.seed);
    eco_introduced = false;
    pending_eco_dialog = false;
    seed_dream_flowers();
    inject_flowers_into_current_island();

    temples_unlocked = false;
    portal_dialogue_seen = false;
}

void Game::load_from_save(const GameSaveData& data) 
{
    current_island = nullptr;
    current_world_name = data.world_name;
    current_seed = data.seed;
    current_layout = (LayoutStyle)data.layout_style;
    current_connection = (ConnectionStyle)data.connection_style;
    current_character = (CharacterType)data.character_type;
    player_name = data.player_name;                       
    current_difficulty = (Difficulty)data.difficulty;   
    current_story_enabled = data.story_enabled; 
    
    world.create_world(data.seed, current_layout, current_connection);

    backpack.clear();
    hub_tab = 0;
    selected_hub_slot = 0;
    
    // Helper: asignar sheets
    attach_sheets_to_world();
    
    // Aplicar deltas a las islas
    for (const auto& isla_save : data.islands) 
    {
        for (auto* isla : world.get_all_islands()) 
        {
            if (isla->id == isla_save.id) 
            {
                isla->explorada = isla_save.explorada;
                isla->prop_deltas = isla_save.deltas;
                isla->boss_defeated = isla_save.boss_defeated; 

                // Restaurar portales activos
                for (const auto& ps : isla_save.portals) 
                {
                    for (auto& conn : isla->vecinas) 
                    {
                        if (conn.destino->id == ps.destino_id) 
                        {
                            conn.portal_active = ps.active;
                            conn.portal_expires_at = ps.expires_at;                            
                            break;
                        }
                    }
                }
                
                break;
            }
        }
    }
    
    // Viajar a la isla guardada
    Island* target = nullptr;
    for (auto* isla : world.get_all_islands()) 
    {
        if (isla->id == data.current_island_id) 
        {
            target = isla;
            break;
        }
    }
    if (!target) target = world.get_current_island();
    
    world.travel_to(target);
    current_island = target;
    current_island->explorada = true;
    
    // Helper: crear jugador
    setup_player(data.player_position);
    if (player* p = get_primary_player()) 
    {
        p->get_inventory().clear();
        for (int i = 0; i < data.player_inventory.size(); ++i) 
        {
            const auto& s = data.player_inventory[i];
            if (!s.is_empty()) 
            {
                p->get_inventory().set_slot(i, s.type, s.quantity);
            }                                
        }
        
        if (data.player_health >= 0.0f && data.player_hunger >= 0.0f && data.player_sanity >= 0.0f) 
        {
            p->set_stats(data.player_health, data.player_hunger, data.player_sanity);
        }

        // ============ RESTAURAR BACKPACK DESDE SAVE (v1.4.0+) ============
        if (data.backpack_has_pickaxe) backpack.equip_tool(ItemType::STONE_PICKAXE);
        if (data.backpack_has_knife)   backpack.equip_tool(ItemType::STONE_KNIFE);
        if (data.backpack_has_spear)   backpack.equip_tool(ItemType::STONE_SPEAR);
        for (int i = 0; i < data.backpack_gems_red;   ++i) backpack.add_purified_gem(0);
        for (int i = 0; i < data.backpack_gems_green; ++i) backpack.add_purified_gem(1);
        for (int i = 0; i < data.backpack_gems_blue;  ++i) backpack.add_purified_gem(2);
        for (int i = 0; i < data.backpack_free_slots.size(); ++i) 
        {
            const auto& s = data.backpack_free_slots[i];
            if (!s.is_empty()) backpack.set_free_slot(i, s.type, s.quantity);
        }

        // ============ MIGRACIÓN DE SAVES v1.3.1 ============
        // (tools y gemas estaban en el inventario principal antes)
        if (!backpack.has_tool(ItemType::STONE_PICKAXE) && p->get_inventory().count_item(ItemType::STONE_PICKAXE) > 0) 
        {
            p->get_inventory().remove_item(ItemType::STONE_PICKAXE, 1);
            backpack.equip_tool(ItemType::STONE_PICKAXE);
        }
        if (!backpack.has_tool(ItemType::STONE_KNIFE) && p->get_inventory().count_item(ItemType::STONE_KNIFE) > 0) 
        {
            p->get_inventory().remove_item(ItemType::STONE_KNIFE, 1);
            backpack.equip_tool(ItemType::STONE_KNIFE);
        }
        if (!backpack.has_tool(ItemType::STONE_SPEAR) && p->get_inventory().count_item(ItemType::STONE_SPEAR) > 0) 
        {
            p->get_inventory().remove_item(ItemType::STONE_SPEAR, 1);
            backpack.equip_tool(ItemType::STONE_SPEAR);
        }
        int gem_count = p->get_inventory().count_item(ItemType::PURIFIED_SOUL_GEM);
        for (int i = 0; i < gem_count; ++i) 
        {
            int color = (i < 3) ? i : 2;   // round-robin: rojo, verde, azul, azul...
            if (backpack.add_purified_gem(color)) 
            {
                p->get_inventory().remove_item(ItemType::PURIFIED_SOUL_GEM, 1);
            }
        }
    }
   
    camera.setSize(sf::Vector2f(config::WINDOW_WIDTH, config::WINDOW_HEIGHT));
    camera.setCenter(get_player_position());
    time_of_day = data.time_of_day;
    playtime = data.playtime_seconds;
    is_transitioning = false;
    show_big_map = false;

    const auto& diff = get_difficulty_config(current_difficulty);
    current_lives = data.current_lives;
    death_phase = (current_lives <= 0) ? DeathPhase::GAME_OVER : DeathPhase::NONE;
    death_timer = 0.0f;
    
    if (player* p = get_primary_player()) 
    {
        p->set_stat_multipliers(diff.hunger_mult, diff.sanity_mult);
    }

    flower_rng.seed(data.seed);
    eco_introduced = data.eco_introduced;
    pending_eco_dialog = false;
    
    // Restaurar flores del save (o sembrar si save viejo no las tiene)
    dream_flowers.clear();
    for (const auto& f : data.dream_flowers) 
    {
        DreamFlowerState state;
        state.island_id = f.island_id;
        state.position = sf::Vector2f(f.pos_x, f.pos_y);
        state.collected = f.collected;
        state.respawn_at_playtime = f.respawn_at;
        dream_flowers.append(state);
    }

    if (dream_flowers.is_empty()) 
    {
        seed_dream_flowers();
    }
    inject_flowers_into_current_island();

    temples_unlocked = data.temples_unlocked;
    portal_dialogue_seen = data.portal_dialogue_seen;
}

GameSaveData Game::get_save_data() const 
{
    GameSaveData data;
    data.world_name = current_world_name;
    data.player_name = player_name;
    data.seed = current_seed;
    data.layout_style = (int)current_layout;
    data.connection_style = (int)current_connection;   
    data.current_island_id = world.get_current_id();
    data.time_of_day = time_of_day;
    data.playtime_seconds = playtime;
    data.last_played = std::time(nullptr);
    data.player_position = get_player_position();   
    data.character_type = (int)current_character;
    data.difficulty = (int)current_difficulty;  
    data.current_lives = current_lives;
    data.story_enabled = current_story_enabled;
    data.eco_introduced = eco_introduced;
    data.temples_unlocked = temples_unlocked;
    data.portal_dialogue_seen = portal_dialogue_seen;

    data.backpack_has_pickaxe = backpack.has_tool(ItemType::STONE_PICKAXE);
    data.backpack_has_knife = backpack.has_tool(ItemType::STONE_KNIFE);
    data.backpack_has_spear = backpack.has_tool(ItemType::STONE_SPEAR);
    data.backpack_gems_red = backpack.get_gem_count(0);
    data.backpack_gems_green = backpack.get_gem_count(1);
    data.backpack_gems_blue = backpack.get_gem_count(2);
    for (const auto& s : backpack.get_free_slots()) 
    {
        data.backpack_free_slots.append(s);
    }

    for (const auto& f : dream_flowers) 
    {
        DreamFlowerSave fs;
        fs.island_id = f.island_id;
        fs.pos_x = f.position.x;
        fs.pos_y = f.position.y;
        fs.collected = f.collected;
        fs.respawn_at = f.respawn_at_playtime;
        data.dream_flowers.append(fs);
    }

    // Stats actuales del jugador
    if (const player* p = get_primary_player()) 
    {
        const auto& stats = p->get_stats();
        data.player_health = stats.health;  
        data.player_hunger = stats.hunger; 
        data.player_sanity = stats.sanity;
    }
    
    for (auto* isla : world.get_all_islands()) 
    {
        IslandSaveData isl;
        isl.id = isla->id;
        isl.explorada = isla->explorada;
        isl.boss_defeated = isla->boss_defeated;

        // Si la isla está cargada, extraer deltas de props actuales
        if (isla->is_loaded) 
        {
            for (int i = 0; i < isla->props.size(); ++i) 
            {
                if (isla->props[i].state != PropState::AVAILABLE) 
                {
                    PropDelta d;
                    d.prop_index = i;
                    d.state = isla->props[i].state;
                    d.respawn_at_playtime = isla->props[i].respawn_at_playtime;
                    isl.deltas.append(d);
                }
            }
        } 
        else 
        {
            isl.deltas = isla->prop_deltas;
        }

        // ... deltas ...
        for (const auto& conn : isla->vecinas) 
        {
            if (conn.portal_active) 
            {
                PortalSave ps;
                ps.destino_id = conn.destino->id;
                ps.active = true;
                ps.expires_at = conn.portal_expires_at;
                isl.portals.append(ps);
            }
        }
        data.islands.append(isl);
    }


    if (const player* p = get_primary_player()) 
    {
        const auto& slots = p->get_inventory().get_slots();
        for (int i = 0; i < slots.size(); ++i) 
        { 
            data.player_inventory.append(slots[i]);
        }
    }
    return data;
}

void Game::update(float dt) 
{
    const player* p = get_primary_player();
    if (!p) return; 
    if (thought_timer > 0.0f) thought_timer -= dt;
    if (eco_cooldown > 0.0f) eco_cooldown -= dt; 

    if (death_phase != DeathPhase::NONE) 
    {
        death_timer += dt;
        return;   // mundo congelado
    }

    if (victory_phase)  
    {
        victory_timer += dt;
        return;
    }

    if (dialog_open) return; 
    
    if (is_transitioning) 
    {
        transition_timer += dt;
        if (transition_timer < 1.0f) 
        {
            fade_rect.setFillColor(sf::Color(0, 0, 0, (std::uint8_t)(255 * transition_timer)));
        } 
        else if (transition_timer < 2.0f) 
        {
            if (target_island != current_island) 
            {
                fade_rect.setFillColor(sf::Color(0, 0, 0, 255));
                world.travel_to(target_island);
                current_island = target_island;
                inject_flowers_into_current_island();
                if (player* p = get_primary_player()) p->set_position(target_spawn);  
                camera.setCenter(get_player_position()); 

            }
        } 
        else if (transition_timer < 3.0f) 
        {
            float fp = (transition_timer - 2.0f) / 1.0f;
            fade_rect.setFillColor(sf::Color(0, 0, 0, (std::uint8_t)(255 * (1.0f - fp))));
        } 
        else 
        {
            is_transitioning = false;
        }
        return;
    }

    if (pending_eco_dialog) 
    {
        pending_eco_dialog = false;
        start_eco_first_dialog();
        return;   // congelamos este frame
    }
    
    playtime += dt;
    time_of_day += dt / day_duration_seconds;
    if (time_of_day > 1.0f) time_of_day -= 1.0f;

    for (auto& conn : current_island->vecinas) 
    {
        if (conn.portal_active && playtime >= conn.portal_expires_at) 
        {
            conn.portal_active = false;
            conn.portal_expires_at = 0.0f;
        }
    }

    update_dream_flowers(); 
    current_island->update_props(playtime, day_duration_seconds);
    
    const auto& creatures = current_island->creature_manager.get_all();
    for (auto& p : players) 
    {
        p.update(dt, playtime, current_island->terrain.get_height_map(), config::TILE_SIZE, current_island->props, creatures);
    }

    if (player* p2 = get_primary_player()) 
    {
        current_island->update_creatures(dt, playtime, *p2, is_night());
    }
    // Detección de muerte
    if (player* p2 = get_primary_player()) 
    {
        if (p2->is_dead() && death_phase == DeathPhase::NONE) 
        {
            current_lives--;
            death_phase = DeathPhase::SHOWING;
            death_timer = 0.0f;
        }
    }
    
    camera.setCenter(get_player_position());   
    camera.setSize(sf::Vector2f(config::WINDOW_WIDTH * zoom, config::WINDOW_HEIGHT * zoom));
}

void Game::draw(sf::RenderWindow& window) 
{
    if (!get_primary_player()) return;
    if (death_phase != DeathPhase::NONE) { draw_death_screen(window); return; }
    if (victory_phase) { draw_victory_screen(window); return; }

    window.setView(camera);
    current_island->terrain.draw(window, config::TILE_SIZE);

    // === Y-sort unificado: props + criaturas + Tori + jugador ===
    struct Drawable {
        enum class Kind { PROP, CREATURE, PLAYER, TORII } kind;
        const Prop* prop = nullptr;
        const Creature* creature = nullptr;
        player* player_ptr = nullptr;
        const Conexion* conexion = nullptr;
        float sort_y = 0.0f;
        unsigned char alpha = 255;
    };
    Designar::DynArray<Drawable> drawables;

    const bool altar_active = is_altar_activated();
    const bool night = is_night();
    const sf::Vector2f player_pos = get_player_position();
    const sf::Vector2f vc = camera.getCenter();
    const sf::Vector2f vs = camera.getSize();
    const float margin = 200.0f;

    // --- Props ---
    for (const auto& prop : current_island->props) {
        if (prop.type == PropType::DREAM_FLOWER && !night) continue;
        if (prop.state == PropState::GONE && prop.type != PropType::PILA && prop.type != PropType::ALTAR) continue;
        if (prop.position.x < vc.x - vs.x / 2.0f - margin) continue;
        if (prop.position.x > vc.x + vs.x / 2.0f + margin) continue;
        if (prop.position.y < vc.y - vs.y / 2.0f - margin) continue;
        if (prop.position.y > vc.y + vs.y / 2.0f + margin) continue;

        Drawable d;
        d.kind = Drawable::Kind::PROP;
        d.prop = &prop;
        d.sort_y = prop.position.y;
        if (prop_covers_player(prop, player_pos, config::TILE_SIZE)) {
            d.alpha = config::PROP_FADE_ALPHA;
        }
        drawables.append(d);
    }

    // --- Criaturas ---
    for (const auto& c : current_island->creature_manager.get_all()) {
        if (c.dead) continue;
        Drawable d;
        d.kind = Drawable::Kind::CREATURE;
        d.creature = &c;
        d.sort_y = c.position.y;
        drawables.append(d);
    }

    // --- Tori (cadenas) ---
    for (const auto& conexion : current_island->vecinas) {
        Drawable d;
        d.kind = Drawable::Kind::TORII;
        d.conexion = &conexion;
        d.sort_y = conexion.position.y;
        drawables.append(d);
    }

    // --- Jugadores ---
    for (auto& p : players) {
        Drawable d;
        d.kind = Drawable::Kind::PLAYER;
        d.player_ptr = &p;
        d.sort_y = p.get_position().y;
        drawables.append(d);
    }

    // --- Ordenar por Y ascendente ---
    std::sort(drawables.begin(), drawables.end(),
              [](const Drawable& a, const Drawable& b) { return a.sort_y < b.sort_y; });

    // --- Dibujar en orden ---
    for (const auto& d : drawables) 
    {
        switch (d.kind) {
            case Drawable::Kind::PROP:
                current_island->terrain.draw_prop(window, *d.prop, config::TILE_SIZE, altar_active, night, d.alpha);                               
                break;
            case Drawable::Kind::CREATURE:
                current_island->creature_manager.draw_one(window, *d.creature);
                break;
            case Drawable::Kind::TORII: 
            {
                const Conexion& conexion = *d.conexion;
                // Círculo de cadena (visual plano en el suelo)
                float chain_vis_r = conexion.radius * config::CHAIN_VISUAL_RADIUS_MULT;
                sf::CircleShape portal(chain_vis_r);
                portal.setOrigin(sf::Vector2f(chain_vis_r, chain_vis_r));
                portal.setPosition(conexion.position);
                std::uint8_t chain_alpha = conexion.portal_active ? 80 : 150;
                portal.setFillColor(sf::Color(160, 32, 240, chain_alpha));
                portal.setOutlineColor(sf::Color::White);
                portal.setOutlineThickness(4.0f);
                window.draw(portal);

                // Tori (arco)
                float tori_w = 100.0f;
                float tori_h = 80.0f;
                float pillar_w = 12.0f;
                sf::Color tori_color = conexion.portal_active
                    ? sf::Color(220, 40, 60)
                    : sf::Color(120, 100, 100, 150);

                sf::RectangleShape left_pillar(sf::Vector2f(pillar_w, tori_h));
                left_pillar.setOrigin(sf::Vector2f(pillar_w / 2.0f, tori_h));
                left_pillar.setPosition(sf::Vector2f(conexion.position.x - tori_w / 2.0f, conexion.position.y));
                left_pillar.setFillColor(tori_color);
                window.draw(left_pillar);

                sf::RectangleShape right_pillar(sf::Vector2f(pillar_w, tori_h));
                right_pillar.setOrigin(sf::Vector2f(pillar_w / 2.0f, tori_h));
                right_pillar.setPosition(sf::Vector2f(conexion.position.x + tori_w / 2.0f, conexion.position.y));
                right_pillar.setFillColor(tori_color);
                window.draw(right_pillar);

                float lintel_w = tori_w + 30.0f;
                float lintel_h = 10.0f;
                sf::RectangleShape lintel(sf::Vector2f(lintel_w, lintel_h));
                lintel.setOrigin(sf::Vector2f(lintel_w / 2.0f, lintel_h / 2.0f));
                lintel.setPosition(sf::Vector2f(conexion.position.x, conexion.position.y - tori_h + lintel_h / 2.0f));
                lintel.setFillColor(tori_color);
                window.draw(lintel);
                break;
            }
            case Drawable::Kind::PLAYER:
                d.player_ptr->draw(window);
                break;
        }
    }

    // === Efectos del jugador (encima del mundo) ===
    if (const player* p = get_primary_player()) {
        if (p->get_attack_anim() > 0.0f) {
            float length = config::PLAYER_ATTACK_RANGE + p->get_radius();
            float thickness = 6.0f;
            float ratio = p->get_attack_anim() / config::ATTACK_ANIM_DURATION;
            std::uint8_t alpha = static_cast<std::uint8_t>(200.0f * ratio);

            sf::Vector2f dir = p->get_attack_direction();
            float angle_rad = std::atan2(dir.y, dir.x);

            sf::RectangleShape line(sf::Vector2f(length, thickness));
            line.setOrigin(sf::Vector2f(0.0f, thickness / 2.0f));
            line.setPosition(p->get_position());
            line.setRotation(sf::radians(angle_rad));
            line.setFillColor(sf::Color(255, 255, 200, alpha));
            line.setOutlineColor(sf::Color(255, 220, 100, alpha));
            line.setOutlineThickness(1.5f);
            window.draw(line);
        }
    }

    // Barra de recolección
    if (const player* p = get_primary_player()) {
        if (p->is_harvesting()) {
            float progress = p->get_harvest_progress();
            float bar_w = 50.0f;
            float bar_h = 6.0f;
            sf::Vector2f pos = p->get_position();

            sf::RectangleShape bg(sf::Vector2f(bar_w, bar_h));
            bg.setPosition(sf::Vector2f(pos.x - bar_w / 2.0f, pos.y - 45.0f));
            bg.setFillColor(sf::Color(0, 0, 0, 200));
            bg.setOutlineColor(sf::Color::White);
            bg.setOutlineThickness(1.0f);
            window.draw(bg);

            sf::RectangleShape fill(sf::Vector2f(bar_w * progress, bar_h));
            fill.setPosition(sf::Vector2f(pos.x - bar_w / 2.0f, pos.y - 45.0f));
            fill.setFillColor(sf::Color(100, 220, 100));
            window.draw(fill);
        }
    }

    draw_day_night_overlay(window);
    draw_debug_overlays(window);

    window.setView(window.getDefaultView());
    if (show_big_map) draw_map(window, true);
    else              draw_map(window, false);
    if (is_transitioning) window.draw(fade_rect);
}

void Game::draw_map(sf::RenderWindow& window, bool fullscreen) 
{
    if (fullscreen) 
    {
        // Para el mapa grande, seguimos con el view normal
        sf::View map_view;
        map_view.setViewport(sf::FloatRect(sf::Vector2f(0.1f, 0.1f), sf::Vector2f(0.8f, 0.8f)));
        
        // Calcular view size dinámico
        float max_extent = config::MINIMAP_MAX_EXTENT_MIN;
        for (auto* isla : world.get_all_islands()) 
        {
            max_extent = std::max(max_extent, std::abs(isla->posicion.x) + 200.0f);
            max_extent = std::max(max_extent, std::abs(isla->posicion.y) + 200.0f);
        }
        map_view.setSize(sf::Vector2f(max_extent * 2.0f, max_extent * 2.0f));
        map_view.setCenter(sf::Vector2f(0, 0));
        window.setView(map_view);
        
        // Fondo
        sf::RectangleShape bg(sf::Vector2f(max_extent * 2.0f, max_extent * 2.0f));
        bg.setPosition(sf::Vector2f(-max_extent, -max_extent));
        bg.setFillColor(sf::Color(0, 0, 0, 200));
        window.draw(bg);
        
        draw_map_content(window);
        window.setView(window.getDefaultView());
    }
    else 
    {
        // Minimapa con RenderTexture
        minimap_texture.clear(sf::Color(0, 0, 0, 200));
        
        // Vista propia para el minimapa
        sf::View minimap_view;
        float max_extent = config::MINIMAP_MAX_EXTENT_MIN;
        for (auto* isla : world.get_all_islands()) 
        {
            max_extent = std::max(max_extent, std::abs(isla->posicion.x) + 200.0f);
            max_extent = std::max(max_extent, std::abs(isla->posicion.y) + 200.0f);
        }
        minimap_view.setSize(sf::Vector2f(max_extent * 2.0f, max_extent * 2.0f));
        minimap_view.setCenter(sf::Vector2f(0, 0));
        minimap_texture.setView(minimap_view);
        
        draw_map_content(minimap_texture);
        minimap_texture.display();
        
        // Dibujar la textura en pantalla
        window.setView(window.getDefaultView());
        window.draw(*minimap_sprite);
        
        // Borde
        sf::RectangleShape border(sf::Vector2f(config::MINIMAP_WIDTH, config::MINIMAP_HEIGHT));
        border.setPosition(sf::Vector2f(config::WINDOW_WIDTH - config::MINIMAP_WIDTH, 0));
        border.setFillColor(sf::Color::Transparent);
        border.setOutlineColor(sf::Color::White);
        border.setOutlineThickness(2.0f);
        window.draw(border);
    }
}

void Game::draw_map_content(sf::RenderTarget& target) 
{
    // Conexiones (sin cambios)
    for (auto* isla : world.get_all_islands()) 
    {
        for (const auto& conexion : isla->vecinas) 
        {
            sf::Vertex linea[] = {
                sf::Vertex{isla->posicion, sf::Color(200, 200, 200, 150)},
                sf::Vertex{conexion.destino->posicion, sf::Color(200, 200, 200, 150)}
            };
            target.draw(linea, 2, sf::PrimitiveType::Lines);
        }
    }
    
    // Islas (con marcadores diferenciados por tipo)
    for (auto* isla : world.get_all_islands()) 
    {
        bool is_central  = (isla->tipo == IslandType::CENTRAL);
        bool is_temple   = (isla->tipo == IslandType::TEMPLE);
        bool is_current  = (isla == current_island);
        bool is_explored = isla->explorada;
        
        float base = isla->radio * config::MINIMAP_ISLAND_MARKER_SIZE;
        
        if (is_current) 
        {
            // Jugador actual: círculo amarillo con outline (prioridad sobre tipo)
            float r = base * 1.2f;
            sf::CircleShape punto(r);
            punto.setOrigin(sf::Vector2f(r, r));
            punto.setPosition(isla->posicion);
            punto.setFillColor(sf::Color::Yellow);
            punto.setOutlineColor(sf::Color(180, 120, 0));
            punto.setOutlineThickness(2.0f);
            target.draw(punto);
        }
        else if (is_central && is_explored) 
        {
            // Aldea (central explorada): cuadrado amarillo
            float s = base * 2.0f;
            sf::RectangleShape square(sf::Vector2f(s, s));
            square.setOrigin(sf::Vector2f(s / 2.0f, s / 2.0f));
            square.setPosition(isla->posicion);
            square.setFillColor(sf::Color(255, 220, 0));
            square.setOutlineColor(sf::Color(180, 150, 0));
            square.setOutlineThickness(2.0f);
            target.draw(square);
        }
        else if (is_temple && is_explored) 
        {
            // Templo (explorado): cuadrado púrpura
            float s = base * 2.0f;
            sf::RectangleShape square(sf::Vector2f(s, s));
            square.setOrigin(sf::Vector2f(s / 2.0f, s / 2.0f));
            square.setPosition(isla->posicion);
            square.setFillColor(sf::Color(180, 80, 220));
            square.setOutlineColor(sf::Color(100, 40, 140));
            square.setOutlineThickness(2.0f);
            target.draw(square);
        }
        else if (is_explored) 
        {
            // Explorada normal: círculo blanco
            sf::CircleShape punto(base);
            punto.setOrigin(sf::Vector2f(base, base));
            punto.setPosition(isla->posicion);
            punto.setFillColor(sf::Color::White);
            target.draw(punto);
        }
        else 
        {
            // No explorada: círculo gris (ligeramente más pequeño)
            float r = base * 0.8f;
            sf::CircleShape punto(r);
            punto.setOrigin(sf::Vector2f(r, r));
            punto.setPosition(isla->posicion);
            punto.setFillColor(sf::Color(100, 100, 100));
            target.draw(punto);
        }
    }
}

void Game::draw_day_night_overlay(sf::RenderWindow& window) 
{
    bool has_night_vision = (current_character == CharacterType::MANGA);
    window.setView(camera); // Usar la misma vista que el mundo
    
    sf::Color overlay_color = sf::Color::Transparent;
    float alpha = 0.0f;
    
    // time_of_day: 0.0 = 6:00 (amanecer), 0.25 = 12:00 (mediodía),
    //              0.5 = 18:00 (atardecer), 0.75 = 0:00 (medianoche)
    // Día: 0.0 - 0.5 (6:00 - 18:00)
    // Noche: 0.5 - 1.0 (18:00 - 6:00)
    
    if (time_of_day >= 0.0f && time_of_day < 0.1f) 
    {
        // Amanecer: naranja → transparente (6:00 - 8:24)
        float t = time_of_day / 0.1f;
        overlay_color = sf::Color(255, 140, 0);
        alpha = 120.0f * (1.0f - t);
    } 
    else if (time_of_day >= 0.1f && time_of_day < 0.4f) 
    {
        // Día: transparente (8:24 - 15:36)
        alpha = 0.0f;
    } 
    else if (time_of_day >= 0.4f && time_of_day < 0.5f) 
    {
        // Atardecer: transparente → naranja (15:36 - 18:00)
        float t = (time_of_day - 0.4f) / 0.1f;
        overlay_color = sf::Color(255, 100, 0);
        alpha = 120.0f * t;
    } 
    else if (time_of_day >= 0.5f && time_of_day < 0.6f) 
    {
        // Noche temprana: naranja → azul oscuro (18:00 - 20:24)
        float t = (time_of_day - 0.5f) / 0.1f;
        overlay_color = sf::Color(
            255 * (1.0f - t),
            100 * (1.0f - t),
            0 + (30 * t)
        );
        alpha = 120.0f + 60.0f * t; // De 120 a 180
    } 
    else if (time_of_day >= 0.6f && time_of_day < 0.9f) 
    {
        // Noche profunda: azul oscuro (20:24 - 3:36)
        overlay_color = sf::Color(0, 0, 30);
        alpha = 180.0f;
    } 
    else 
    {
        // Pre-amanecer: azul oscuro → naranja (3:36 - 6:00)
        float t = (time_of_day - 0.9f) / 0.1f;
        overlay_color = sf::Color(
            0 + (255 * t),
            0 + (140 * t),
            30 + (0 * t)
        );
        alpha = 180.0f * (1.0f - t);
    }
    
    // Visión nocturna: ahora desde 0.5 (18:00) en vez de 0.6 (20:24)
    if (has_night_vision && time_of_day >= config::NIGHT_START) 
    {
        alpha *= 0.25f;  // Reducir al 25%
    }
    overlay_color.a = static_cast<std::uint8_t>(alpha);
    
    // Rectángulo que cubre toda la pantalla (en coordenadas de mundo)
    sf::RectangleShape overlay;
    sf::Vector2f view_size = camera.getSize();
    sf::Vector2f view_center = camera.getCenter();
    overlay.setSize(view_size);
    overlay.setPosition(sf::Vector2f(
        view_center.x - view_size.x / 2.0f,
        view_center.y - view_size.y / 2.0f
    ));
    overlay.setFillColor(overlay_color);
    window.draw(overlay);
}

void Game::draw_debug_overlays(sf::RenderWindow& window) 
{
    if (!config::DEBUG_DRAW_COLLISIONS && !config::DEBUG_DRAW_INTERACTION && !config::DEBUG_DRAW_PLAYER) return;
                                      
    if (!current_island) return;
    
    const player* p = get_primary_player();
    if (!p) return;
    
    const float player_radius = p->get_radius();
    const float margin = config::PROP_INTERACTION_MARGIN;
    
    auto draw_circle_outline = [&window](sf::Vector2f center, float radius, sf::Color color) 
    {
        if (radius <= 0.0f) return;
        sf::CircleShape circle(radius);
        circle.setOrigin(sf::Vector2f(radius, radius));
        circle.setPosition(center);
        circle.setFillColor(sf::Color::Transparent);
        circle.setOutlineColor(color);
        circle.setOutlineThickness(2.0f);
        window.draw(circle);
    };
    
    // --- Props ---
    if (config::DEBUG_DRAW_COLLISIONS || config::DEBUG_DRAW_INTERACTION)   
    {
        for (const auto& prop : current_island->props) 
        {
            if (prop.state == PropState::GONE) continue;
            
            bool is_tree = (prop.type == PropType::TREE || prop.type == PropType::MANGO_TREE ||  prop.type == PropType::LIANA_TREE);

            if (config::DEBUG_DRAW_COLLISIONS) 
            {
                if (is_tree) 
                {
                    sf::Vector2f center = prop.position;
                    center.y -= config::TILE_SIZE * 0.35f;
                    draw_circle_outline(center, player_radius + prop.collision_radius, sf::Color::Red);
                }
                else if (prop.type == PropType::LARGE_ROCK || prop.type == PropType::TEMPLE_WALL) 
                {
                    draw_circle_outline(prop.position, player_radius + prop.collision_radius, sf::Color::Red);
                }
            }
            
            if (config::DEBUG_DRAW_INTERACTION) 
            {
                if (prop_type_to_item(prop.type) == ItemType::NONE) continue;
                if (!is_tree && prop.state != PropState::AVAILABLE) continue;
                draw_circle_outline(prop.position, player_radius + prop.collision_radius + margin, sf::Color::Blue);
            }
        }
        
        // --- Portales (azul) ---
        if (config::DEBUG_DRAW_INTERACTION) 
        {
            for (const auto& conexion : current_island->vecinas) 
            {
                draw_circle_outline(conexion.position, player_radius + conexion.radius + margin, sf::Color::Blue);
            }
        }
    }
    
    // --- Jugador (verde) ---     
    if (config::DEBUG_DRAW_PLAYER) 
    {
        draw_circle_outline(p->get_position(), player_radius, sf::Color::Green);
    }
}

Prop* Game::find_interactable_prop() 
{
    player* p = get_primary_player();
    if (!p || p->is_busy()) return nullptr;

    Prop* best = nullptr;
    float min_dist = 1e9f;
    
    bool altar_active = is_altar_activated();

    for (auto& prop : current_island->props) 
    {
        // Excepción: PILA en GONE sigue siendo interactuable
        if (prop.state == PropState::GONE && prop.type != PropType::PILA && prop.type != PropType::ALTAR) continue;
        if (prop.type == PropType::DREAM_FLOWER && !is_night()) continue; 
        
        bool is_tree   = (prop.type == PropType::TREE ||  prop.type == PropType::MANGO_TREE || prop.type == PropType::LIANA_TREE);       
        bool is_altar  = (prop.type == PropType::ALTAR);
        bool is_portal = (prop.type == PropType::DREAM_PORTAL);
        bool is_elder  = (prop.type == PropType::ELDER); 
        bool is_lock   = (prop.type == PropType::TEMPLE_LOCK);
        bool is_pila   = (prop.type == PropType::PILA);
        
        // Lock: solo interactuable si está cerrada (AVAILABLE)
        if (is_lock && prop.state != PropState::AVAILABLE) continue;
        
        // Filtro original para props normales (excluir los especiales)
        if (!is_tree && !is_altar && !is_portal && !is_elder && !is_lock && !is_pila) 
        {
            if (prop_type_to_item(prop.type) == ItemType::NONE) continue;
            if (prop.state != PropState::AVAILABLE) continue;
        }
        
        // Radio de interacción
        float interaction_radius = p->get_radius() + prop.collision_radius + config::PROP_INTERACTION_MARGIN;
        if (is_portal) 
        {
            interaction_radius = p->get_radius() + config::TILE_SIZE * config::PROP_PORTAL_WIDTH_TILES * 0.5f;
        }
        
        float dx = p->get_position().x - prop.position.x;
        float dy = p->get_position().y - prop.position.y;
        float dist = std::sqrt(dx*dx + dy*dy);
        if (dist < interaction_radius && dist < min_dist) 
        {
            best = &prop;
            min_dist = dist;
        }
    }
    return best;
}

bool Game::find_interactable_portal(Island** out_target, sf::Vector2f* out_spawn, Conexion** out_conn) 
{
    player* p = get_primary_player();
    if (!p || p->is_busy()) return false;

    for (auto& conexion : current_island->vecinas) 
    {
        float dx = p->get_position().x - conexion.position.x;
        float dy = p->get_position().y - conexion.position.y;
        float dist = std::sqrt(dx*dx + dy*dy);
        if (dist < p->get_radius() + conexion.radius) 
        {
            if (out_target) *out_target = conexion.destino;
            if (out_spawn) *out_spawn = conexion.spawn_position;
            if (out_conn) *out_conn = &conexion;
            return true;
        }
    }
    return false;
}

void Game::draw_clock(sf::RenderWindow& window) 
{
    window.setView(window.getDefaultView());
    
    const float clock_radius = 80.0f;
    const sf::Vector2f clock_center((float)config::WINDOW_WIDTH - config::HUD_MARGIN,  
                                    (float)config::WINDOW_HEIGHT - config::HUD_MARGIN);
    
    // Fondo circular
    sf::CircleShape bg(clock_radius);
    bg.setOrigin(sf::Vector2f(clock_radius, clock_radius));
    bg.setPosition(clock_center);
    bg.setFillColor(sf::Color(20, 20, 30, 220));
    bg.setOutlineColor(sf::Color(200, 200, 200, 200));
    bg.setOutlineThickness(3.0f);
    window.draw(bg);
    
    // Marcas de las horas (cada 3h = 8 marcas)
    for (int i = 0; i < 8; ++i) 
    {
        float angle = i * (360.0f / 8.0f) * 3.14159265f / 180.0f - 3.14159265f / 2.0f;
        sf::RectangleShape mark(sf::Vector2f(3.0f, (i % 2 == 0) ? 12.0f : 6.0f));
        mark.setOrigin(sf::Vector2f(1.5f, (i % 2 == 0) ? 12.0f : 6.0f));
        mark.setPosition(clock_center);
        mark.setRotation(sf::radians(angle + 3.14159265f / 2.0f));
        mark.setFillColor(sf::Color(200, 200, 200));
        // Mover la marca hacia el borde
        mark.move(sf::Vector2f(std::cos(angle) * (clock_radius - 12.0f), std::sin(angle) * (clock_radius - 12.0f)));                 
        window.draw(mark);
    }
    
    // Manecilla (apunta al "sol" en el cielo)
    // 0.0 = amanecer (izq), 0.25 = mediodía (arriba), 0.5 = atardecer (der), 0.75 = medianoche (abajo)
    float angle_rad = 3.14159265f + time_of_day * 2.0f * 3.14159265f;
    sf::RectangleShape hand(sf::Vector2f(clock_radius * 0.7f, 3.0f));
    hand.setOrigin(sf::Vector2f(0.0f, 1.5f));
    hand.setPosition(clock_center);
    hand.setRotation(sf::radians(angle_rad));
    hand.setFillColor(sf::Color(255, 220, 100));
    window.draw(hand);
    
    // Sol o luna en el centro
    sf::CircleShape celestial(12.0f);
    celestial.setOrigin(sf::Vector2f(12.0f, 12.0f));
    celestial.setPosition(clock_center);
    bool is_day = (time_of_day >= 0.05f && time_of_day < 0.55f);
    celestial.setFillColor(is_day ? sf::Color(255, 220, 100) : sf::Color(200, 200, 220));
    window.draw(celestial);
    
    // Texto con hora (HH:MM)
    // Convertir time_of_day (0.0=6:00) a hora del día
    float hour_float = (time_of_day * 24.0f + 6.0f);
    if (hour_float >= 24.0f) hour_float -= 24.0f;
    int hour = (int)hour_float;
    int minute = (int)((hour_float - hour) * 60.0f);
    
    char time_str[16];
    snprintf(time_str, sizeof(time_str), "%02d:%02d", hour, minute);
    
    sf::Text time_text(*font, time_str, 14);
    time_text.setFillColor(sf::Color::White);
    time_text.setOutlineColor(sf::Color::Black);
    time_text.setOutlineThickness(2.0f);
    sf::FloatRect tb = time_text.getLocalBounds();
    time_text.setOrigin(sf::Vector2f(tb.size.x / 2.0f, 0));
    time_text.setPosition(sf::Vector2f(clock_center.x, clock_center.y + clock_radius + 5));
    window.draw(time_text);
    
    // Contador de días
    int day_count = (int)playtime / (int)day_duration_seconds;
    sf::Text day_text(*font, "Dia " + std::to_string(day_count + 1), 12);
    day_text.setFillColor(sf::Color(200, 200, 200));
    day_text.setOutlineColor(sf::Color::Black);
    day_text.setOutlineThickness(2.0f);
    sf::FloatRect db = day_text.getLocalBounds();
    day_text.setOrigin(sf::Vector2f(db.size.x / 2.0f, 0));
    day_text.setPosition(sf::Vector2f(clock_center.x, clock_center.y - clock_radius - 20));
    window.draw(day_text);
}

void Game::draw_stats_hud(sf::RenderWindow& window) 
{
    const player* p = get_primary_player(); 
    if (!p) return;
    const auto& stats = p->get_stats();
    
    auto draw_bar = [&](float y, float fill, float max, sf::Color bg, sf::Color fg) {
        sf::RectangleShape bg_rect(sf::Vector2f(200, 20));
        bg_rect.setPosition(sf::Vector2f(20, y));
        bg_rect.setFillColor(bg);
        bg_rect.setOutlineColor(sf::Color(0, 0, 0, 200));
        bg_rect.setOutlineThickness(1.0f);
        window.draw(bg_rect);
        
        float ratio = (max > 0) ? (fill / max) : 0.0f;
        sf::RectangleShape bar(sf::Vector2f(200 * ratio, 20));
        bar.setPosition(sf::Vector2f(20, y));
        bar.setFillColor(fg);
        window.draw(bar);
        
        // Texto con el valor
        sf::Text label(*font, std::to_string((int)fill) + "/" + std::to_string((int)max), 14);
        label.setFillColor(sf::Color::White);
        label.setOutlineColor(sf::Color::Black);
        label.setOutlineThickness(1.0f);
        label.setPosition(sf::Vector2f(25, y + 2));
        window.draw(label);
    };
    
    draw_bar(20, stats.health, stats.max_health, sf::Color(50, 0, 0), sf::Color(200, 30, 30));
    draw_bar(50, stats.hunger, stats.max_hunger, sf::Color(50, 30, 0), sf::Color(255, 140, 0));
    draw_bar(80, stats.sanity, stats.max_sanity, sf::Color(30, 0, 50), sf::Color(160, 50, 200));
    // Vidas
    const auto& diff = get_difficulty_config(current_difficulty);
    int max_lives = diff.lives;
    std::string lives_text = "Vidas: " + std::to_string(current_lives) + "/" + std::to_string(max_lives);
    sf::Text lives_label(*font, lives_text, 16);
    lives_label.setFillColor(sf::Color::White);
    lives_label.setOutlineColor(sf::Color::Black);
    lives_label.setOutlineThickness(2.0f);
    lives_label.setPosition(sf::Vector2f(20, 110));

    window.draw(lives_label);

    // Después de las 3 barras (vida, hambre, cordura)
    float icon_y = 140.0f;
    float icon_size = 20.0f;
    float icon_spacing = 26.0f;
    float start_x = 20.0f;

    // Tools
    ItemType tool_types[3] = {ItemType::STONE_PICKAXE, ItemType::STONE_KNIFE, ItemType::STONE_SPEAR};
    for (int i = 0; i < 3; ++i) 
    {
        bool has = backpack.has_tool(tool_types[i]);
        sf::CircleShape icon(icon_size / 2.0f);
        icon.setOrigin(sf::Vector2f(icon_size / 2.0f, icon_size / 2.0f));
        icon.setPosition(sf::Vector2f(start_x + i * icon_spacing + icon_size / 2.0f, icon_y + icon_size / 2.0f));
        icon.setFillColor(has ? sf::Color(200, 200, 255) : sf::Color(60, 60, 80));
        icon.setOutlineColor(sf::Color::White);
        icon.setOutlineThickness(1.0f);
        window.draw(icon);
    }

    // Gemas purificadas (color según jefe)
    sf::Color gem_colors[3] = {
        sf::Color(220, 60, 60),    // rojo
        sf::Color(60, 200, 60),    // verde
        sf::Color(60, 60, 220),    // azul
    };
    for (int i = 0; i < 3; ++i) 
    {
        bool has = (backpack.get_gem_count(i) > 0);
        sf::CircleShape icon(icon_size / 2.0f);
        icon.setOrigin(sf::Vector2f(icon_size / 2.0f, icon_size / 2.0f));
        icon.setPosition(sf::Vector2f(start_x + (3 + i) * icon_spacing + icon_size / 2.0f, icon_y + icon_size / 2.0f));
        sf::Color gc = gem_colors[i];
        if (has) icon.setFillColor(gc);
        else     icon.setFillColor(sf::Color(gc.r / 4, gc.g / 4, gc.b / 4));
        icon.setOutlineColor(sf::Color::White);
        icon.setOutlineThickness(1.0f);
        window.draw(icon);
    }
}

void Game::draw_inventory_hud(sf::RenderWindow& window) 
{
    const player* p = get_primary_player();
    if (!p) return;
    const auto& inv = p->get_inventory();
    const auto& slots = inv.get_slots();
    
    const float slot_size = 60.0f;
    const float spacing = 8.0f;
    const int slot_count = slots.size();
    const float total_width = slot_count * slot_size + (slot_count - 1) * spacing;
    const float start_x = (config::WINDOW_WIDTH - total_width) / 2.0f;
    const float y = config::WINDOW_HEIGHT - slot_size - 20.0f;
    
    for (int i = 0; i < slot_count; ++i) 
    {
        // Fondo del slot
        sf::RectangleShape slot_bg(sf::Vector2f(slot_size, slot_size));
        slot_bg.setPosition(sf::Vector2f(start_x + i * (slot_size + spacing), y));
        slot_bg.setFillColor(sf::Color(0, 0, 0, 180));
        slot_bg.setOutlineColor(sf::Color(200, 200, 200));
        slot_bg.setOutlineThickness(2.0f);
        window.draw(slot_bg);
        
        if (slots[i].is_empty()) continue;
        
        // Color por tipo de item
        sf::Color item_color;
        switch (slots[i].type) 
        {
            case ItemType::WOOD_BRANCH: item_color = sf::Color(139, 90, 43); 
                break;
            case ItemType::STONE:       
                item_color = sf::Color(150, 150, 150); 
                break;
            case ItemType::BERRY:       
                item_color = sf::Color(200, 50, 100); 
                break;
            case ItemType::MANGO:       
                item_color = sf::Color(255, 200, 50); 
                break;
            case ItemType::LIANA:        
                item_color = sf::Color(120, 180, 80); 
                break;
            case ItemType::DREAM_FLOWER: 
                item_color = sf::Color(200, 100, 255); 
                break;
            default:                    
                item_color = sf::Color::White; 
                break;
        }
        
        float sx = start_x + i * (slot_size + spacing);
        
        // Icono
        sf::CircleShape icon(slot_size * 0.3f);
        icon.setOrigin(sf::Vector2f(slot_size * 0.3f, slot_size * 0.3f));
        icon.setPosition(sf::Vector2f(sx + slot_size * 0.5f, y + slot_size * 0.4f));
        icon.setFillColor(item_color);
        icon.setOutlineColor(sf::Color::Black);
        icon.setOutlineThickness(1.0f);
        window.draw(icon);
        
        // Cantidad
        sf::Text qty(*font, std::to_string(slots[i].quantity), 16);
        qty.setFillColor(sf::Color::White);
        qty.setOutlineColor(sf::Color::Black);
        qty.setOutlineThickness(2.0f);
        qty.setPosition(sf::Vector2f(sx + slot_size * 0.6f, y + slot_size * 0.55f));
        window.draw(qty);
    }
}

void Game::draw_interaction_prompt(sf::RenderWindow& window) 
{
    const player* p = get_primary_player(); 
    if (!p || p->is_busy() || is_transitioning) return;
    
    Prop* target_prop = find_interactable_prop();
    Island* target_portal = nullptr;
    sf::Vector2f portal_spawn;
    Conexion* portal_conn = nullptr;
    bool has_portal = find_interactable_portal(&target_portal, &portal_spawn, &portal_conn);
    
    if (!target_prop && !has_portal) return;
    
    std::string prompt_text = "[E] ";
    if (target_prop) 
    {
        switch (target_prop->type) 
        {
            case PropType::TREE:
                prompt_text += (target_prop->state == PropState::AVAILABLE) ? "Escalar arbol" : "Escalar (sin ramas)";
                break;
            case PropType::MANGO_TREE:
                prompt_text += (target_prop->state == PropState::AVAILABLE) ? "Escalar mango" : "Escalar (sin frutas)";
                break;
            case PropType::LIANA_TREE:
                prompt_text += (target_prop->state == PropState::AVAILABLE) ? "Escalar lianas" : "Escalar (sin lianas)";
                break;
            case PropType::STONE:
                prompt_text += "Recoger piedra";
                break;
            case PropType::LARGE_ROCK:
                if (current_character == CharacterType::KAISER) prompt_text += "Extraer piedras";
                else if (backpack.has_tool(ItemType::STONE_PICKAXE)) prompt_text += "Extraer piedras";
                else  prompt_text += "Necesitas un pico";
                break;
            case PropType::BERRY_BUSH:
                prompt_text += "Recoger moras";
                break;
            case PropType::DREAM_FLOWER:
                prompt_text += "Recoger flor de sueno";
                break;
            case PropType::ALTAR:
                if (target_prop->state == PropState::GONE) 
                {
                    prompt_text += "Altar activado";
                }
                else if (target_prop->state != PropState::AVAILABLE) 
                {
                    prompt_text += "Altar";
                }
                else if (!portal_dialogue_seen) 
                {
                    prompt_text += "Examinar altar";
                }
                else if (backpack.get_purified_gems() >= 3) 
                {
                    prompt_text += "Colocar 3 gemas";
                } 
                else 
                {
                    prompt_text += "Faltan gemas";
                }
                break;
            case PropType::DREAM_PORTAL:
                if (is_altar_activated()) 
                {
                    prompt_text += "Entrar al portal onirico";
                } 
                else if (!portal_dialogue_seen) 
                {
                    prompt_text += "Examinar portal";
                } 
                else 
                {
                    prompt_text += "El portal sigue sellado";
                }
                break;
            case PropType::ELDER:    
                prompt_text += "Hablar";
                break;
            case PropType::TEMPLE_LOCK:
                if (target_prop->state == PropState::AVAILABLE) 
                {
                    if (!temples_unlocked) 
                    {
                        prompt_text += "Examinar";
                    }
                    else if (p->get_inventory().count_item(ItemType::SOUL_FRAGMENT) >= config::TEMPLE_LOCK_FRAGMENT_COST) 
                    {
                        prompt_text += "Abrir cerradura";
                    }
                    else 
                    {
                        prompt_text += "Necesitas un fragmento de alma";
                    }
                }
                break;
            case PropType::PILA:
                if (target_prop->state == PropState::DEPLETED) 
                {
                    if (p->get_inventory().count_item(ItemType::DREAM_FLOWER) > 0) 
                        prompt_text += "Rociar flor de sueno";
                    else 
                        prompt_text += "Necesitas una flor de sueno";
                }
                else if (target_prop->state == PropState::GONE) 
                {
                    prompt_text += "Tomar gema purificada";
                }
                else 
                {
                    prompt_text += "La pila esta vacia";
                }
                break;
            default:
                prompt_text += "Interactuar";
                break;
        }
    } 
    else if (has_portal) 
    {
        if (portal_conn && portal_conn->portal_active) 
        {
            prompt_text += "Viajar a isla " + std::to_string(target_portal->id) + " (portal)";
        }
        else if (portal_conn && p->get_inventory().count_item(ItemType::SOUL_FRAGMENT) >= config::PORTAL_FRAGMENT_COST) 
        {
            prompt_text += "Activar portal (" + std::to_string(config::PORTAL_FRAGMENT_COST) + " fragmentos)";
        }
        else 
        {
            prompt_text += "Viajar a isla " + std::to_string(target_portal->id);
        }
    }
    
    // Dibujar en el mundo, encima del jugador
    window.setView(camera);
    
    sf::Text prompt(*font, prompt_text, 18);
    prompt.setFillColor(sf::Color::White);
    prompt.setOutlineColor(sf::Color::Black);
    prompt.setOutlineThickness(3.0f);
    
    sf::Vector2f player_pos = p->get_position();
    sf::FloatRect bounds = prompt.getLocalBounds();
    prompt.setOrigin(sf::Vector2f(bounds.size.x / 2.0f, bounds.size.y));
    prompt.setPosition(sf::Vector2f(player_pos.x, player_pos.y - 30.0f));
    window.draw(prompt);
}

void Game::draw_crafting(sf::RenderWindow& window) 
{
    if (!show_crafting) return;
    player* p = get_primary_player();
    if (!p) return;
    
    window.setView(window.getDefaultView());
    
    // Overlay (uno solo)
    sf::RectangleShape overlay(sf::Vector2f(config::WINDOW_WIDTH, config::WINDOW_HEIGHT));
    overlay.setFillColor(sf::Color(0, 0, 0, 200));
    window.draw(overlay);
    
    // Tabs (arriba)
    std::string tab1 = (hub_tab == 0) ? "> [Crafteo]" : "  [Crafteo]";
    std::string tab2 = (hub_tab == 1) ? "> [Inventario]" : "  [Inventario]";
    sf::Text tabs(*font, tab1 + "   " + tab2, 22);
    tabs.setFillColor(sf::Color::White);
    tabs.setPosition(sf::Vector2f(80, 50));
    window.draw(tabs);
    
    if (hub_tab == 0) 
    {
        // ============ TAB CRAFTEO ============
        const auto& inv = p->get_inventory();
        const auto& recipes = crafting.get_recipes();
        float y = 140.0f;
        for (int i = 0; i < recipes.size(); ++i) 
        {
            const auto& r = recipes[i];
            bool can = crafting.can_craft(inv, i);
            
            std::string marker = (i == craft_selected ? "> " : "  ");
            sf::Text name(*font, marker + r.name, 20);
            name.setFillColor(can ? sf::Color::White : sf::Color(150, 150, 150));
            if (i == craft_selected) name.setFillColor(can ? sf::Color::Yellow : sf::Color(200, 100, 100));
            name.setPosition(sf::Vector2f(80, y));
            window.draw(name);
            
            std::string ings;
            for (int k = 0; k < r.ingredients.size(); ++k) 
            {
                const auto& ing = r.ingredients[k];
                int have = inv.count_item(ing.type);
                if (k > 0) ings += "   ";
                ings += std::string(get_item_def(ing.type).name) + " " + std::to_string(have) + "/" + std::to_string(ing.quantity);
            }
            sf::Text ing_text(*font, ings, 14);
            ing_text.setFillColor(sf::Color(200, 200, 200));
            ing_text.setPosition(sf::Vector2f(100, y + 28));
            window.draw(ing_text);
            
            sf::Text desc(*font, r.description, 14);
            desc.setFillColor(sf::Color(160, 160, 160));
            desc.setPosition(sf::Vector2f(100, y + 48));
            window.draw(desc);
            
            y += 90.0f;
        }
    } 
    else 
    {
    // ============ TAB INVENTARIO ============
        const auto& inv_slots = p->get_inventory().get_slots();
        float slot_size = 60.0f;
        float spacing = 8.0f;
        float start_x = 80.0f;
        float label_offset = 22.0f;
        
        sf::Color gem_colors[3] = {
            sf::Color(220, 60, 60),    // rojo
            sf::Color(60, 200, 60),    // verde
            sf::Color(60, 60, 220),    // azul
        };
    
        // ---- FILA 0: INVENTARIO PRINCIPAL ----
        float y_inv = 120.0f;
        {
            sf::Text lbl(*font, "Inventario:", 16);
            lbl.setFillColor(sf::Color(200, 200, 200));
            lbl.setPosition(sf::Vector2f(start_x, y_inv - label_offset));
            window.draw(lbl);
        }
        for (int i = 0; i < inv_slots.size(); ++i) 
        {
            float sx = start_x + i * (slot_size + spacing);
            sf::RectangleShape bg(sf::Vector2f(slot_size, slot_size));
                bg.setPosition(sf::Vector2f(sx, y_inv));
            bg.setFillColor(sf::Color(0, 0, 0, 180));
            bg.setOutlineColor(i == selected_hub_slot ? sf::Color::Yellow : sf::Color(200, 200, 200));
                bg.setOutlineThickness(2.0f);
            window.draw(bg);
        
            if (!inv_slots[i].is_empty()) 
            {
                sf::Color item_color;
                switch (inv_slots[i].type) 
                {
                    case ItemType::WOOD_BRANCH:   item_color = sf::Color(139, 90, 43); break;
                    case ItemType::STONE:         item_color = sf::Color(150, 150, 150); break;
                    case ItemType::BERRY:         item_color = sf::Color(200, 50, 100); break;
                    case ItemType::MANGO:         item_color = sf::Color(255, 200, 50); break;
                    case ItemType::LIANA:         item_color = sf::Color(120, 180, 80); break;
                    case ItemType::DREAM_FLOWER:  item_color = sf::Color(200, 100, 255); break;
                    case ItemType::SOUL_FRAGMENT: item_color = sf::Color(150, 200, 255); break;
                    default:                      item_color = sf::Color::White; break;
                }
                sf::CircleShape icon(slot_size * 0.3f);
                icon.setOrigin(sf::Vector2f(slot_size * 0.3f, slot_size * 0.3f));
                icon.setPosition(sf::Vector2f(sx + slot_size * 0.5f, y_inv + slot_size * 0.4f));
                icon.setFillColor(item_color);
                icon.setOutlineColor(sf::Color::Black);
                icon.setOutlineThickness(1.0f);
                window.draw(icon);
            
                sf::Text qty(*font, std::to_string(inv_slots[i].quantity), 16);
                qty.setFillColor(sf::Color::White);
                qty.setOutlineColor(sf::Color::Black);
                qty.setOutlineThickness(2.0f);
                qty.setPosition(sf::Vector2f(sx + slot_size * 0.6f, y_inv + slot_size * 0.55f));
                window.draw(qty);
            }
        }
    
        // ---- FILA 1: HERRAMIENTAS (FIJA) ----
        float y_tools = 230.0f;
        {
            sf::Text lbl(*font, "Herramientas:", 16);
            lbl.setFillColor(sf::Color(200, 200, 200));
            lbl.setPosition(sf::Vector2f(start_x, y_tools - label_offset));
            window.draw(lbl);
        }
        ItemType tool_types[3] = {ItemType::STONE_PICKAXE, ItemType::STONE_KNIFE, ItemType::STONE_SPEAR};
        const char* tool_names[3] = {"Pico", "Cuch.", "Lanza"};
        for (int i = 0; i < 3; ++i) 
        {
            float sx = start_x + i * (slot_size + spacing);
            sf::RectangleShape bg(sf::Vector2f(slot_size, slot_size));
            bg.setPosition(sf::Vector2f(sx, y_tools));
            bg.setFillColor(sf::Color(20, 20, 40, 180));
            bg.setOutlineColor(sf::Color(100, 100, 150));
            bg.setOutlineThickness(2.0f);
            window.draw(bg);
        
            if (backpack.has_tool(tool_types[i])) 
            {
                sf::CircleShape icon(slot_size * 0.22f);
                icon.setOrigin(sf::Vector2f(slot_size * 0.22f, slot_size * 0.22f));
                icon.setPosition(sf::Vector2f(sx + slot_size * 0.5f, y_tools + slot_size * 0.35f));
                icon.setFillColor(sf::Color(200, 200, 255));
                icon.setOutlineColor(sf::Color::Black);
                icon.setOutlineThickness(1.0f);
                window.draw(icon);
            
                sf::Text nl(*font, tool_names[i], 11);
                nl.setFillColor(sf::Color::White);
                nl.setOutlineColor(sf::Color::Black);
                nl.setOutlineThickness(1.0f);
                sf::FloatRect b = nl.getLocalBounds();
                nl.setOrigin(sf::Vector2f(b.size.x / 2.0f, 0));
                nl.setPosition(sf::Vector2f(sx + slot_size * 0.5f, y_tools + slot_size * 0.65f));
                window.draw(nl);
            }
        }
        
        // ---- FILA 2: GEMAS (FIJA) ----
        float y_gems = 330.0f;
        {
            sf::Text lbl(*font, "Gemas:", 16);
            lbl.setFillColor(sf::Color(200, 200, 200));
            lbl.setPosition(sf::Vector2f(start_x, y_gems - label_offset));
            window.draw(lbl);
        }
        for (int i = 0; i < 3; ++i) 
        {
            float sx = start_x + i * (slot_size + spacing);
            sf::RectangleShape bg(sf::Vector2f(slot_size, slot_size));
            bg.setPosition(sf::Vector2f(sx, y_gems));
            bg.setFillColor(sf::Color(20, 20, 40, 180));
            bg.setOutlineColor(sf::Color(100, 100, 150));
            bg.setOutlineThickness(2.0f);
            window.draw(bg);
        
            if (backpack.get_gem_count(i) > 0) 
            {
                sf::CircleShape icon(slot_size * 0.3f);
                icon.setOrigin(sf::Vector2f(slot_size * 0.3f, slot_size * 0.3f));
                icon.setPosition(sf::Vector2f(sx + slot_size * 0.5f, y_gems + slot_size * 0.4f));
                icon.setFillColor(gem_colors[i]);
                icon.setOutlineColor(sf::Color::White);
                icon.setOutlineThickness(2.0f);
                window.draw(icon);
            }
        }
    
        // ---- FILA 3: MOCHILA LIBRE (SELECCIONABLE) ----
        float y_free = 430.0f;
        {
            sf::Text lbl(*font, "Mochila:", 16);
            lbl.setFillColor(sf::Color(200, 200, 200));
            lbl.setPosition(sf::Vector2f(start_x, y_free - label_offset));
            window.draw(lbl);
        }
        const auto& bp_slots = backpack.get_free_slots();
        for (int i = 0; i < bp_slots.size(); ++i) 
        {
            float sx = start_x + i * (slot_size + spacing);
            sf::RectangleShape bg(sf::Vector2f(slot_size, slot_size));
            bg.setPosition(sf::Vector2f(sx, y_free));
            bg.setFillColor(sf::Color(30, 30, 50, 200));
            bg.setOutlineColor((inv_slots.size() + i) == selected_hub_slot ? sf::Color::Yellow : sf::Color(150, 150, 200));
            bg.setOutlineThickness(2.0f);
            window.draw(bg);
            
            if (!bp_slots[i].is_empty()) 
            {
                sf::Color item_color;
                switch (bp_slots[i].type) 
                {
                    case ItemType::WOOD_BRANCH:   item_color = sf::Color(139, 90, 43); break;
                    case ItemType::STONE:         item_color = sf::Color(150, 150, 150); break;
                    case ItemType::BERRY:         item_color = sf::Color(200, 50, 100); break;
                    case ItemType::MANGO:         item_color = sf::Color(255, 200, 50); break;
                    case ItemType::LIANA:         item_color = sf::Color(120, 180, 80); break;
                    case ItemType::DREAM_FLOWER:  item_color = sf::Color(200, 100, 255); break;
                    case ItemType::SOUL_FRAGMENT: item_color = sf::Color(150, 200, 255); break;
                    default:                      item_color = sf::Color::White; break;
                }
                sf::CircleShape icon(slot_size * 0.3f);
                icon.setOrigin(sf::Vector2f(slot_size * 0.3f, slot_size * 0.3f));
                icon.setPosition(sf::Vector2f(sx + slot_size * 0.5f, y_free + slot_size * 0.4f));
                icon.setFillColor(item_color);
                icon.setOutlineColor(sf::Color::Black);
                icon.setOutlineThickness(1.0f);
                window.draw(icon);
            
                sf::Text qty(*font, std::to_string(bp_slots[i].quantity), 16);
                qty.setFillColor(sf::Color::White);
                qty.setOutlineColor(sf::Color::Black);
                qty.setOutlineThickness(2.0f);
                qty.setPosition(sf::Vector2f(sx + slot_size * 0.6f, y_free + slot_size * 0.55f));
                window.draw(qty);
            }
        }
    }
    
    // Footer
    std::string footer_text = (hub_tab == 0)
        ? "[Tab] cambiar   [C] cerrar   [ENTER] craftear"
        : "[Tab] cambiar   [C] cerrar   [X] eliminar   [T] transferir";
    sf::Text footer(*font, footer_text, 16);
    footer.setFillColor(sf::Color(180, 180, 180));
    footer.setPosition(sf::Vector2f(80, config::WINDOW_HEIGHT - 60.0f));
    window.draw(footer);
}

void Game::continue_after_death() 
{
    if (death_phase != DeathPhase::SHOWING) return;
    
    if (current_lives > 0) 
    {
        // Respawn
        player* p = get_primary_player();
        if (p) 
        {
            const auto& diff = get_difficulty_config(current_difficulty);
            p->respawn(get_respawn_position(), diff.respawn_stat_pct);
            camera.setCenter(p->get_position());
        }
        death_phase = DeathPhase::NONE;
        death_timer = 0.0f;
    } 
    else 
    {
        // Game Over (permanente hasta volver al menú)
        death_phase = DeathPhase::GAME_OVER;
        death_timer = 0.0f;
    }
}

sf::Vector2f Game::get_respawn_position() 
{
    Island* central = world.get_central_island();
    if (!central) return sf::Vector2f(0, 0);
    
    if (current_island != central) 
    {
        world.travel_to(central);
        current_island = central;
        current_island->explorada = true;
        inject_flowers_into_current_island();
    }
    return central->terrain.find_spawn_point(config::TILE_SIZE);
}

void Game::draw_death_screen(sf::RenderWindow& window) 
{
    window.setView(window.getDefaultView());
    
    // Fondo negro con fade in rápido
    float alpha = std::min(255.0f, death_timer * 500.0f);
    sf::RectangleShape overlay(sf::Vector2f(config::WINDOW_WIDTH, config::WINDOW_HEIGHT));
    overlay.setFillColor(sf::Color(0, 0, 0, (std::uint8_t)alpha));
    window.draw(overlay);
    
    if (death_timer < 0.4f) return;
    
    std::string text;
    sf::Color title_color = sf::Color::White;
    
    if (death_phase == DeathPhase::SHOWING) 
    {
        text = "Has caido...\n\n";
        text += "Vidas restantes: " + std::to_string(current_lives) + "\n\n";
        text += "[E] para continuar";
    } 
    else 
    {
        text = "Has sido consumido por la pesadilla...\n\n";
        text += "Fin de la partida\n\n";
        text += "[E] para volver al menu";
        title_color = sf::Color(200, 50, 50);
    }
    
    sf::Text title(*font, text, 28);
    title.setFillColor(title_color);
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(2.0f);
    sf::FloatRect b = title.getLocalBounds();
    title.setOrigin(sf::Vector2f(b.size.x / 2.0f, b.size.y / 2.0f));
    title.setPosition(sf::Vector2f(config::WINDOW_WIDTH / 2.0f, config::WINDOW_HEIGHT / 2.0f));
    window.draw(title);
}

bool Game::is_altar_activated() const 
{
    if (!current_island) return false;
    for (const auto& prop : current_island->props) 
    {
        if (prop.type == PropType::ALTAR && prop.state == PropState::GONE) 
        {
            return true;
        }
    }
    return false;
}

void Game::draw_victory_screen(sf::RenderWindow& window) 
{
    window.setView(window.getDefaultView());
    
    const float W = config::WINDOW_WIDTH;
    const float H = config::WINDOW_HEIGHT;
    const float cx = W / 2.0f;
    const float cy = H / 2.0f;
    
    // ============================================================
    // FASE 0 (0.0 - 1.0s): fade a blanco
    // ============================================================
    if (victory_timer < 1.0f) 
    {
        float t = victory_timer;
        sf::RectangleShape overlay(sf::Vector2f(W, H));
        overlay.setFillColor(sf::Color(255, 255, 255, (std::uint8_t)(255 * t)));
        window.draw(overlay);
        return;
    }
    
    // Fondo blanco desde 1.0s hasta 6.5s
    if (victory_timer < 6.5f) 
    {
        sf::RectangleShape bg(sf::Vector2f(W, H));
        bg.setFillColor(sf::Color(255, 255, 255));
        window.draw(bg);
        
        // ============================================================
        // FASE 1 (1.0 - 2.5s): "La luz te envuelve..."
        // ============================================================
        if (victory_timer < 2.5f) 
        {
            float local_t = victory_timer - 1.0f;
            float alpha = std::min(1.0f, local_t / 0.3f) * std::min(1.0f, (1.5f - local_t) / 0.3f);
            std::uint8_t a = (std::uint8_t)(255 * std::max(0.0f, std::min(1.0f, alpha)));
            
            sf::Text line(*font, "La luz te envuelve...", 26);
            line.setFillColor(sf::Color(80, 80, 100, a));
            sf::FloatRect b = line.getLocalBounds();
            line.setOrigin(sf::Vector2f(b.size.x / 2.0f, b.size.y / 2.0f));
            line.setPosition(sf::Vector2f(cx, cy));
            window.draw(line);
        }
        // ============================================================
        // FASE 2 (2.5 - 4.5s): "{nombre} cerró los ojos..."
        // ============================================================
        else if (victory_timer < 4.5f) 
        {
            float local_t = victory_timer - 2.5f;
            float alpha = std::min(1.0f, local_t / 0.3f) * std::min(1.0f, (2.0f - local_t) / 0.3f);
            std::uint8_t a = (std::uint8_t)(255 * std::max(0.0f, std::min(1.0f, alpha)));
            
            const auto& char_def = get_character_def(current_character);
            std::string msg = std::string(char_def.name) + " cerro los ojos.\nEl sueno se deshacia como arena.";
            
            sf::Text line(*font, msg, 24);
            line.setFillColor(sf::Color(80, 80, 100, a));
            sf::FloatRect b = line.getLocalBounds();
            line.setOrigin(sf::Vector2f(b.size.x / 2.0f, b.size.y / 2.0f));
            line.setPosition(sf::Vector2f(cx, cy));
            window.draw(line);
        }
        // ============================================================
        // FASE 3 (4.5 - 6.5s): "Y entonces, abriste los ojos."
        // ============================================================
        else 
        {
            float local_t = victory_timer - 4.5f;
            float alpha = std::min(1.0f, local_t / 0.3f) * std::min(1.0f, (2.0f - local_t) / 0.3f);
            std::uint8_t a = (std::uint8_t)(255 * std::max(0.0f, std::min(1.0f, alpha)));
            
            sf::Text line(*font, "Y entonces, abriste los ojos.", 26);
            line.setFillColor(sf::Color(80, 80, 100, a));
            sf::FloatRect b = line.getLocalBounds();
            line.setOrigin(sf::Vector2f(b.size.x / 2.0f, b.size.y / 2.0f));
            line.setPosition(sf::Vector2f(cx, cy));
            window.draw(line);
        }
        
        // Hint de skip visible desde 3.0s (después de fase 1 completa)
        if (victory_timer >= 3.0f) 
        {
            sf::Text hint(*font, "[E] saltar", 14);
            hint.setFillColor(sf::Color(140, 140, 160, 180));
            hint.setPosition(sf::Vector2f(W - 140.0f, H - 40.0f));
            window.draw(hint);
        }
        
        return;
    }
    
    // ============================================================
    // FASE 4 (6.5 - 8.0s): fade a negro
    // ============================================================
    if (victory_timer < 8.0f) 
    {
        float t = (victory_timer - 6.5f) / 1.5f;
        sf::RectangleShape overlay(sf::Vector2f(W, H));
        overlay.setFillColor(sf::Color(0, 0, 0, (std::uint8_t)(255 * t)));
        window.draw(overlay);
        return;
    }
    
    // ============================================================
    // FASE 5 (8.0s+): pantalla de créditos (versión original)
    // ============================================================
    sf::RectangleShape bg(sf::Vector2f(W, H));
    bg.setFillColor(sf::Color::Black);
    window.draw(bg);
    
    // Fade in de la pantalla final
    float final_t = victory_timer - 8.0f;
    std::uint8_t final_alpha = (std::uint8_t)(255 * std::min(1.0f, final_t / 0.5f));
    
    // Título
    sf::Text title(*font, "Has despertado", 48);
    title.setFillColor(sf::Color(220, 220, 255, final_alpha));
    title.setOutlineColor(sf::Color(80, 80, 160, final_alpha));
    title.setOutlineThickness(2.0f);
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(sf::Vector2f(tb.size.x / 2.0f, tb.size.y / 2.0f));
    title.setPosition(sf::Vector2f(cx, cy - 80.0f));
    window.draw(title);
    
    if (victory_timer < 8.3f) return;
    
    // Subtítulo
    const auto& char_def = get_character_def(current_character);
    std::string subtitle_text = std::string(char_def.name) + " ha cruzado el portal onirico.";
    sf::Text subtitle(*font, subtitle_text, 22);
    subtitle.setFillColor(sf::Color(200, 200, 220, final_alpha));
    sf::FloatRect sb = subtitle.getLocalBounds();
    subtitle.setOrigin(sf::Vector2f(sb.size.x / 2.0f, sb.size.y / 2.0f));
    subtitle.setPosition(sf::Vector2f(cx, cy));
    window.draw(subtitle);
    
    if (victory_timer < 8.6f) return;
    
    // Prompt
    sf::Text prompt(*font, "[E] para volver al menu", 18);
    prompt.setFillColor(sf::Color(180, 180, 180, final_alpha));
    sf::FloatRect pb = prompt.getLocalBounds();
    prompt.setOrigin(sf::Vector2f(pb.size.x / 2.0f, pb.size.y / 2.0f));
    prompt.setPosition(sf::Vector2f(cx, cy + 100.0f));
    window.draw(prompt);
}

void Game::skip_victory_cinematic() 
{
    if (!victory_phase) return;
    if (victory_timer < 3.0f) return;
    if (victory_timer >= 8.0f) return;
    victory_timer = 8.0f;
}

void Game::build_elder_dialogue() 
{
    dialog_lines.clear();
    
    dialog_lines.append("Vaya, un sonador... Hacia decadas que no veia a alguien llegar aqui.");
    dialog_lines.append("Esto no es un sueno cualquiera. Es un mundo construido por mentes dormidas.\n"
                         "Tu cuerpo yace en el mundo real, pero tu alma esta atrapada aqui.");
    dialog_lines.append("Los antiguos sonadores construyeron portales para volver.\n"
                         "Pero la mayoria olvido el camino, y se convirtieron en... otra cosa.");
    dialog_lines.append("Quedan pocos portales. Dicen que uno duerme en un templo de una isla cercana,\n"
                         "custodiado por un altar.");
    dialog_lines.append("Para activarlo necesitas una Flor de Sueno. Una ofrenda de este mundo a otro.\n"
                         "Son raras, pero existen.");
    dialog_lines.append("Encuentrala. Y no te demores demasiado... el tiempo en los suenos no perdona.");
}

void Game::dialog_advance() 
{
    if (!dialog_open) return;
    
    dialog_index++;
    
    // Marcar templo (solo en el diálogo del anciano)
    if (dialog_index == 3 && dialog_speaker == "ANCIANO" && config::STORY_MARK_PORTAL_ON_DIALOGUE) 
    {
        Island* templo = world.get_portal_island();
        if (templo) templo->explorada = true;
    }
    
    if (dialog_index >= (int)dialog_lines.size()) 
    {
        bool was_eco = (dialog_speaker == config::VOICE_NAME);
        bool was_portal_explain = dialog_is_portal_explain;

        dialog_open = false;
        dialog_index = 0;
        dialog_is_portal_explain = false;
        if (player* p = get_primary_player()) p->set_input_blocked(false);

        if (was_portal_explain) 
        {
            portal_dialogue_seen = true;
            temples_unlocked = true;
        } 
        else if (was_eco) 
        {
            push_eco_message("Descansa y come algo antes de continuar, la fruta aqui es deliciosa.");
        }

        dialog_speaker = "ANCIANO";
    }
}

void Game::draw_dialog(sf::RenderWindow& window) 
{
    window.setView(window.getDefaultView());
    
    if (dialog_lines.is_empty()) return;
    if (dialog_index < 0 || dialog_index >= (int)dialog_lines.size()) return;
    
    // Panel inferior
    float panel_h = 220.0f;
    sf::RectangleShape panel(sf::Vector2f(config::WINDOW_WIDTH - 80.0f, panel_h));
    panel.setPosition(sf::Vector2f(40.0f, (float)config::WINDOW_HEIGHT - panel_h - 20.0f));
    panel.setFillColor(sf::Color(20, 20, 35, 240));
    panel.setOutlineColor(sf::Color(200, 180, 100));
    panel.setOutlineThickness(3.0f);
    window.draw(panel);
    
    // Hablante
    sf::Text speaker(*font, dialog_speaker, 20);
    speaker.setFillColor(sf::Color(255, 220, 120));
    speaker.setOutlineColor(sf::Color::Black);
    speaker.setOutlineThickness(2.0f);
    speaker.setPosition(sf::Vector2f(60.0f, (float)config::WINDOW_HEIGHT - panel_h - 5.0f));
    window.draw(speaker);
    
    // Texto de la linea actual
    sf::Text line(*font, dialog_lines[dialog_index], 18);
    line.setFillColor(sf::Color::White);
    line.setOutlineColor(sf::Color::Black);
    line.setOutlineThickness(1.0f);
    line.setPosition(sf::Vector2f(60.0f, (float)config::WINDOW_HEIGHT - panel_h + 30.0f));
    window.draw(line);
    
    // Indicador de progreso
    std::string progress = "[" + std::to_string(dialog_index + 1) + "/" + std::to_string(dialog_lines.size()) + "]";                          
    sf::Text progress_text(*font, progress, 14);
    progress_text.setFillColor(sf::Color(180, 180, 180));
    progress_text.setPosition(sf::Vector2f(config::WINDOW_WIDTH - 120.0f, (float)config::WINDOW_HEIGHT - 35.0f));                                    
    window.draw(progress_text);
    
    // Instruccion
    sf::Text hint(*font, "[E] continuar", 14);
    hint.setFillColor(sf::Color(180, 180, 180));
    hint.setPosition(sf::Vector2f(config::WINDOW_WIDTH - 200.0f, (float)config::WINDOW_HEIGHT - 60.0f));
    window.draw(hint);
}

void Game::toggle_crafting() 
{
    if (is_transitioning) return;
    player* p = get_primary_player();
    if (!p || p->is_busy()) return;
    
    show_crafting = !show_crafting;
    if (show_crafting) 
    {
        hub_tab = 0;
        craft_selected = 0;
        selected_hub_slot = 0;
    }
    
    if (p) p->set_input_blocked(show_crafting);
}

void Game::craft_navigate(int delta) 
{
    if (!show_crafting) return;
    
    if (hub_tab == 0) 
    {
        int count = crafting.recipe_count();
        if (count == 0) return;
        craft_selected += delta;
        if (craft_selected < 0) craft_selected = count - 1;
        if (craft_selected >= count) craft_selected = 0;
    } 
    else 
    {
        const player* p = get_primary_player();
        if (!p) return;
        int total = p->get_inventory().total_slots() + backpack.get_free_slots().size();
        if (total == 0) return;
        selected_hub_slot += delta;
        if (selected_hub_slot < 0) selected_hub_slot = total - 1;
        if (selected_hub_slot >= total) selected_hub_slot = 0;
    }
}

void Game::craft_confirm() 
{
    if (!show_crafting) return;
    player* p = get_primary_player();
    if (!p) return;
    
    const Recipe* r = crafting.get_recipe(craft_selected);
    if (!r) return;
    
    // Validación: ¿ya tienes esta herramienta equipada?
    if (backpack.is_tool(r->result) && backpack.has_tool(r->result)) 
    {
        push_thought("Ya tienes esa herramienta equipada.", "");
        return;
    }
    
    if (crafting.craft(p->get_inventory(), craft_selected)) 
    {
        // Si es tool, equipar en mochila y quitarla del inventario
        if (backpack.is_tool(r->result)) 
        {
            p->get_inventory().remove_item(r->result, 1);
            backpack.equip_tool(r->result);
        }
    }
}

void Game::handle_interact() 
{
    player* p = get_primary_player();
    if (!p || p->is_busy() || is_transitioning) return;

    // 1. Prioridad: props
    Prop* target_prop = find_interactable_prop();
    if (target_prop) 
    {
        // Los 3 tipos de árbol se escalan
        bool is_tree = (target_prop->type == PropType::TREE || target_prop->type == PropType::MANGO_TREE ||  target_prop->type == PropType::LIANA_TREE);
       
        if (is_tree) 
        {
            p->try_climb(target_prop);
        } 
        else if (target_prop->type == PropType::ALTAR) 
        {
            if (target_prop->state != PropState::AVAILABLE) 
            {
                push_thought("El altar ya esta activado.", "");
                return;
            }

            if (!portal_dialogue_seen) 
            {
                start_portal_explain_dialog();
                return;
            }

            if (backpack.get_purified_gems() >= 3) 
            {
                backpack.remove_purified_gem();
                backpack.remove_purified_gem();
                backpack.remove_purified_gem();
                target_prop->state = PropState::GONE;
                push_thought("Has colocado las 3 gemas. El portal se ha activado.", "");
            } 
            else 
            {
                push_thought("Faltan gemas purificadas.", "");
            }
        }
        else if (target_prop->type == PropType::TEMPLE_LOCK) 
        {
            if (target_prop->state != PropState::AVAILABLE) return;
    
            if (!temples_unlocked) 
            {
                push_thought("Los muros son demasiado altos para escalarlos. Hay una muesca en la puerta, pero no se como abrirla.", "");
                return;
            }

            if (p->get_inventory().count_item(ItemType::SOUL_FRAGMENT) >= config::TEMPLE_LOCK_FRAGMENT_COST) 
            {
                p->get_inventory().remove_item(ItemType::SOUL_FRAGMENT, config::TEMPLE_LOCK_FRAGMENT_COST);
                target_prop->state = PropState::GONE;
                push_thought("La cerradura se ha abierto.", "");
            } 
            else 
            {
                push_thought("Necesitas un fragmento de alma.", "");
            }
        }
        else if (target_prop->type == PropType::PILA) 
        {
            // Pila: manejar según estado
            if (target_prop->state == PropState::DEPLETED) 
            {
                // Gema sin purificar: requiere flor de sueño
                if (p->get_inventory().count_item(ItemType::DREAM_FLOWER) > 0) 
                {
                    p->get_inventory().remove_item(ItemType::DREAM_FLOWER, 1);
                    target_prop->state = PropState::GONE;
                    push_thought("Has purificado la gema con la flor de sueño.", "");
                } 
                else 
                {
                    push_thought("Necesitas una flor de sueño para purificar la gema.", "");
                }
            }
            else if (target_prop->state == PropState::GONE) 
            {
                // Gema purificada: tomar
                int color = target_prop->gem_color;
                if (backpack.add_purified_gem(color)) 
                {
                    target_prop->state = PropState::AVAILABLE;
                    target_prop->gem_color = 0;
                    push_thought("Has tomado la gema.", "");
                } 
                else 
                {
                    push_thought("No tienes espacio en la mochila.", "");
                }
            }
            else 
            {
                // AVAILABLE: pila vacía
                push_thought("La pila está vacía.", "");
            }
        }
        else if (target_prop->type == PropType::DREAM_PORTAL)
        {
            if (is_altar_activated()) 
            {
                victory_phase = true;
                victory_timer = 0.0f;
            } 
            else if (!portal_dialogue_seen) 
            {
                start_portal_explain_dialog();
            } 
            else 
            {
                push_thought("El portal sigue sellado.", "");
            }
        }
        else if (target_prop->type == PropType::ELDER)    
        {
            build_elder_dialogue();
            dialog_open = true;
            dialog_index = 0;
            if (player* pl = get_primary_player()) pl->set_input_blocked(true);
        }
        else if (target_prop->type == PropType::LARGE_ROCK)
        {
            bool has_pickaxe = backpack.has_tool(ItemType::STONE_PICKAXE);
            bool is_kaiser = (current_character == CharacterType::KAISER);
            // Manga sin pico: no puede (no tiene fuerza bruta)
            if (!has_pickaxe && !is_kaiser) return;

            // Káiser sin pico: 2.0s (fuerza bruta, lento).
            // Con pico (cualquiera): 0.8s (rápido).
            float duration = has_pickaxe ? config::HARVEST_DURATION_ROCK_FAST : config::HARVEST_DURATION_ROCK_SLOW;
                                  
            p->try_harvest(target_prop, duration);
        }
        else if (target_prop->type == PropType::DREAM_FLOWER)
        {
            // Flor de sueño: animación corta (0.5s). Sin bonus de recolección.
            // La actualización de dream_flowers (collected + respawn) se hace
            // en update_dream_flowers() por polling del estado GONE.
            p->try_harvest(target_prop, config::HARVEST_DURATION_FLOWER);
        }
        else if (target_prop->type == PropType::STONE || target_prop->type == PropType::BERRY_BUSH)      
        {
            // Todo con animación: rápido con herramienta, lento sin ella.
            bool has_pickaxe = backpack.has_tool(ItemType::STONE_PICKAXE);
            bool has_knife   = backpack.has_tool(ItemType::STONE_KNIFE);
    
            float duration = 0.0f;
            if (target_prop->type == PropType::STONE) 
            {
                duration = has_pickaxe ? config::HARVEST_DURATION_STONE_FAST : config::HARVEST_DURATION_STONE_SLOW;  
            } 
            else  // BERRY_BUSH
            {
                duration = has_knife ? config::HARVEST_DURATION_BUSH_FAST : config::HARVEST_DURATION_BUSH_SLOW;
            }

            p->try_harvest(target_prop, duration);
        }
        return;  // ← Si hubo prop, no pasa a portales
    }

    // 2. Si NO hubo prop, comprobar portales
    Island* target = nullptr;
    sf::Vector2f spawn;
    Conexion* conn = nullptr;
    if (find_interactable_portal(&target, &spawn, &conn)) 
    {
        // === Portal activo: viaje barato ===
        if (conn->portal_active) 
        {
            const auto& stats = p->get_stats();
            float sanity_after = stats.sanity - config::PORTAL_SANITY_COST;
            float min_sanity = stats.max_sanity * (config::MIN_SANITY_AFTER_CROSS / 100.0f);
            
            if (sanity_after < min_sanity) 
            {
                push_tired_thought();
                return;
            }
            
            target_island = target;
            target_spawn = spawn;
            is_transitioning = true;
            transition_timer = 0.0f;
            p->reduce_sanity(config::PORTAL_SANITY_COST);
            p->reduce_hunger(config::PORTAL_HUNGER_COST);
            return;
        }
        
        // === Portal inactivo + 3 fragmentos: activar ===
        if (p->get_inventory().count_item(ItemType::SOUL_FRAGMENT) >= config::PORTAL_FRAGMENT_COST) 
        {
            p->get_inventory().remove_item(ItemType::SOUL_FRAGMENT, config::PORTAL_FRAGMENT_COST);
            conn->portal_active = true;
            conn->portal_expires_at = playtime + config::PORTAL_DURATION_DAYS * day_duration_seconds;
            
            // Activar el lado inverso (B→A)
            for (auto& rev : conn->destino->vecinas) 
            {
                if (rev.destino == current_island) 
                {
                    rev.portal_active = true;
                    rev.portal_expires_at = conn->portal_expires_at;
                    break;
                }
            }
            
            push_thought("El portal se ha activado. Durara 10 dias.", config::VOICE_NAME);
            return;
        }
        
        // === Portal inactivo + <3 fragmentos: cadena (costosa) ===
        const auto& stats = p->get_stats();
        float sanity_after = stats.sanity - config::CHAIN_SANITY_COST;
        float min_sanity = stats.max_sanity * (config::MIN_SANITY_AFTER_CROSS / 100.0f);
        
        if (sanity_after < min_sanity) 
        {
            push_tired_thought();
            return;
        }
        
        target_island = target;
        target_spawn = spawn;
        is_transitioning = true;
        transition_timer = 0.0f;
        p->reduce_sanity(config::CHAIN_SANITY_COST);
        p->reduce_hunger(config::CHAIN_HUNGER_COST);
        
        if (!eco_introduced) 
        {
            eco_introduced = true;
            pending_eco_dialog = true;
        }
    }
}

void Game::handle_eat() 
{
    player* p = get_primary_player(); 
    if (!p || p->is_busy() || is_transitioning) return;
    p->eat_first_food();
}

void Game::handle_attack() 
{
    player* p = get_primary_player();
    if (!p || p->is_busy() || is_transitioning) return;
    if (!p->is_attack_ready()) return;
    
    float damage = config::PLAYER_ATTACK_DAMAGE_PUNCH;
    if (backpack.has_tool(ItemType::STONE_SPEAR)) damage = config::PLAYER_ATTACK_DAMAGE_SPEAR;
    else if (backpack.has_tool(ItemType::STONE_KNIFE)) damage = config::PLAYER_ATTACK_DAMAGE_KNIFE;
    
    Creature* target = current_island->creature_manager.find_attackable(p->get_position(), p->get_radius());
    
    // Dirección: al objetivo si hay, si no, última dirección de movimiento
    sf::Vector2f dir = p->get_last_move_direction();
    if (target) 
    {
        sf::Vector2f to_target = target->position - p->get_position();
        float len = std::sqrt(to_target.x * to_target.x + to_target.y * to_target.y);
        if (len > 0.001f) 
        {
            dir.x = to_target.x / len;
            dir.y = to_target.y / len;
        }
    }
    
    p->start_attack(dir);
    
    if (!target) return;
    
    bool killed = current_island->creature_manager.damage_creature(target, damage);
    if (killed) 
    {
        if (target->type == CreatureType::SHADOW) 
        {
            p->get_inventory().add_item(ItemType::SOUL_FRAGMENT, 1);
        } 
        else if (target->type == CreatureType::IGUANA) 
        {
            p->get_inventory().add_item(ItemType::SOUL_FRAGMENT, 2);
        } 
        else if (target->is_boss()) 
        {
            // Boss: marca boss_defeated, activa la pila y guarda el color de la gema
            current_island->boss_defeated = true;
            int variant = target->get_boss_variant();   // 1=rojo, 2=verde, 3=azul
            int gem_color = variant - 1;                // 0, 1, 2
            for (auto& prop : current_island->props) 
            {
                if (prop.type == PropType::PILA) 
                {
                    prop.state = PropState::DEPLETED;
                    prop.gem_color = gem_color;
                    break;
                }
            }
        }
    }
}

void Game::handle_transfer() 
{
    if (!show_crafting || hub_tab != 1) return;
    player* p = get_primary_player();
    if (!p) return;
    
    // selected_hub_slot: 0..N-1 = inventario principal, N..N+2 = mochila free_slots
    int inv_slots = p->get_inventory().total_slots();
    
    if (selected_hub_slot < inv_slots) 
    {
        // Transferir del inventario a la mochila
        const auto& slots = p->get_inventory().get_slots();
        const auto& s = slots[selected_hub_slot];
        if (s.is_empty()) return;
        
        int moved = backpack.add_item(s.type, s.quantity);
        if (moved > 0) 
        {
            p->get_inventory().remove_item(s.type, moved);
            push_thought("Transferido a mochila.", "");
        } 
        else 
        {
            push_thought("Mochila llena.", "");
        }
    } 
    else 
    {
        // Transferir de la mochila al inventario
        int bp_index = selected_hub_slot - inv_slots;
        const auto& bp_slots = backpack.get_free_slots();
        if (bp_index < 0 || bp_index >= bp_slots.size()) return;
        const auto& s = bp_slots[bp_index];
        if (s.is_empty()) return;
        
        int moved = p->get_inventory().add_item(s.type, s.quantity);
        if (moved > 0) 
        {
            backpack.remove_item(s.type, moved);
            push_thought("Transferido a inventario.", "");
        } 
        else 
        {
            push_thought("Inventario lleno.", "");
        }
    }
}

void Game::handle_delete() 
{
    if (!show_crafting || hub_tab != 1) return;
    player* p = get_primary_player();
    if (!p) return;
    
    int inv_slots = p->get_inventory().total_slots();
    
    if (selected_hub_slot < inv_slots) 
    {
        // Inventario principal: eliminar todo el stack
        const auto& slots = p->get_inventory().get_slots();
        const auto& s = slots[selected_hub_slot];
        if (s.is_empty()) return;
        
        ItemType t = s.type;
        int qty = s.quantity;
        p->get_inventory().remove_item(t, qty);
        push_thought("Eliminado: " + std::string(get_item_def(t).name) + " x" + std::to_string(qty), "");
    } 
    else 
    {
        // Mochila free_slots: eliminar
        int bp_index = selected_hub_slot - inv_slots;
        const auto& bp_slots = backpack.get_free_slots();
        if (bp_index < 0 || bp_index >= bp_slots.size()) return;
        const auto& s = bp_slots[bp_index];
        if (s.is_empty()) return;
        
        ItemType t = s.type;
        int qty = s.quantity;
        backpack.remove_item(t, qty);
        push_thought("Eliminado: " + std::string(get_item_def(t).name) + " x" + std::to_string(qty), "");
    }
}

void Game::toggle_hub_tab() 
{
    if (!show_crafting) return;
    hub_tab = (hub_tab + 1) % 2;
    selected_hub_slot = 0;
}

void Game::draw_hud(sf::RenderWindow& window) 
{
    if (death_phase != DeathPhase::NONE) return;
    if (victory_phase) return;
    
    window.setView(window.getDefaultView());
    
    if (dialog_open) 
    {
        draw_stats_hud(window); 
        draw_dialog(window);
        return;   // solo el panel de diálogo, sin HUD
    }
    
    draw_stats_hud(window);
    draw_inventory_hud(window);
    draw_interaction_prompt(window);
    draw_clock(window);
    if (thought_timer > 0.0f) draw_thoughts(window);
    if (show_crafting) draw_crafting(window);
}

void Game::push_thought(const std::string& text, const std::string& speaker) 
{
    if (thought_timer > 0.0f) return;   // esperar a que termine el actual
    thought_text = text;
    thought_speaker = speaker;
    thought_timer = config::THOUGHT_DURATION;
}

void Game::push_eco_message(const std::string& text) 
{
    if (eco_cooldown > 0.0f) return;
    if (thought_timer > 0.0f) return;
    thought_text = text;
    thought_speaker = config::VOICE_NAME;
    thought_timer = config::THOUGHT_DURATION;
    eco_cooldown = config::ECO_COOLDOWN;
}

void Game::push_tired_thought() 
{
    if (thought_timer > 0.0f) return;
    if (tired_messages.is_empty()) return;

    push_thought(tired_messages[tired_message_index], "");
    tired_message_index = (tired_message_index + 1) % tired_messages.size();
}

void Game::draw_thoughts(sf::RenderWindow& window) 
{
    window.setView(window.getDefaultView());
    
    float alpha = 255.0f;
    if (thought_timer < 0.5f) alpha = (thought_timer / 0.5f) * 255.0f;
    std::uint8_t a = static_cast<std::uint8_t>(alpha);
    
    const float max_text_w = config::THOUGHT_BOX_MAX_WIDTH - 24.0f;
    auto lines = wrap_text(thought_text, 16, max_text_w);
    if (lines.is_empty()) return;
    
    const float line_h = 20.0f;
    const float padding = 12.0f;
    const bool has_speaker = !thought_speaker.empty();
    const float speaker_h = has_speaker ? 22.0f : 0.0f;
    const float total_h = lines.size() * line_h + speaker_h + padding * 2.0f;
    const float box_w = config::THOUGHT_BOX_MAX_WIDTH;
    const float margin = 20.0f;
    const float box_x = margin;
    const float box_y = (float)config::WINDOW_HEIGHT - total_h - margin;
    
    // Colores: púrpura para Eco, blanco para jugador
    sf::Color border_color = has_speaker 
        ? sf::Color(180, 100, 220, a) 
        : sf::Color(255, 255, 255, a);
    sf::Color speaker_color(220, 160, 255, a);
    sf::Color text_color = has_speaker 
        ? sf::Color(220, 200, 240, a) 
        : sf::Color(230, 230, 230, a);
    
    // Fondo (estilo minimapa)
    sf::RectangleShape bg(sf::Vector2f(box_w, total_h));
    bg.setPosition(sf::Vector2f(box_x, box_y));
    bg.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(200.0f * alpha / 255.0f)));
    bg.setOutlineColor(border_color);
    bg.setOutlineThickness(2.0f);
    window.draw(bg);
    
    float text_y = box_y + padding;
    
    // Nombre del hablante
    if (has_speaker) 
    {
        sf::Text sp(*font, thought_speaker, 14);
        sp.setFillColor(speaker_color);
        sp.setStyle(sf::Text::Style::Bold);
        sp.setPosition(sf::Vector2f(box_x + padding, text_y));
        window.draw(sp);
        text_y += speaker_h;
    }
    
    // Texto (con o sin cursiva según hablante)
    for (int i = 0; i < lines.size(); ++i) 
    {
        sf::Text line(*font, lines[i], 16);
        line.setFillColor(text_color);
        line.setOutlineColor(sf::Color(0, 0, 0, a));
        line.setOutlineThickness(1.0f);
        if (!has_speaker) line.setStyle(sf::Text::Style::Italic);
        line.setPosition(sf::Vector2f(box_x + padding, text_y + i * line_h));
        window.draw(line);
    }
}

bool Game::is_night() const 
{
    return time_of_day >= config::NIGHT_START && time_of_day < config::NIGHT_END;
}

Designar::DynArray<std::string> Game::wrap_text(const std::string& text, unsigned int size, float max_width) 
{
    Designar::DynArray<std::string> lines;
    std::string line;
    std::string word;
    
    auto fits = [&](const std::string& s) -> bool {
        sf::Text t(*font, s, size);
        return t.getLocalBounds().size.x <= max_width;
    };
    
    auto add_word = [&]() {
        if (word.empty()) return;
        if (line.empty()) 
        {
            line = word;
        } 
        else 
        {
            std::string candidate = line + " " + word;
            if (fits(candidate)) 
            {
                line = candidate;
            } 
            else 
            {
                lines.append(line);
                line = word;
            }
        }
        word.clear();
    };
    
    for (char c : text) 
    {
        if (c == '\n') 
        {
            add_word();
            if (!line.empty()) 
            {
                lines.append(line);
                line.clear();
            }
        } 
        else if (c == ' ') 
        {
            add_word();
        } 
        else 
        {
            word += c;
        }
    }
    add_word();
    if (!line.empty()) lines.append(line);
    
    return lines;
}

void Game::start_eco_first_dialog() 
{
    dialog_speaker = config::VOICE_NAME;
    dialog_lines.clear();
    dialog_lines.append("¿Estas loco? Esa cadena tiene siglos.");
    dialog_lines.append("La distancia es enorme, y el viento... ¿no lo sientes? Casi te caes.");
    dialog_lines.append("No vuelvas a cruzar sin estar preparado.");
    dialog_lines.append("Hay otra forma: portales pequenos. Necesitan fragmentos de alma.");
    dialog_index = 0;
    dialog_open = true;
    if (player* p = get_primary_player()) p->set_input_blocked(true);
}

void Game::seed_dream_flowers() 
{
    dream_flowers.clear();
    
    
    // Islas elegibles: no central, no templo
    Designar::DynArray<Island*> eligible;
    for (auto* isla : world.get_all_islands()) 
    {
        if (isla->tipo == IslandType::CENTRAL) continue;
        if (isla->tipo == IslandType::TEMPLE) continue;
        if (isla->tipo == IslandType::PORTAL) continue;
        eligible.append(isla);
    }

    if (eligible.size() < config::DREAM_FLOWER_COUNT) return;
    
    // Elegir 3 islas diferentes aleatoriamente
    std::uniform_int_distribution<int> idx_dist(0, eligible.size() - 1);
    Designar::DynArray<int> chosen;
    int max_attempts = 50;
    while (chosen.size() < config::DREAM_FLOWER_COUNT && max_attempts-- > 0) 
    {
        int idx = idx_dist(flower_rng);
        bool already = false;
        for (int c : chosen) if (c == idx) { already = true; break; }
        if (already) continue;
        chosen.append(idx);
    }
    
    for (int i = 0; i < chosen.size(); ++i) 
    {
        Island* isla = eligible[chosen[i]];
        DreamFlowerState state;
        state.island_id = isla->id;
        state.position = pick_flower_position(isla);
        state.collected = false;
        state.respawn_at_playtime = 0.0f;
        dream_flowers.append(state);
    }

    
}

Island* Game::pick_flower_island() 
{
    Designar::DynArray<Island*> eligible;
    for (auto* isla : world.get_all_islands()) 
    {
        if (isla->tipo == IslandType::CENTRAL) continue;
        if (isla->tipo == IslandType::TEMPLE) continue;
        if (isla->tipo == IslandType::PORTAL) continue;
        
        // Evitar islas que ya tienen otra flor
        bool has_flower = false;
        for (const auto& f : dream_flowers) 
        {
            if (f.island_id == isla->id && !f.collected) { has_flower = true; break; }
        }
        if (has_flower) continue;
        
        eligible.append(isla);
    }
    
    if (eligible.is_empty()) return nullptr;
    
    std::uniform_int_distribution<int> idx_dist(0, eligible.size() - 1);
    return eligible[idx_dist(flower_rng)];
}

sf::Vector2f Game::pick_flower_position(Island* island) 
{
    const auto& hmap = island->terrain.get_height_map();
    std::uniform_int_distribution<int> tx_dist(0, hmap.width - 1);
    std::uniform_int_distribution<int> ty_dist(0, hmap.height - 1);
    
    for (int attempt = 0; attempt < 100; ++attempt) 
    {
        int tx = tx_dist(flower_rng);
        int ty = ty_dist(flower_rng);
        float h = hmap.at(tx, ty);
        if (h > 0.42f && h < 0.65f) 
        {
            float wx = (tx - hmap.width / 2.0f) * config::TILE_SIZE;
            float wy = (ty - hmap.height / 2.0f) * config::TILE_SIZE;
            return sf::Vector2f(wx, wy);
        }
    }
    return island->terrain.find_spawn_point(config::TILE_SIZE);
}

void Game::inject_flowers_into_current_island() 
{
    if (!current_island) return;
    
    // Limpiar flores existentes en la isla actual (evita duplicados)
    Designar::DynArray<Prop> filtered;
    for (const auto& p : current_island->props) 
    {
        if (p.type != PropType::DREAM_FLOWER) filtered.append(p);
    }
    current_island->props = filtered;
    
    // Inyectar la flor correspondiente (si hay una no recogida)
    for (const auto& f : dream_flowers) 
    {
        if (f.island_id == current_island->id && !f.collected) 
        {
            Prop flower;
            flower.position = f.position;
            flower.type = PropType::DREAM_FLOWER;
            flower.collision_radius = config::TILE_SIZE * config::PROP_DREAM_FLOWER_COLLISION_TILES;
            flower.color = sf::Color(230, 80, 255);
            flower.state = PropState::AVAILABLE;
            current_island->props.append(flower);
            break;
        }
    }
}

void Game::update_dream_flowers() 
{
    // ========================================================================
    // FASE 1 (nueva): detectar flores recién recogidas por el jugador.
    //
    // El player marca la flor como GONE al terminar la animación de harvest.
    // Nosotros hacemos "polling": cada frame, escaneamos los props de la isla
    // actual buscando flores GONE. Cuando encontramos una, la marcamos en
    // dream_flowers[] con collected=true y su timer de respawn.
    // ========================================================================
    if (current_island) 
    {
        for (const auto& p : current_island->props) 
        {
            if (p.type != PropType::DREAM_FLOWER) continue;
            if (p.state != PropState::GONE) continue;
            
            // Buscar la flor correspondiente en dream_flowers.
            // Match por isla + posición (robusto si hubiera 2 en la misma isla).
            for (auto& f : dream_flowers) 
            {
                if (f.island_id == current_island->id && 
                    !f.collected && 
                    f.position == p.position) 
                {
                    f.collected = true;
                    f.respawn_at_playtime = playtime + config::DREAM_FLOWER_RESPAWN_DAYS * config::DAY_DURATION_SECONDS;
                    break;
                }
            }
        }
    }
    
    // ========================================================================
    // FASE 2 (existente): respawnear flores cuyo cooldown expiró.
    // ========================================================================
    for (auto& f : dream_flowers) 
    {
        if (!f.collected) continue;
        if (playtime < f.respawn_at_playtime) continue;
        
        Island* new_island = pick_flower_island();
        if (!new_island) continue;
        
        f.island_id = new_island->id;
        f.position = pick_flower_position(new_island);
        f.collected = false;
        f.respawn_at_playtime = 0.0f;
        
        if (new_island == current_island) 
        {
            inject_flowers_into_current_island();
        }
    }
}

sf::Vector2f Game::get_player_position() const 
{
    const player* p = get_primary_player(); 
    return p ? p->get_position() : sf::Vector2f(0, 0);
}

const PlayerStats& Game::get_stats() const 
{ 
    static const PlayerStats empty_stats;
    const player* p = get_primary_player(); 
    return p ? p->get_stats() : empty_stats;
}

void Game::start_portal_explain_dialog() 
{
    dialog_speaker = config::VOICE_NAME;
    dialog_is_portal_explain = true;
    dialog_lines.clear();
    dialog_lines.append("Este portal ha estado sellado desde hace siglos.\n"
                        "Los antiguos sonadores lo dejaron para volver. Pero la mayoria de los registros se perdieron.");
    dialog_lines.append("La poca informacion que pude conseguir antes de morir decia que\n"
                        "se necesitan 3 gemas de alma. Una por cada ranura en el altar.");
    dialog_lines.append("Si mi memoria no me falla, estas se encuentran repartidas en templos\n"
                        "Aunque a esta alturas ya deven estar en ruinas.\n"
                        "Pero es la unica informacion que poseoo, no queda de otra, tendras que ir a echar un ojo.");
    //dialog_lines.append("Purifica cada gema con una flor de sueno en la pila del templo.");
    //dialog_lines.append("Luego colocalas aqui, en el altar. El portal despertara.");
    dialog_index = 0;
    dialog_open = true;
    if (player* p = get_primary_player()) p->set_input_blocked(true);
}