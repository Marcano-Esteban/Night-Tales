# ============================================
# Compilador y flags
# ============================================
CXX = g++
CXXFLAGS = -std=c++17 -O3 -march=native -MMD -MP
DESIGNAR_INCLUDE = -I./DeSiGNAR/include

# Flags específicos para tests: sin -O3/-march=native (portables, más warnings)
TEST_CXXFLAGS = -std=c++17 -O1 -g -Wall -Wextra -MMD -MP -I./tests

# ============================================
# Detección de SFML
# ============================================
PKG_CONFIG := $(shell command -v pkg-config 2>/dev/null)
ifdef PKG_CONFIG
    SFML_FLAGS := $(shell pkg-config --cflags --libs sfml-all 2>/dev/null || echo "")
endif

ifeq ($(SFML_FLAGS),)
    SFML_FLAGS = -I/usr/include -L/usr/lib \
                 -lsfml-graphics -lsfml-window -lsfml-system
    $(warning "pkg-config no encontrado, usando rutas por defecto")
endif

# ============================================
# Directorios
# ============================================
SRC_DIR = src
BUILD_DIR = build
TARGET = TerrainGenerator

# ============================================
# Archivos fuente y objetos (juego)
# ============================================
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SOURCES))
DEPS = $(OBJECTS:.o=.d)

# ============================================
# Tests
# ============================================
TEST_DIR = tests
TEST_BUILD_DIR = $(BUILD_DIR)/tests
TEST_SOURCES = $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJECTS = $(patsubst $(TEST_DIR)/%.cpp, $(TEST_BUILD_DIR)/%.o, $(TEST_SOURCES))
TEST_DEPS = $(TEST_OBJECTS:.o=.d)
TEST_TARGET = tests_runner

# Módulos del juego que los tests necesitan linkear (sin SFML/ventana)
# Añadir aquí futuros módulos testeables (crafting.cpp, inventory.cpp, etc.)
TEST_LIB_SOURCES = src/geometry.cpp
TEST_LIB_OBJECTS = $(patsubst src/%.cpp, $(BUILD_DIR)/%.o, $(TEST_LIB_SOURCES))

# ============================================
# Regla principal
# ============================================
all: $(TARGET)

# Crear carpeta build si no existe
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
	@echo "[build] Carpeta creada"

# Compilar cada .cpp → .o (solo si el .cpp o algún .hpp cambió)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@echo "[CXX] $< → $@"
	@$(CXX) $(CXXFLAGS) $(DESIGNAR_INCLUDE) -c $< -o $@ $(SFML_FLAGS)

# Enlazar todos los .o → ejecutable final
$(TARGET): $(OBJECTS)
	@echo "[LD] Enlazando $@..."
	@$(CXX) $(OBJECTS) -o $(TARGET) $(SFML_FLAGS)
	@echo " Compilado: $(TARGET)"

# ============================================
# Tests (make test)
# ============================================
$(TEST_BUILD_DIR):
	@mkdir -p $(TEST_BUILD_DIR)
	@echo "[build] Carpeta tests creada"

$(TEST_BUILD_DIR)/%.o: $(TEST_DIR)/%.cpp | $(TEST_BUILD_DIR)
	@echo "[TEST-CXX] $< → $@"
	@$(CXX) $(TEST_CXXFLAGS) $(DESIGNAR_INCLUDE) -I./include -c $< -o $@ $(SFML_FLAGS)

test: $(TEST_OBJECTS) $(TEST_LIB_OBJECTS)
	@echo "[TEST-LD] Enlazando $(TEST_TARGET)..."
	@$(CXX) $(TEST_OBJECTS) $(TEST_LIB_OBJECTS) -o $(TEST_TARGET) $(SFML_FLAGS)
	@./$(TEST_TARGET)

# ============================================
# Comandos útiles
# ============================================
run: $(TARGET)
	@./$(TARGET)

clean:
	@rm -rf $(BUILD_DIR) $(TARGET) $(TEST_TARGET)
	@echo "🧹 Limpieza completa"

rebuild: clean all

# ============================================
# Incluir dependencias de headers (.d)
# ============================================
-include $(DEPS)
-include $(TEST_DEPS)

# ============================================
# Documentación
# ============================================
help:
	@echo "Comandos disponibles:"
	@echo "  make          - Compila solo lo que cambió (incremental)"
	@echo "  make run      - Compila (si hace falta) y ejecuta"
	@echo "  make test     - Compila y ejecuta los tests"
	@echo "  make clean    - Borra build/, ejecutable y tests_runner"
	@echo "  make rebuild  - Limpieza completa + recompilar todo"
	@echo "  make help     - Esta ayuda"

.PHONY: all run clean rebuild help test