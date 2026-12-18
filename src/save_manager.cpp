#include "../include/save_manager.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <sys/stat.h>

namespace fs = std::filesystem;
 
SaveManager::SaveManager(const std::string& dir) : saves_dir(dir) 
{
    std::filesystem::create_directories(saves_dir);  // Multiplataforma
}

std::string SaveManager::get_path(const std::string& filename) const 
{
    std::filesystem::path p(saves_dir);
    p /= (filename + ".save");
    return p.string();
}

std::string SaveManager::sanitize_name(const std::string& name) 
{
    std::string result;
    for (char c : name) 
    {
        if (std::isalnum((unsigned char)c) || c == '-' || c == '_') 
        {
            result += c;
        } 
        else if (c == ' ') 
        {
            result += '_';
        }
        // Cualquier otro carácter (acentos, símbolos) se descarta
    }
    if (result.empty()) result = "mundo_sin_nombre";
    return result;
}

bool SaveManager::world_name_exists(const std::string& world_name) const 
{
    auto saves = list_saves();
    for (const auto& s : saves) 
    {
        if (s.world_name == world_name) return true;
    }
    return false;
}

bool SaveManager::delete_save(const std::string& filename) 
{
    return std::filesystem::remove(get_path(filename));
}

Designar::DynArray<SaveSlotInfo> SaveManager::list_saves() const 
{
    Designar::DynArray<SaveSlotInfo> saves;
    if (!fs::exists(saves_dir)) return saves;

    for (const auto& entry : fs::directory_iterator(saves_dir)) 
    {
        if (entry.path().extension() != ".save") continue;

        SaveSlotInfo info;
        info.filename = entry.path().stem().string();

        std::ifstream file(entry.path());
        if (!file.is_open()) continue;

        std::string line;
        while (std::getline(file, line)) 
        {
            if (line.find("name=") == 0) info.world_name = line.substr(5);
            if (line.find("seed=") == 0) info.seed = std::stoul(line.substr(5));
            if (line.find("last_played=") == 0) info.last_played = std::stoll(line.substr(12));
            if (line.find("game_time=") == 0) info.game_time = std::stof(line.substr(10));
            if (line.find("playtime=") == 0) info.playtime_seconds = std::stof(line.substr(9));
        }
        saves.append(info);
    }

    // Ordenar por last_played (más reciente primero)
    std::sort(saves.begin(), saves.end(),
        [](const SaveSlotInfo& a, const SaveSlotInfo& b) {
            return a.last_played > b.last_played;
        });
    return saves;
}

bool SaveManager::save_game(const std::string& filename, const GameSaveData& data) const 
{
    std::ofstream file(get_path(filename));
    if (!file.is_open()) return false;

    file << "[WORLD]\n";
    file << "name=" << data.world_name << "\n";
    file << "player_name=" << data.player_name << "\n"; 
    file << "seed=" << data.seed << "\n";
    file << "layout=" << data.layout_style << "\n";           
    file << "connection=" << data.connection_style << "\n";
    file << "current_island=" << data.current_island_id << "\n";
    file << "game_time=" << data.time_of_day << "\n";
    file << "playtime=" << data.playtime_seconds << "\n";
    file << "last_played=" << data.last_played << "\n";
    file << "character=" << data.character_type << "\n";
    file << "difficulty=" << data.difficulty << "\n";
    file << "current_lives=" << data.current_lives << "\n"; 
    file << "story_enabled=" << (data.story_enabled ? "1" : "0") << "\n"; 
    file << "eco_introduced=" << (data.eco_introduced ? "1" : "0") << "\n"; 
    file << "temples_unlocked=" << (data.temples_unlocked ? "1" : "0") << "\n";
    file << "portal_dialogue_seen=" << (data.portal_dialogue_seen ? "1" : "0") << "\n";

    file << "[PLAYER]\n";
    file << "pos_x=" << data.player_position.x << "\n";
    file << "pos_y=" << data.player_position.y << "\n";
    file << "health=" << data.player_health << "\n"; 
    file << "hunger=" << data.player_hunger << "\n";  
    file << "sanity=" << data.player_sanity << "\n"; 
    file << "inventory=";
    for (int i = 0; i < data.player_inventory.size(); ++i) 
    {
        const auto& s = data.player_inventory[i];
        if (i > 0) file << ";";
        file << (int)s.type << ":" << s.quantity;
    }
    file << "\n";

    file << "[BACKPACK]\n";
    file << "tools=" << (data.backpack_has_pickaxe ? "1" : "0") << ","
         << (data.backpack_has_knife ? "1" : "0") << ","
         << (data.backpack_has_spear ? "1" : "0") << "\n";
    file << "gems=" << data.backpack_gems_red << "," 
         << data.backpack_gems_green << "," 
         << data.backpack_gems_blue << "\n";
    file << "slots=";
    for (int i = 0; i < data.backpack_free_slots.size(); ++i) 
    {
        const auto& s = data.backpack_free_slots[i];
        if (i > 0) file << ";";
        file << (int)s.type << ":" << s.quantity;
    }
    file << "\n";

    file << "[ISLANDS]\n";
    for (const auto& isla : data.islands) 
    {
        file << "island=" << isla.id << "," << (isla.explorada ? "1" : "0") << ",";
        for (int i = 0; i < isla.deltas.size(); ++i) 
        {
            const auto& d = isla.deltas[i];
            if (i > 0) file << ";";
            file << d.prop_index << ":" << (int)d.state << ":" << d.respawn_at_playtime;
        }
        file << "\n";
        file << "boss=" << isla.id << "," << (isla.boss_defeated ? "1" : "0") << "\n";
    }

    file << "[PORTALS]\n";
    for (const auto& isla : data.islands) 
    {
        for (const auto& ps : isla.portals) 
        {
            file << "portal=" << isla.id << "," << ps.destino_id << ","
                 << (ps.active ? "1" : "0") << "," << ps.expires_at << "\n";
        }
    }

    file << "[FLOWERS]\n";
    for (const auto& f : data.dream_flowers) 
    {
        file << "flower=" << f.island_id << "," << f.pos_x << "," << f.pos_y 
             << "," << (f.collected ? "1" : "0") << "," << f.respawn_at << "\n";
    }
    return true;
}

bool SaveManager::load_game(const std::string& filename, GameSaveData& out) const 
{
    std::ifstream file(get_path(filename));
    if (!file.is_open()) return false;

    std::string line;
    while (std::getline(file, line)) 
    {
        if (line.find("name=") == 0) out.world_name = line.substr(5);
        if (line.find("player_name=") == 0) out.player_name = line.substr(12);  
        if (line.find("seed=") == 0) out.seed = std::stoul(line.substr(5));
        if (line.find("layout=") == 0) out.layout_style = std::stoi(line.substr(7));
        if (line.find("connection=") == 0) out.connection_style = std::stoi(line.substr(11)); 
        if (line.find("current_island=") == 0) out.current_island_id = std::stoi(line.substr(15));
        if (line.find("game_time=") == 0) out.time_of_day = std::stof(line.substr(10));
        if (line.find("playtime=") == 0) out.playtime_seconds = std::stof(line.substr(9));

        if (line.find("pos_x=") == 0) out.player_position.x = std::stof(line.substr(6));
        if (line.find("pos_y=") == 0) out.player_position.y = std::stof(line.substr(6));
        if (line.find("health=") == 0) out.player_health = std::stof(line.substr(7)); 
        if (line.find("hunger=") == 0) out.player_hunger = std::stof(line.substr(7)); 
        if (line.find("sanity=") == 0) out.player_sanity = std::stof(line.substr(7));
        if (line.find("character=") == 0) out.character_type = std::stoi(line.substr(10));
        if (line.find("difficulty=") == 0) out.difficulty = std::stoi(line.substr(11));  
        if (line.find("current_lives=") == 0) out.current_lives = std::stoi(line.substr(14));
        if (line.find("story_enabled=") == 0) out.story_enabled = (line.substr(14) == "1");
        if (line.find("eco_introduced=") == 0) out.eco_introduced = (line.substr(15) == "1");
        if (line.find("temples_unlocked=") == 0) out.temples_unlocked = (line.substr(17) == "1");
        if (line.find("portal_dialogue_seen=") == 0) out.portal_dialogue_seen = (line.substr(21) == "1");

        if (line.find("island=") == 0) 
        {
            std::string payload = line.substr(7);
            auto c1 = payload.find(',');
            auto c2 = payload.find(',', c1 + 1);

            IslandSaveData isla;
            isla.id = std::stoi(payload.substr(0, c1));
            isla.explorada = (payload.substr(c1 + 1, c2 - c1 - 1) == "1");

            std::string deltas_str = payload.substr(c2 + 1);
            std::stringstream ss(deltas_str);
            std::string item;
            while (std::getline(ss, item, ';')) 
            {
                if (item.empty()) continue;
                auto d1 = item.find(':');
                auto d2 = item.find(':', d1 + 1);
                PropDelta d;
                d.prop_index = std::stoi(item.substr(0, d1));
                d.state = (PropState)std::stoi(item.substr(d1 + 1, d2 - d1 - 1));
                d.respawn_at_playtime = std::stof(item.substr(d2 + 1));
                isla.deltas.append(d);
            }
            out.islands.append(isla);
        }

        if (line.find("portal=") == 0) 
        {
            std::string payload = line.substr(7);
            std::stringstream ss(payload);
            std::string item;
            int from_id = 0, to_id = 0;
            bool active = false;
            float expires = 0.0f;
            if (std::getline(ss, item, ',')) from_id = std::stoi(item);
            if (std::getline(ss, item, ',')) to_id = std::stoi(item);
            if (std::getline(ss, item, ',')) active = (item == "1");
            if (std::getline(ss, item, ',')) expires = std::stof(item);
            
            for (auto& isla : out.islands) 
            {
                if (isla.id == from_id) 
                {
                    PortalSave ps;
                    ps.destino_id = to_id;
                    ps.active = active;
                    ps.expires_at = expires;
                    isla.portals.append(ps);
                    break;
                }
            }
        }

        if (line.find("inventory=") == 0) 
        {
            std::string payload = line.substr(10);
            std::stringstream ss(payload);
            std::string item;
            while (std::getline(ss, item, ';')) 
            {
                if (item.empty()) continue;
                auto c = item.find(':');
                InventorySlot slot;
                slot.type = (ItemType)std::stoi(item.substr(0, c));
                slot.quantity = std::stoi(item.substr(c + 1));
                out.player_inventory.append(slot);
            }
        }

        if (line.find("flower=") == 0) 
        {
            std::string payload = line.substr(7);
            std::stringstream ss(payload);
            std::string item;
            DreamFlowerSave f;
            if (std::getline(ss, item, ',')) f.island_id = std::stoi(item);
            if (std::getline(ss, item, ',')) f.pos_x = std::stof(item);
            if (std::getline(ss, item, ',')) f.pos_y = std::stof(item);
            if (std::getline(ss, item, ',')) f.collected = (item == "1");
            if (std::getline(ss, item, ',')) f.respawn_at = std::stof(item);
            out.dream_flowers.append(f);
        }

        if (line.find("boss=") == 0) 
        {
            std::string payload = line.substr(5);
            std::stringstream ss(payload);
            std::string item;
            int island_id = 0;
            bool defeated = false;
            if (std::getline(ss, item, ',')) island_id = std::stoi(item);
            if (std::getline(ss, item, ',')) defeated = (item == "1");
            
            for (auto& isla : out.islands) 
            {
                if (isla.id == island_id) 
                {
                    isla.boss_defeated = defeated;
                    break;
                }
            }
        }

        if (line.find("tools=") == 0) 
        {
            std::stringstream ss(line.substr(6));
            std::string tok;
            int i = 0;
            while (std::getline(ss, tok, ',') && i < 3) 
            {
                bool v = (tok == "1");
                if (i == 0) out.backpack_has_pickaxe = v;
                if (i == 1) out.backpack_has_knife = v;
                if (i == 2) out.backpack_has_spear = v;
                i++;
            }
        }

        if (line.find("gems=") == 0) 
        {
            std::stringstream ss(line.substr(5));
            std::string tok;
            int i = 0;
            while (std::getline(ss, tok, ',') && i < 3) 
            {
                int v = 0;
                try { v = std::stoi(tok); } catch (...) { v = 0; }
                if (i == 0) out.backpack_gems_red = v;
                if (i == 1) out.backpack_gems_green = v;
                if (i == 2) out.backpack_gems_blue = v;
                i++;
            }
        }

        if (line.find("slots=") == 0) 
        {
            std::string payload = line.substr(6);
            std::stringstream ss(payload);
            std::string item;
            while (std::getline(ss, item, ';')) 
            {
                if (item.empty()) continue;
                auto c = item.find(':');
                InventorySlot slot;
                slot.type = (ItemType)std::stoi(item.substr(0, c));
                slot.quantity = std::stoi(item.substr(c + 1));
                out.backpack_free_slots.append(slot);
            }
        }
    }
    return true;
}