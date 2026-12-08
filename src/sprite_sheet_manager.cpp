#include "../include/sprite_sheet_manager.hpp"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

SpriteSheetManager::~SpriteSheetManager() {
    if (!owns_sheets) return;
    
    // Liberar todos los sheets
    // Como TreeMap no tiene un iterador trivial, usamos una lista temporal
    // (Alternativa: recorrer el mapa con un iterador si TreeMap lo soporta)
    // Por ahora, asumimos que podemos recorrerlo con un for basado en rango
    // Si TreeMap no soporta begin()/end(), habría que adaptarlo.
    
    // Nota: Designar::TreeMap probablemente soporta begin()/end() como std::map.
    // Si no, habría que cambiar la estructura a Designar::DynArray de pares.
    
    // Si el compilador se queja, avísame y lo ajustamos.
    for (auto& par : sheets) {
        delete par.second;
    }
    sheets.clear();
}

void SpriteSheetManager::load_folder(const std::string& folder) {
    if (!fs::exists(folder)) {
        std::cerr << "[SpriteSheetManager] Carpeta no existe: " << folder << "\n";
        return;
    }
    
    int loaded = 0;
    for (const auto& entry : fs::directory_iterator(folder)) {
        if (entry.path().extension() == ".sheet") {
            if (load_sheet(entry.path().string())) {
                loaded++;
            }
        }
    }
    
    std::cout << "[SpriteSheetManager] Cargados " << loaded 
              << " sheets desde " << folder << "\n";
}

bool SpriteSheetManager::load_sheet(const std::string& sheet_path) {
    // Crear el sheet en el heap
    SpriteSheet* sheet = new SpriteSheet();
    
    if (!sheet->load_from_file(sheet_path)) {
        delete sheet;
        return false;
    }
    
    // Guardarlo en el mapa
    sheets.insert(sheet->get_name(), sheet);
    return true;
}

SpriteSheet* SpriteSheetManager::get(const std::string& name) {
    try {
        return sheets.find(name);
    } catch (...) {
        // find lanza excepción si no existe
        std::cerr << "[SpriteSheetManager] Sheet no encontrado: '" << name << "'\n";
        return nullptr;
    }
}

const SpriteSheet* SpriteSheetManager::get(const std::string& name) const {
    // Para const, TreeMap puede no tener find() const.
    // Si no lo tiene, podríamos hacer un const_cast (feo) o cambiar la estructura.
    // Por ahora, asumimos que hay una versión const de find.
    try {
        return sheets.find(name);
    } catch (...) {
        return nullptr;
    }
}

bool SpriteSheetManager::has(const std::string& name) const {
    return get(name) != nullptr;
}