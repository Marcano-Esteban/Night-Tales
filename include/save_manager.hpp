#pragma once
#include <array.hpp>
#include <string>
#include <ctime>
#include <SFML/System/Vector2.hpp>
#include "inventory.hpp" 
#include "prop.hpp"

struct PortalSave 
{
    int destino_id = -1;
    bool active = false;
    float expires_at = 0.0f;
};

struct IslandSaveData 
{
    int id;
    bool explorada;
    Designar::DynArray<PropDelta> deltas;
    Designar::DynArray<PortalSave> portals; 
    bool boss_defeated = false;
};

struct DreamFlowerSave 
{
    int island_id = -1;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    bool collected = false;
    float respawn_at = 0.0f;
};

struct GameSaveData 
{
    std::string world_name;
    std::string player_name = "Sonador"; 
    unsigned int seed = 0;
    int current_island_id = 0;
    float time_of_day = 0.25f;
    float playtime_seconds = 0.0f;
    long long last_played = 0;
    sf::Vector2f player_position = {0.0f, 0.0f};

    float player_health = -1.0f; 
    float player_hunger = -1.0f; 
    float player_sanity = -1.0f; 

    Designar::DynArray<IslandSaveData> islands;
    Designar::DynArray<InventorySlot> player_inventory;
    int layout_style = 0;
    int connection_style = 0;
    int character_type = 0; 
    int difficulty = 1;
    int current_lives = 3; 
    bool story_enabled = true;
    bool eco_introduced = false; 
    bool temples_unlocked = false;
    bool portal_dialogue_seen = false; 

    bool backpack_has_pickaxe = false;
    bool backpack_has_knife = false;
    bool backpack_has_spear = false;
    
    int backpack_gems_red = 0;
    int backpack_gems_green = 0;
    int backpack_gems_blue = 0;
    Designar::DynArray<InventorySlot> backpack_free_slots;
    
    Designar::DynArray<DreamFlowerSave> dream_flowers;
};

struct SaveSlotInfo 
{
    std::string filename;      // Sin ".save" (ej: "Mi_Mundo")
    std::string world_name;    // Como lo escribió el jugador ("Mi Mundo")
    long long last_played = 0;
    float game_time = 0.0f;
    float playtime_seconds = 0.0f;
    unsigned int seed = 0;
};

class SaveManager 
{
public:
    SaveManager(const std::string& dir = "saves/");

    Designar::DynArray<SaveSlotInfo> list_saves() const;
    bool world_name_exists(const std::string& world_name) const;
    bool delete_save(const std::string& filename);
    std::string get_path(const std::string& filename) const;

    bool save_game(const std::string& filename, const GameSaveData& data) const;
    bool load_game(const std::string& filename, GameSaveData& out_data) const;

    // Convierte "Mi Mundo" → "Mi_Mundo"
    static std::string sanitize_name(const std::string& name);

private:
    std::string saves_dir;
};