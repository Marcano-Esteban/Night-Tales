#include <SFML/Graphics.hpp>
#include <iostream>
#include <ctime>
#include <cctype>
#include "../include/game.hpp"
#include "../include/save_manager.hpp"
#include "../include/utilyties.hpp"
#include "../include/character.hpp"
#include "../include/config.hpp"
#include "../include/difficulty.hpp"

std::string layout_to_string(LayoutStyle l) 
{
    switch (l) 
    {
        case LayoutStyle::PARENT_RADIAL:  return "Alrededor del padre";
        case LayoutStyle::CENTER_RADIAL:  return "Anillos desde el centro";
        case LayoutStyle::RANDOM_SCATTER: return "Aleatorio (archipielago)";
        case LayoutStyle::HEX_GRID:       return "Rejilla hexagonal";   
    }
    return "?";
}

std::string connection_to_string(ConnectionStyle c) 
{
    switch (c) 
    {
        case ConnectionStyle::TREE_ONLY:      return "Solo arbol";
        case ConnectionStyle::TREE_SHORTCUTS: return "Arbol + atajos";
        case ConnectionStyle::RINGS:          return "Anillos + puentes";
        case ConnectionStyle::PROXIMITY:      return "Proximidad (BFS)";
    }
    return "?";
}

enum class AppState 
{
    MAIN_MENU,
    NEW_GAME_MENU,
    CHARACTER_SELECT,
    LOAD_GAME_MENU,
    PLAYING,
    PAUSED
};

int main() 
{
sf::RenderWindow window(sf::VideoMode(sf::Vector2u(config::WINDOW_WIDTH, config::WINDOW_HEIGHT)), "Night Tales");
    window.setFramerateLimit(60);
    
    sf::Font& font = load_font();
    Game game;
    game.init(font);
    
    SaveManager save_mgr("saves/");
    AppState state = AppState::MAIN_MENU;
    
    // Estado de los menús
    int char_select_index = 0;  // 0=Manga, 1=Kaiser
    int selected_option = 0;
    int load_selected = 0;
    std::string world_name_input;
    std::string seed_input;
    std::string error_message;
    bool typing_name = true;
    std::string player_name_input;
    Difficulty selected_difficulty = Difficulty::NORMAL;
    bool selected_story_enabled = true; 
    int focused_field = 0;   // 0=mundo, 1=jugador, 2=dificultad, 3=semilla, 4=layout, 5=conexion, 6=iniciar
    bool show_advanced = false;
    NewGameParams pending_params;
    
    // Save actual
    std::string current_save_filename;
    
    Designar::DynArray<SaveSlotInfo> load_saves_cache;
    sf::Clock clock;

    LayoutStyle selected_layout = LayoutStyle::CENTER_RADIAL;
    ConnectionStyle selected_connection = ConnectionStyle::RINGS;

        auto is_field_visible = [&](int field) -> bool {
        if (!show_advanced) 
        {
            // Vista simple: mundo (0), jugador (1), dificultad (2), iniciar (7)
            return field == 0 || field == 1 || field == 2 || field == 7;
        }
        return true;   // Vista avanzada: todos los campos 0-7
    };
    
    auto move_focus = [&](int direction) {
        int next = focused_field;
        for (int i = 0; i < 8; ++i) 
        {
            next += direction;
            if (next < 0) next = 7;
            if (next > 7) next = 0;
            if (is_field_visible(next)) break;
        }
        focused_field = next;
    };

    while (window.isOpen()) 
    {
        float dt = clock.restart().asSeconds();
        
        while (auto event = window.pollEvent()) 
        {
            if (event->is<sf::Event::Closed>()) window.close();
            
            if (state == AppState::MAIN_MENU) 
            {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) 
                {
                    if (key->code == sf::Keyboard::Key::Up && selected_option > 0) selected_option--;
                    if (key->code == sf::Keyboard::Key::Down && selected_option < 3) selected_option++;
                    if (key->code == sf::Keyboard::Key::Enter) 
                    {
                        if (selected_option == 0) 
                        {
                            state = AppState::NEW_GAME_MENU;
                            selected_option = 0;
                            world_name_input = "";
                            seed_input = "";
                            error_message = "";
                            typing_name = true;
                        } 
                        else if (selected_option == 1) 
                        {
                            load_saves_cache = save_mgr.list_saves();
                            load_selected = 0;
                            state = AppState::LOAD_GAME_MENU;
                            selected_option = 0;
                        } 
                        else if (selected_option == 3) 
                        {
                            window.close();
                        }
                    }
                }
            }
            else if (state == AppState::NEW_GAME_MENU) 
            {
                if (const auto* textEvent = event->getIf<sf::Event::TextEntered>()) 
                {
                    if (textEvent->unicode == 8) // Backspace
                    {  
                        if (focused_field == 0 && !world_name_input.empty()) world_name_input.pop_back();    
                        else if (focused_field == 1 && !player_name_input.empty())  player_name_input.pop_back(); 
                        else if (focused_field == 3 && !seed_input.empty())  seed_input.pop_back();
                           
                        error_message = "";
                    }
                    else if (textEvent->unicode >= 32 && textEvent->unicode < 128) 
                    {
                        char c = (char)textEvent->unicode;
                        
                        // === LÍMITES DE CARACTERES ===
                        if (focused_field == 0 && (int)world_name_input.size() < config::MAX_WORLD_NAME_LENGTH)   
                        {
                            world_name_input += c;
                        }
                        else if (focused_field == 1 && (int)player_name_input.size() < config::MAX_PLAYER_NAME_LENGTH)  
                        {
                            player_name_input += c;
                        }
                        else if (focused_field == 3 && isdigit(c) && (int)seed_input.size() < config::MAX_SEED_LENGTH)        
                        {
                            seed_input += c;
                        }
                        error_message = "";
                    }
                }               
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) 
                {
                    if (key->code == sf::Keyboard::Key::Escape) 
                    {
                        state = AppState::MAIN_MENU;
                        selected_option = 0;
                    }
                    else if (key->code == sf::Keyboard::Key::Up)  move_focus(-1); 
                    else if (key->code == sf::Keyboard::Key::Down)  move_focus(1);
                    else if (key->code == sf::Keyboard::Key::Left) 
                    {
                        // Left: ciclar valor del campo (solo en campos de selección)
                        if (focused_field == 2) 
                        {
                            int d = ((int)selected_difficulty + 2) % 3;
                            selected_difficulty = (Difficulty)d;
                        } 
                        else if (focused_field == 4) 
                        {
                            int l = ((int)selected_layout + 3) % 4;
                            selected_layout = (LayoutStyle)l;
                        } 
                        else if (focused_field == 5) 
                        {
                            int c = ((int)selected_connection + 3) % 4;
                            selected_connection = (ConnectionStyle)c;
                        }
                    }
                    else if (key->code == sf::Keyboard::Key::Right) 
                    {
                        // Right: ciclar valor del campo (solo en campos de selección)
                        if (focused_field == 2) 
                        {
                            int d = ((int)selected_difficulty + 1) % 3;
                            selected_difficulty = (Difficulty)d;
                        } 
                        else if (focused_field == 4) 
                        {
                            int l = ((int)selected_layout + 1) % 4;
                            selected_layout = (LayoutStyle)l;
                        } 
                        else if (focused_field == 5) 
                        {
                            int c = ((int)selected_connection + 1) % 4;
                            selected_connection = (ConnectionStyle)c;
                        }
                    }
                    else if (key->code == sf::Keyboard::Key::F) 
                    {
                        show_advanced = !show_advanced;
                        if (!is_field_visible(focused_field)) focused_field = 0;
                          
                    }
                    else if (key->code == sf::Keyboard::Key::Enter) 
                    {
                        // Enter = "aceptar / confirmar"
                        if (focused_field == 7) 
                        {
                            // Botón Iniciar juego → validar y pasar a selección de personaje
                            if (world_name_input.empty()) 
                            {
                                error_message = "El nombre del mundo no puede estar vacio";
                            } 
                            else if (save_mgr.world_name_exists(world_name_input)) 
                            {
                                error_message = "Ya existe un mundo con ese nombre";
                            } 
                            else if (!seed_input.empty() && seed_input.size() > 0) 
                            {
                                // Verificar que la semilla es parseable (defensa extra)
                                try 
                                {
                                    unsigned long test = std::stoul(seed_input);
                                    if (test > 4294967295UL) 
                                    {
                                        error_message = "La semilla es demasiado grande";
                                    } 
                                    else 
                                    {
                                        pending_params.world_name = world_name_input;
                                        pending_params.player_name = player_name_input.empty() ? "Sonador" : player_name_input;
                                        pending_params.seed = (unsigned int)test;
                                        pending_params.layout = selected_layout;
                                        pending_params.connection = selected_connection;
                                        pending_params.difficulty = selected_difficulty;
                                        pending_params.story_enabled = selected_story_enabled; 
                                        
                                        current_save_filename = SaveManager::sanitize_name(world_name_input);
                                        char_select_index = 0;
                                        state = AppState::CHARACTER_SELECT;
                                    }
                                } 
                                catch (...) 
                                {
                                    error_message = "Semilla invalida";
                                }
                            } 
                            else 
                            {
                                // Sin semilla → aleatoria
                                pending_params.world_name = world_name_input;
                                pending_params.player_name = player_name_input.empty() ? "Sonador" : player_name_input;
                                pending_params.seed = (unsigned int)std::time(nullptr);
                                pending_params.layout = selected_layout;
                                pending_params.connection = selected_connection;
                                pending_params.difficulty = selected_difficulty;
                                pending_params.story_enabled = selected_story_enabled; 
                                
                                current_save_filename = SaveManager::sanitize_name(world_name_input);
                                char_select_index = 0;
                                state = AppState::CHARACTER_SELECT;
                            }
                        }
                        else if (focused_field == 6) 
                        {
                            // Toggle historia ON/OFF
                            selected_story_enabled = !selected_story_enabled;
                        }
                        else 
                        {
                            // En campo de texto o de selección → mover al siguiente
                            // (los textos se editan en vivo con las teclas normales)
                            move_focus(1);
                        }
                    }
                }
            }
            else if (state == AppState::LOAD_GAME_MENU) 
            {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) 
                {
                    if (key->code == sf::Keyboard::Key::Escape) 
                    {
                        state = AppState::MAIN_MENU;
                        selected_option = 0;
                    }
                    if (key->code == sf::Keyboard::Key::Up && load_selected > 0) 
                    {
                        load_selected--;
                    }
                    if (key->code == sf::Keyboard::Key::Down && load_selected < (int)load_saves_cache.size() - 1) 
                    {
                        load_selected++;
                    }
                    if (key->code == sf::Keyboard::Key::Delete && !load_saves_cache.is_empty()) 
                    {
                        std::string to_delete = load_saves_cache[load_selected].filename;
                        save_mgr.delete_save(to_delete);
                        load_saves_cache = save_mgr.list_saves();
                        if (load_selected >= (int)load_saves_cache.size() && load_selected > 0) 
                        {
                            load_selected--;
                        }
                    }
                    if (key->code == sf::Keyboard::Key::Enter && !load_saves_cache.is_empty()) 
                    {
                        current_save_filename = load_saves_cache[load_selected].filename;
                        GameSaveData data;
                        if (save_mgr.load_game(current_save_filename, data)) 
                        {
                            game.load_from_save(data);
                            state = AppState::PLAYING;
                        }
                    }
                }
            }
            else if (state == AppState::PLAYING) 
            {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) 
                {
                    if (game.is_death_screen()) // === Pantalla de muerte ===
                    {
                        if (key->code == sf::Keyboard::Key::E) 
                        {
                            if (game.is_game_over()) 
                            {
                                state = AppState::MAIN_MENU;
                                selected_option = 0;
                            } 
                            else 
                            {
                                game.continue_after_death();
                            }
                        }
                        continue;
                    }
                    if (game.is_victory_screen()) // === Pantalla de victoria ===
                    {
                        if (key->code == sf::Keyboard::Key::E) 
                        {
                            // En cinemática (victory_timer < 8): saltar a pantalla final
                            // En pantalla final (victory_timer >= 8): volver al menú
                            // El método skip_victory_cinematic() ya valida los timers.
                            if (game.is_victory_cinematic_skippable()) 
                            {
                                game.skip_victory_cinematic();
                            } 
                            else if (game.is_victory_final_screen()) 
                            {
                                state = AppState::MAIN_MENU;
                                selected_option = 0;
                            }
                        }
                        continue;
                    }
                    
                    if (game.is_dialog_open()) // === Dialogo ===
                    {
                        if (key->code == sf::Keyboard::Key::E) 
                        {
                            game.dialog_advance();
                        }
                        continue;
                    }

                    if (game.is_crafting_open()) 
                    {
                        if (key->code == sf::Keyboard::Key::Tab)   game.toggle_hub_tab();
                        if (key->code == sf::Keyboard::Key::Up)    game.craft_navigate(-1);
                        if (key->code == sf::Keyboard::Key::Down)  game.craft_navigate(1);
                        if (key->code == sf::Keyboard::Key::Left)  game.craft_navigate(-1);
                        if (key->code == sf::Keyboard::Key::Right) game.craft_navigate(1);
                        if (key->code == sf::Keyboard::Key::Enter) game.craft_confirm();
                        if (key->code == sf::Keyboard::Key::C)     game.toggle_crafting();
                        if (key->code == sf::Keyboard::Key::Escape) game.toggle_crafting();
                        if (key->code == sf::Keyboard::Key::X)     game.handle_delete();
                        if (key->code == sf::Keyboard::Key::T)     game.handle_transfer();
                        continue;
                    }

                    // === Combate ===
                    if (key->code == sf::Keyboard::Key::Space) 
                    {
                        game.handle_attack();
                    }

                    if (key->code == sf::Keyboard::Key::Escape) state = AppState::PAUSED;
                    if (key->code == sf::Keyboard::Key::M) game.toggle_big_map();
                    if (key->code == sf::Keyboard::Key::E) game.handle_interact();
                    if (key->code == sf::Keyboard::Key::F) game.handle_eat();
                    if (key->code == sf::Keyboard::Key::C) game.toggle_crafting();    
                }
            }
            else if (state == AppState::PAUSED) 
            {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) 
                {
                    if (key->code == sf::Keyboard::Key::Up && selected_option > 0) selected_option--;
                    if (key->code == sf::Keyboard::Key::Down && selected_option < 3) selected_option++;
                    if (key->code == sf::Keyboard::Key::Escape) state = AppState::PLAYING;
                    if (key->code == sf::Keyboard::Key::Enter) 
                    {
                        if (selected_option == 0) 
                        {
                            state = AppState::PLAYING;
                        } 
                        else if (selected_option == 1) 
                        {
                            save_mgr.save_game(current_save_filename, game.get_save_data());
                        } 
                        else if (selected_option == 2) 
                        {
                            save_mgr.save_game(current_save_filename, game.get_save_data());
                            state = AppState::MAIN_MENU;
                            selected_option = 0;
                        } 
                        else if (selected_option == 3) 
                        {
                            state = AppState::MAIN_MENU;
                            selected_option = 0;
                        }
                    }
                }
            }
            else if (state == AppState::CHARACTER_SELECT) 
            {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) 
                {
                    if (key->code == sf::Keyboard::Key::Left) char_select_index = 0;
                    if (key->code == sf::Keyboard::Key::Right) char_select_index = 1;
                    if (key->code == sf::Keyboard::Key::Escape) 
                    {
                        state = AppState::NEW_GAME_MENU;
                    }
                    if (key->code == sf::Keyboard::Key::Enter) 
                    {
                        pending_params.character = (CharacterType)char_select_index;
                        game.start_new_game(pending_params);
                        save_mgr.save_game(current_save_filename, game.get_save_data());
                        state = AppState::PLAYING;
                    }
                }
            }
        }
        
        // Actualizar
        if (state == AppState::PLAYING) game.update(dt);
        
        // Dibujar
        window.clear(sf::Color(30, 30, 40));
        
        if (state == AppState::PLAYING) 
        {
            game.draw(window);
            game.draw_hud(window);
        } 
        else if (state == AppState::PAUSED) 
        {
            game.draw(window);
            window.setView(window.getDefaultView());
            sf::RectangleShape overlay(sf::Vector2f(config::WINDOW_WIDTH, config::WINDOW_HEIGHT));
            overlay.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(overlay);
            
            sf::Text pause_text(font, "", 24);
            pause_text.setPosition(sf::Vector2f(100, 100));
            std::string t = "=== PAUSA ===\n\n";
            t += (selected_option == 0 ? "> " : "  ") + std::string("Continuar\n");
            t += (selected_option == 1 ? "> " : "  ") + std::string("Guardar\n");
            t += (selected_option == 2 ? "> " : "  ") + std::string("Guardar y Salir\n");
            t += (selected_option == 3 ? "> " : "  ") + std::string("Salir sin Guardar\n");
            pause_text.setString(t);
            window.draw(pause_text);
        } 
        else 
        {
            sf::Text menu_text(font, "", 24);
            menu_text.setPosition(sf::Vector2f(100, 100));
            
            if (state == AppState::MAIN_MENU) 
            {
                std::string m = "=== NIGHT TALES ===\n\n";
                m += (selected_option == 0 ? "> " : "  ") + std::string("Nueva Partida\n");
                m += (selected_option == 1 ? "> " : "  ") + std::string("Cargar Partida\n");
                m += (selected_option == 2 ? "> " : "  ") + std::string("Opciones\n");
                m += (selected_option == 3 ? "> " : "  ") + std::string("Salir\n");
                menu_text.setString(m);
            } 
            else if (state == AppState::NEW_GAME_MENU) 
            {
                std::string m = "=== NUEVA PARTIDA ===\n\n";
                
                // Nombre del mundo
                m += (focused_field == 0 ? "> " : "  ");
                m += "Nombre del mundo:   " + world_name_input + (focused_field == 0 ? "_" : "") + "\n";
                
                // Nombre del jugador
                m += (focused_field == 1 ? "> " : "  ");
                std::string disp_player = player_name_input.empty() ? "(Sonador)" : player_name_input;
                m += "Nombre del jugador: " + disp_player + (focused_field == 1 ? "_" : "") + "\n";
                
                // Dificultad
                m += (focused_field == 2 ? "> " : "  ");
                const auto& diff_cfg = get_difficulty_config(selected_difficulty);
                m += "Dificultad: " + std::string(diff_cfg.name) + " (" + std::to_string(diff_cfg.lives) + " vidas)";
                if (focused_field == 2) m += "   [< >]";
                m += "\n\n";
                
                // Opciones avanzadas
                if (show_advanced) 
                {
                    m += "--- Opciones avanzadas ---\n\n";
                    
                    m += (focused_field == 3 ? "> " : "  ");
                    m += "Semilla (vacio=random): " + seed_input + (focused_field == 3 ? "_" : "") + "\n";
                    
                    m += (focused_field == 4 ? "> " : "  ");
                    m += "Layout:   " + layout_to_string(selected_layout);
                    if (focused_field == 4) m += "   [< >]";
                    m += "\n";
                    
                    m += (focused_field == 5 ? "> " : "  ");
                    if (selected_layout == LayoutStyle::HEX_GRID) {
                        m += "Conexion: Rejilla automatica (forzada)";
                    } 
                    else 
                    {
                        m += "Conexion: " + connection_to_string(selected_connection);
                        if (focused_field == 5) m += "   [< >]";
                    }
                    m += "\n";
                    
                    m += (focused_field == 6 ? "> " : "  ");
                    m += std::string("Historia: ") + (selected_story_enabled ? "ON" : "OFF");
                    if (focused_field == 6) m += "   [ENTER para cambiar]";
                    m += "\n\n";
                }
                
                // Botón iniciar (campo 7)
                m += (focused_field == 7 ? "> [ Iniciar juego ]\n" : "  [ Iniciar juego ]\n");
                
                // Error
                if (!error_message.empty()) m += "\n⚠ " + error_message + "\n";
                
                // Footer
                m += "\n[F] " + std::string(show_advanced ? "menos" : "mas") + " opciones   [ESC] volver   [ENTER] confirmar";

                menu_text.setString(m);
            }
            else if (state == AppState::LOAD_GAME_MENU) 
            {
                std::string m = "=== CARGAR PARTIDA ===\n\n";
                if (load_saves_cache.is_empty()) 
                {
                    m += "No hay partidas guardadas\n";
                } 
                else 
                {
                    for (int i = 0; i < (int)load_saves_cache.size(); ++i) 
                    {
                        const auto& s = load_saves_cache[i];
                        m += (i == load_selected ? "> " : "  ") + s.world_name;
                        m += "  [Seed: " + std::to_string(s.seed) + "]\n";
                    }
                }
                m += "\n↑↓ navegar, ENTER cargar, DEL borrar, ESC volver";
                menu_text.setString(m);
            }
            else if (state == AppState::CHARACTER_SELECT) 
            {
                sf::Text title(font, "=== ELIGE TU PERSONAJE ===", 28);
                title.setPosition(sf::Vector2f(400, 50));
                window.draw(title);
    
                // Dos cartas
                for (int i = 0; i < 2; ++i) 
                {
                    CharacterType type = (CharacterType)i;
                    const auto& def = get_character_def(type);
        
                    float x = config::WINDOW_WIDTH * 0.15f + i * (config::WINDOW_WIDTH * 0.4f);
                    float y = config::WINDOW_HEIGHT * 0.2f;
        
                    // Fondo de la carta
                    sf::RectangleShape card(sf::Vector2f(400, 450));
                    card.setPosition(sf::Vector2f(x, y));
                    card.setFillColor(i == char_select_index ? sf::Color(50, 50, 80) : sf::Color(30, 30, 40));
                    card.setOutlineColor(i == char_select_index ? sf::Color::Yellow : sf::Color(100, 100, 100));
                    card.setOutlineThickness(4.0f);
                    window.draw(card);
        
                    // Nombre
                    sf::Text name(font, def.name, 32);
                    name.setFillColor(def.color);
                    name.setPosition(sf::Vector2f(x + 20, y + 20));
                    window.draw(name);
        
                    // Descripción
                    sf::Text desc(font, def.description, 14);
                    desc.setFillColor(sf::Color(220, 220, 220));
                    desc.setPosition(sf::Vector2f(x + 20, y + 70));
                    window.draw(desc);
        
                    // Stats
                    std::string stats_str = 
                    "Vida: " + std::to_string((int)def.max_health) + " HP\n\n" +
                    "Cordura: " + std::to_string((int)def.max_sanity) + "\n\n" +
                    "Velocidad: x" + std::to_string(def.speed_mult).substr(0, 4) + "\n\n" +
                    "Escalada: " + (def.climb_speed_mult >= 2.0f ? "Rapida (x2)" : "Normal") + "\n\n" +
                    "Recoleccion: +" + std::to_string(def.harvest_bonus) + "\n\n" +
                    "Inventario: " + std::to_string(def.inventory_slots) + " slots\n\n" +
                    "Habilidad: " + std::string(get_ability_description(def.ability));
        
                    sf::Text stats_text(font, stats_str, 16);
                    stats_text.setFillColor(sf::Color::White);
                    stats_text.setPosition(sf::Vector2f(x + 20, y + 150));
                    window.draw(stats_text);
                }
    
                sf::Text hint(font, "← → para elegir, ENTER para confirmar, ESC para volver", 16);
                hint.setPosition(sf::Vector2f(400, 650));
                window.draw(hint);
            }
            if (state != AppState::CHARACTER_SELECT) window.draw(menu_text);
        }
        window.display();
    }
    return 0;
}