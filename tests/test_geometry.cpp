#include "test_framework.hpp"
#include "geometry.hpp"

using namespace geom;

// ---------- segments_intersect ----------

TEST(segments_intersect_X_clasica) {
    // X: los dos segmentos se cruzan en el centro
    CHECK(segments_intersect({0,0}, {10,10}, {0,10}, {10,0}));
}

TEST(segments_intersect_T) {
    // T: un segmento termina sobre el otro
    CHECK(segments_intersect({0,0}, {10,0}, {5,-5}, {5,5}));
}

TEST(segments_intersect_comparten_extremo) {
    // Comparten el punto (10,10): "tocarse" cuenta como intersección
    CHECK(segments_intersect({0,0}, {10,10}, {10,10}, {20,0}));
}

TEST(segments_no_intersect_paralelos) {
    // Paralelos separados: nunca se tocan
    CHECK(!segments_intersect({0,0}, {10,0}, {0,5}, {10,5}));
}

TEST(segments_no_intersect_lejos) {
    // Perpendiculares pero sin tocarse
    CHECK(!segments_intersect({0,0}, {10,0}, {20,-5}, {20,5}));
}

TEST(segments_colineales_superpuestos) {
    // Colineales con solapamiento: sí se cruzan
    CHECK(segments_intersect({0,0}, {10,0}, {5,0}, {15,0}));
}

TEST(segments_colineales_separados) {
    // Colineales pero sin solapar: no se cruzan
    CHECK(!segments_intersect({0,0}, {10,0}, {20,0}, {30,0}));
}

// ---------- point_to_segment_distance ----------

TEST(point_to_segment_perpendicular) {
    // Punto arriba del centro del segmento: distancia = altura
    CHECK_NEAR(point_to_segment_distance({5,5}, {0,0}, {10,0}), 5.0f, 0.001f);
}

TEST(point_to_segment_extremo) {
    // Punto fuera del segmento: distancia al extremo más cercano
    CHECK_NEAR(point_to_segment_distance({15,0}, {0,0}, {10,0}), 5.0f, 0.001f);
}

TEST(point_to_segment_sobre_segmento) {
    // Punto sobre el segmento: distancia 0
    CHECK_NEAR(point_to_segment_distance({5,0}, {0,0}, {10,0}), 0.0f, 0.001f);
}

TEST(point_to_segment_degenerado) {
    // Segmento a==b: distancia euclidiana al punto
    CHECK_NEAR(point_to_segment_distance({3,4}, {0,0}, {0,0}), 5.0f, 0.001f);
}

TEST(point_to_segment_punto_extremo) {
    // Punto exactamente en un extremo: distancia 0
    CHECK_NEAR(point_to_segment_distance({0,0}, {0,0}, {10,0}), 0.0f, 0.001f);
}