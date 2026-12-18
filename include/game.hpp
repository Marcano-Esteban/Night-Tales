#pragma once

#include <SFML/Graphics/RenderTexture.hpp>
#include <optional>
#include <cstdint>
#include <string>
#include "config.hpp"
#include "world.hpp"
#include "player.hpp"
#include "save_manager.hpp"
#include "sprite_sheet_manager.hpp"
#include "crafting.hpp" 
#include "difficulty.hpp"
#include "backpack.hpp"

struct NewGameParams 
{
    std::string world_name;
    std::string player_name = "Sonador";
    unsigned int seed = 0;
    LayoutStyle layout = LayoutStyle::CENTER_RADIAL;
    ConnectionStyle connection = ConnectionStyle::RINGS;
    CharacterType character = CharacterType::MANGA;
    Difficulty difficulty = Difficulty::NORMAL;
    bool story_enabled = true; 
};



class Game 
{
private:
    World world;
    Designar::DynArray<player> players;
    Island* current_island = nullptr;
    SpriteSheetManager sprites; 
    
    sf::View camera;
    float zoom = 1.0f;
    
    bool is_transitioning = false;
    float transition_timer = 0.0f;
    Island* target_island = nullptr;
    sf::Vector2f target_spawn;
    
    float time_of_day = 0.25f;
    float day_duration_seconds = config::DAY_DURATION_SECONDS;
    float playtime = 0.0f;

    CraftingManager crafting;
    bool show_crafting = false;
    int craft_selected = 0;
    
    unsigned int current_seed = 0;
    std::string current_world_name;
    
    sf::RectangleShape fade_rect;
    std::optional<sf::Text> info_text;
    sf::Font* font = nullptr;
    
    // Minimapa y mapa grande
    sf::View minimap_view;
    bool show_big_map = false;
    
    void draw_map(sf::RenderWindow& window, bool fullscreen);
    Prop* find_interactable_prop();
    bool find_interactable_portal(Island** out_target, sf::Vector2f* out_spawn, Conexion** out_conn = nullptr);

    void draw_inventory_hud(sf::RenderWindow& window);
    void draw_stats_hud(sf::RenderWindow& window);
    void draw_interaction_prompt(sf::RenderWindow& window);

    LayoutStyle current_layout = LayoutStyle::PARENT_RADIAL;
    ConnectionStyle current_connection = ConnectionStyle::TREE_SHORTCUTS;

    CharacterType current_character = CharacterType::MANGA;
    std::string player_name = "Sonador";                    
    Difficulty current_difficulty = Difficulty::NORMAL;
    bool current_story_enabled = true;  
    bool temples_unlocked = false;       
    bool portal_dialogue_seen = false;   
    
    // === vidas y muerte ===
    enum class DeathPhase { NONE, SHOWING, GAME_OVER };
    int current_lives = 3;
    DeathPhase death_phase = DeathPhase::NONE;
    float death_timer = 0.0f;

    bool victory_phase = false;  
    float victory_timer = 0.0f;

    // === diálogo ===
    bool dialog_open = false;
    int dialog_index = 0;
    Designar::DynArray<std::string> dialog_lines;
    std::string dialog_speaker = "ANCIANO";

    // === Pensamientos del jugador ===
    std::string thought_text;
    float thought_timer = 0.0f;
    Designar::DynArray<std::string> tired_messages;  
    int tired_message_index = 0;    
    std::string thought_speaker;        
    float eco_cooldown = 0.0f;     
    
    bool eco_introduced = false;      
    bool pending_eco_dialog = false; 

    struct DreamFlowerState {
        int island_id = -1;
        sf::Vector2f position = {0.0f, 0.0f};
        bool collected = false;
        float respawn_at_playtime = 0.0f;
    };
    Designar::DynArray<DreamFlowerState> dream_flowers;
    std::mt19937 flower_rng;

    Backpack backpack;
    int hub_tab = 0;              // 0 = Crafteo, 1 = Inventario
    int selected_hub_slot = 0;    // slot seleccionado en tab Inventario
    bool show_hub = false;        // reemplaza show_crafting (o renombra)



    void draw_clock(sf::RenderWindow& window);
    
    sf::RenderTexture minimap_texture;
    std::optional<sf::Sprite> minimap_sprite;
    void draw_map_content(sf::RenderTarget& target);

    // Helpers de acceso seguro al jugador principal
    player* get_primary_player() { return players.is_empty() ? nullptr : &players[0]; }
    const player* get_primary_player() const { return players.is_empty() ? nullptr : &players[0]; }
    void draw_dialog(sf::RenderWindow& window);   
    void build_elder_dialogue();     
    void draw_thoughts(sf::RenderWindow& window);           

    void draw_debug_overlays(sf::RenderWindow& window);
    void draw_crafting(sf::RenderWindow& window);
    void draw_death_screen(sf::RenderWindow& window);
    sf::Vector2f get_respawn_position();  
    void draw_victory_screen(sf::RenderWindow& window);  
    bool is_altar_activated() const;            
    
    void start_eco_first_dialog();                             
    void seed_dream_flowers();                             
    void inject_flowers_into_current_island();             
    void update_dream_flowers();                              
    Island* pick_flower_island();                            
    sf::Vector2f pick_flower_position(Island* island);       
    Designar::DynArray<std::string> wrap_text(const std::string& text,  unsigned int size,float max_width); 

    bool dialog_is_portal_explain = false;
    void start_portal_explain_dialog();

    bool is_hub_open() const { return show_hub; }
    bool is_hub_inventory_tab() const { return hub_tab == 1; }

public:
    Game();
    void init(sf::Font& f);
    
    void start_new_game(const NewGameParams& params);
    void load_from_save(const GameSaveData& data);
    GameSaveData get_save_data() const;
    
    void attach_sheets_to_world();
    void setup_player(sf::Vector2f spawn);
    
    void update(float dt);
    void draw_hud(sf::RenderWindow& window);
    void draw(sf::RenderWindow& window);
    void draw_day_night_overlay(sf::RenderWindow& window);
    void handle_eat();
    void handle_interact();
    void handle_attack();
    void handle_transfer();       // T: mueve item entre inventario y mochila
    void handle_delete();         // X: elimina item seleccionado
    void toggle_hub_tab();        // Tab: cambia entre Crafteo e Inventario
    float get_playtime() const { return playtime; }
    
    void toggle_big_map() { show_big_map = !show_big_map; }
    bool is_big_map_open() const { return show_big_map; }

    void toggle_crafting();
    bool is_crafting_open() const { return show_crafting; }
    void craft_navigate(int delta);
    void craft_confirm();
    CraftingManager& get_crafting() { return crafting; }
    
    bool is_story_enabled() const { return current_story_enabled; }
    float get_time_of_day() const { return time_of_day; }
    unsigned int get_seed() const { return current_seed; }
    std::string get_world_name() const { return current_world_name; }
    CharacterType get_character() const { return current_character; }
    sf::Vector2f get_player_position() const;
    const PlayerStats& get_stats() const;
    SpriteSheetManager& get_sprites() { return sprites; }
    const std::string& get_player_name() const { return player_name; }
    Difficulty get_difficulty() const { return current_difficulty; }
    int get_current_lives() const { return current_lives; }
    bool is_death_screen() const { return death_phase != DeathPhase::NONE; }
    bool is_game_over() const { return death_phase == DeathPhase::GAME_OVER; }
    void continue_after_death();

    bool is_victory_screen() const { return victory_phase; }
    void skip_victory_cinematic();
    bool is_victory_cinematic_skippable() const { return victory_phase && victory_timer >= 3.0f && victory_timer < 8.0f; }
    bool is_victory_final_screen() const { return victory_phase && victory_timer >= 8.0f; }
    
    bool is_dialog_open() const { return dialog_open; }   
    void dialog_advance();                               
    void push_thought(const std::string& text, const std::string& speaker = "");
    void push_tired_thought(); 
    bool is_night() const;                                      
    void push_eco_message(const std::string& text);      
};