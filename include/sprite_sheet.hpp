#pragma once
#include <SFML/Graphics.hpp>
#include <array.hpp>
#include <string>

// Un frame individual: nombre + rectángulo en la imagen
struct SpriteFrame {
    std::string name;
    sf::IntRect rect;
};

// Un archivo .sheet cargado: textura + todos sus frames
class SpriteSheet {
private:
    std::string name;
    std::string image_path;
    
    sf::Texture texture;
    Designar::DynArray<SpriteFrame> frames;

public:
    SpriteSheet() = default;
    
    // Constructor de movimiento (necesario por la textura)
    SpriteSheet(SpriteSheet&&) = default;
    SpriteSheet& operator=(SpriteSheet&&) = default;
    
    // No copiable (sf::Texture no se puede copiar)
    SpriteSheet(const SpriteSheet&) = delete;
    SpriteSheet& operator=(const SpriteSheet&) = delete;
    
    // Lee el .sheet y carga la imagen
    bool load_from_file(const std::string& sheet_path);
    
    // Getters
    const std::string& get_name() const { return name; }
    sf::Texture& get_texture() { return texture; }
    const sf::Texture& get_texture() const { return texture; }
    int get_frame_count() const { return frames.size(); }
    
    // Buscar recortes
    bool has_frame(const std::string& frame_name) const;
    sf::IntRect get_frame(const std::string& frame_name) const;
    sf::IntRect get_frame_by_index(int index) const;
};