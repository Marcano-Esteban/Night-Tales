# ============================================
# Compilador y flags
# ============================================
CXX = g++
CXXFLAGS = -std=c++17 -O3 -march=native -MMD -MP
DESIGNAR_INCLUDE = -I./DeSiGNAR/include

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
# Archivos fuente y objetos
# ============================================
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SOURCES))
DEPS = $(OBJECTS:.o=.d)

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
	@echo "✅ Compilado: $(TARGET)"

# ============================================
# Comandos útiles
# ============================================
run: $(TARGET)
	@./$(TARGET)

clean:
	@rm -rf $(BUILD_DIR) $(TARGET)
	@echo "🧹 Limpieza completa"

rebuild: clean all

# ============================================
# Incluir dependencias de headers (.d)
# ============================================
-include $(DEPS)

# ============================================
# Documentación
# ============================================
help:
	@echo "Comandos disponibles:"
	@echo "  make          - Compila solo lo que cambió (incremental)"
	@echo "  make run      - Compila (si hace falta) y ejecuta"
	@echo "  make clean    - Borra build/ y ejecutable"
	@echo "  make rebuild  - Limpieza completa + recompilar todo"
	@echo "  make help     - Esta ayuda"

.PHONY: all run clean rebuild help