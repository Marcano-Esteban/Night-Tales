#pragma once
#include "sprite_sheet.hpp"
#include <map.hpp>   // Designar::TreeMap
#include <string>

class SpriteSheetManager {
private:
    // Guardamos punteros para evitar copias de sf::Texture
    Designar::TreeMap<std::string, SpriteSheet*> sheets;
    bool owns_sheets = true;  // Para saber si debemos liberar memoria

public:
    SpriteSheetManager() = default;
    ~SpriteSheetManager();

    // No copiable (los punteros se liberarían dos veces)
    SpriteSheetManager(const SpriteSheetManager&) = delete;
    SpriteSheetManager& operator=(const SpriteSheetManager&) = delete;

    // Carga todos los .sheet de una carpeta
    void load_folder(const std::string& folder);

    // Carga un sheet individual
    bool load_sheet(const std::string& sheet_path);

    // Obtener un sheet por nombre (nullptr si no existe)
    SpriteSheet* get(const std::string& name);
    const SpriteSheet* get(const std::string& name) const;

    // ¿Existe?
    bool has(const std::string& name) const;
};