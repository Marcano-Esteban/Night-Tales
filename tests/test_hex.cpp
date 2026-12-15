#include "test_framework.hpp"
#include "../include/geometry.hpp"

TEST(hex_spiral_una_celda) {
    auto cells = geom::hex_spiral(1);
    CHECK_EQ(cells.size(), 1);
    CHECK(cells[0] == sf::Vector2i(0, 0));
}

TEST(hex_spiral_siete_celdas) {
    auto cells = geom::hex_spiral(7);
    CHECK_EQ(cells.size(), 7);
    CHECK(cells[0] == sf::Vector2i(0, 0));
}

TEST(hex_spiral_anillo_uno_son_vecinas_del_centro) {
    // Las 6 celdas del anillo 1 deben ser exactamente las 6 vecinas de (0,0)
    auto cells = geom::hex_spiral(7);
    sf::Vector2i neighbors[6];
    geom::hex_neighbors(sf::Vector2i(0, 0), neighbors);
    
    for (int i = 1; i < 7; ++i) {
        bool found = false;
        for (int k = 0; k < 6; ++k) {
            if (cells[i] == neighbors[k]) { found = true; break; }
        }
        CHECK(found);
    }
}

TEST(hex_spiral_anillo_dos_tiene_19_celdas) {
    // Anillo 0 (1) + anillo 1 (6) + anillo 2 (12) = 19
    auto cells = geom::hex_spiral(19);
    CHECK_EQ(cells.size(), 19);
}

TEST(hex_to_pixel_origen) {
    sf::Vector2f p = geom::hex_to_pixel(sf::Vector2i(0, 0), 100.0f);
    CHECK_NEAR(p.x, 0.0f, 0.1f);
    CHECK_NEAR(p.y, 0.0f, 0.1f);
}

TEST(hex_to_pixel_este) {
    // (1,0) en axial con pointy-top: a la derecha, sin desplazamiento vertical
    sf::Vector2f p = geom::hex_to_pixel(sf::Vector2i(1, 0), 100.0f);
    CHECK_NEAR(p.x, 100.0f * 1.7320508f, 0.1f);   // sqrt(3) * cell_size
    CHECK_NEAR(p.y, 0.0f, 0.1f);
}

TEST(hex_to_pixel_sur) {
    // (0,1) en axial con pointy-top: abajo-derecha
    sf::Vector2f p = geom::hex_to_pixel(sf::Vector2i(0, 1), 100.0f);
    CHECK_NEAR(p.x, 100.0f * 1.7320508f * 0.5f, 0.1f);  // sqrt(3)/2 * cell_size
    CHECK_NEAR(p.y, 100.0f * 1.5f, 0.1f);                // 1.5 * cell_size
}

TEST(hex_neighbors_son_seis_y_distintas) {
    sf::Vector2i neighbors[6];
    geom::hex_neighbors(sf::Vector2i(0, 0), neighbors);
    
    for (int i = 0; i < 6; ++i) {
        CHECK(neighbors[i] != sf::Vector2i(0, 0));
        for (int j = i + 1; j < 6; ++j) {
            CHECK(neighbors[i] != neighbors[j]);
        }
    }
}

TEST(hex_neighbors_simetria) {
    // Si A es vecino de B, B debe ser vecino de A
    sf::Vector2i a(2, 1);
    sf::Vector2i na[6];
    geom::hex_neighbors(a, na);
    
    for (int k = 0; k < 6; ++k) {
        sf::Vector2i b = na[k];
        sf::Vector2i nb[6];
        geom::hex_neighbors(b, nb);
        bool found = false;
        for (int j = 0; j < 6; ++j) {
            if (nb[j] == a) { found = true; break; }
        }
        CHECK(found);
    }
}