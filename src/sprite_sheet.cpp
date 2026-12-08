
#include "../include/sprite_sheet.hpp"
#include <fstream>
#include <sstream>
#include <iostream>

bool SpriteSheet::load_from_file(const std::string& sheet_path) 
{
    std::ifstream file(sheet_path);
    if (!file.is_open()) {
        std::cerr << "[SpriteSheet] No se pudo abrir: " << sheet_path << "\n";
        return false;
    }
    
    std::string line;
    std::string section;
    
    while (std::getline(file, line)) {
        // Ignorar líneas vacías y comentarios
        if (line.empty() || line[0] == '#') continue;
        
        // Cambio de sección: [SHEET] o [FRAMES]
        if (line[0] == '[') {
            size_t end = line.find(']');
            if (end != std::string::npos) 
                section = line.substr(1, end - 1);
            continue;
        }
        
        // Parsear clave=valor
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        
        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);
        
        // Quitar espacios en blanco de la clave
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        
        if (section == "SHEET") {
            if (key == "name") name = value;
            else if (key == "image") image_path = value;
        }
        else if (section == "FRAMES") {
            // Formato: x,y,w,h
            std::stringstream ss(value);
            std::string tok;
            int vals[4] = {0, 0, 0, 0};
            int idx = 0;
            while (std::getline(ss, tok, ',') && idx < 4) {
                vals[idx++] = std::stoi(tok);
            }
            if (idx != 4) {
                std::cerr << "[SpriteSheet] Frame inválido: " << line << "\n";
                continue;
            }
            SpriteFrame f;
            f.name = key;
            f.rect = sf::IntRect(sf::Vector2i(vals[0], vals[1]), sf::Vector2i(vals[2], vals[3]));   // posición(x, y), tamaño(w, h)   
            frames.append(f);
        }
    }
    file.close();
    
    // Validar que se leyó lo esencial
    if (image_path.empty()) {
        std::cerr << "[SpriteSheet] Falta 'image=' en " << sheet_path << "\n";
        return false;
    }
    if (name.empty()) {
        // Si no tiene nombre, usar el nombre del archivo
        size_t slash = sheet_path.find_last_of('/');
        size_t dot = sheet_path.find_last_of('.');
        name = sheet_path.substr(slash + 1, dot - slash - 1);
    }
    
    // Cargar la textura
    if (!texture.loadFromFile(image_path)) {
        std::cerr << "[SpriteSheet] No se pudo cargar: " << image_path << "\n";
        return false;
    }
    texture.setSmooth(false);  // Pixel art
    
    std::cout << "[SpriteSheet] '" << name << "' cargado con " 
              << frames.size() << " frames desde " << image_path << "\n";
    
    return true;
}

bool SpriteSheet::has_frame(const std::string& frame_name) const 
{
    for (const auto& f : frames)
        if (f.name == frame_name) return true;
    return false;
}

sf::IntRect SpriteSheet::get_frame(const std::string& frame_name) const 
{
    for (const auto& f : frames)
        if (f.name == frame_name) return f.rect;
    
    std::cerr << "[SpriteSheet] Frame no encontrado: '" << frame_name << "' en sheet '" << name << "'\n";
              
    return sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(0, 0));
}

sf::IntRect SpriteSheet::get_frame_by_index(int index) const 
{
    if (index < 0 || index >= frames.size())
        return sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(0, 0));
    return frames[index].rect;
}