# ============================================
# Detección de Sistema Operativo
# ============================================
ifeq ($(OS),Windows_NT)
    DETECTED_OS := Windows
else
    UNAME_S := $(shell uname -s 2>/dev/null)
    ifeq ($(UNAME_S),Darwin)
        DETECTED_OS := macOS
    else
        DETECTED_OS := Linux
    endif
endif

# ============================================
# Compilador y flags base
# ============================================
CXX ?= g++
TARGET_EXT :=
ARCH_FLAGS := -march=native

ifeq ($(DETECTED_OS),Windows)
    TARGET_EXT := .exe
    # -march=native puede fallar en algunos builds de MinGW/UCRT64.
    # Si falla, sobrescribe: make ARCH_FLAGS=
    ARCH_FLAGS ?= -march=native
endif

ifeq ($(DETECTED_OS),macOS)
    # En Apple Silicon (arm64) o Clang, -march=native a veces no es soportado
    ARCH_FLAGS :=
endif

CXXFLAGS = -std=c++17 -O3 $(ARCH_FLAGS) -MMD -MP
DESIGNAR_INCLUDE = -I./lib/DeSiGNAR/include

# Flags específicos para tests: sin optimización agresiva, más warnings
TEST_CXXFLAGS = -std=c++17 -O1 -g -Wall -Wextra -MMD -MP -I./tests -I./include

# ============================================
# Detección de SFML por SO
# ============================================
SFML_CFLAGS :=
SFML_LIBS :=

ifeq ($(DETECTED_OS),macOS)
    BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
    ifeq ($(BREW_PREFIX),)
        ifneq ($(wildcard /opt/homebrew/include),)
            BREW_PREFIX := /opt/homebrew
        else
            BREW_PREFIX := /usr/local
        endif
    endif

    export PKG_CONFIG_PATH := $(BREW_PREFIX)/lib/pkgconfig:$(PKG_CONFIG_PATH)
    PKG_CONFIG := $(shell command -v pkg-config 2>/dev/null)

    ifdef PKG_CONFIG
        SFML_CFLAGS := $(shell pkg-config --cflags sfml-all 2>/dev/null)
        SFML_LIBS   := $(shell pkg-config --libs sfml-all 2>/dev/null)
    endif

    ifeq ($(SFML_LIBS),)
        SFML_CFLAGS := -I$(BREW_PREFIX)/include
        SFML_LIBS   := -L$(BREW_PREFIX)/lib -lsfml-graphics -lsfml-window -lsfml-system
        $(warning "Usando rutas de SFML en macOS: $(BREW_PREFIX)")
    endif
else
    PKG_CONFIG := $(shell command -v pkg-config 2>/dev/null)
    ifdef PKG_CONFIG
        SFML_CFLAGS := $(shell pkg-config --cflags sfml-all 2>/dev/null)
        SFML_LIBS   := $(shell pkg-config --libs sfml-all 2>/dev/null)
    endif

    ifeq ($(SFML_LIBS),)
        ifeq ($(DETECTED_OS),Windows)
            # En Windows (MSYS2/MinGW), SFML suele estar en una ruta custom.
            # Sobrescribe con: make SFML_PATH=D:/ruta/a/SFML
            SFML_PATH ?= C:/msys64/ucrt64
            SFML_CFLAGS := -I$(SFML_PATH)/include
            SFML_LIBS   := -L$(SFML_PATH)/lib -lsfml-graphics -lsfml-window -lsfml-system
            $(info [SFML] Windows: usando $(SFML_PATH))
            $(info [SFML] Si SFML está en otra ruta: make SFML_PATH=D:/tu/ruta/SFML)
        else
            SFML_CFLAGS := -I/usr/include
            SFML_LIBS   := -L/usr/lib -lsfml-graphics -lsfml-window -lsfml-system
            $(warning "pkg-config no encontrado en Linux, usando rutas por defecto")
        endif
    endif
endif

# ============================================
# Directorios y binarios
# ============================================
SRC_DIR = src
BUILD_DIR = build
TARGET = night_tales$(TARGET_EXT)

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
TEST_TARGET = tests_runner$(TARGET_EXT)

# Módulos del juego que los tests necesitan linkear (sin SFML/ventana)
TEST_LIB_SOURCES = src/geometry.cpp
TEST_LIB_OBJECTS = $(patsubst src/%.cpp, $(BUILD_DIR)/%.o, $(TEST_LIB_SOURCES))

# ============================================
# Regla principal
# ============================================
all: $(TARGET)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
	@echo "[build] Carpeta creada ($(DETECTED_OS))"

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@echo "[CXX] $< -> $@"
	@$(CXX) $(CXXFLAGS) $(DESIGNAR_INCLUDE) $(SFML_CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	@echo "[LD] Enlazando $@..."
	@$(CXX) $(OBJECTS) -o $(TARGET) $(SFML_LIBS)
	@echo "Compilado: $(TARGET)"

# ============================================
# Tests (make test)
# ============================================
$(TEST_BUILD_DIR):
	@mkdir -p $(TEST_BUILD_DIR)
	@echo "[build] Carpeta tests creada"

$(TEST_BUILD_DIR)/%.o: $(TEST_DIR)/%.cpp | $(TEST_BUILD_DIR)
	@echo "[TEST-CXX] $< -> $@"
	@$(CXX) $(TEST_CXXFLAGS) $(DESIGNAR_INCLUDE) -c $< -o $@

test: $(TEST_OBJECTS) $(TEST_LIB_OBJECTS)
	@echo "[TEST-LD] Enlazando $(TEST_TARGET)..."
	@$(CXX) $(TEST_OBJECTS) $(TEST_LIB_OBJECTS) -o $(TEST_TARGET) $(SFML_LIBS)
	@./$(TEST_TARGET)

# ============================================
# Comandos útiles
# ============================================
run: $(TARGET)
	@./$(TARGET)

clean:
	@rm -rf $(BUILD_DIR) $(TARGET) $(TEST_TARGET)
	@echo "Limpieza completa"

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
	@echo "SO detectado: $(DETECTED_OS)"
	@echo "Comandos disponibles:"
	@echo "  make          - Compila solo lo que cambió (incremental)"
	@echo "  make run      - Compila (si hace falta) y ejecuta"
	@echo "  make test     - Compila y ejecuta los tests"
	@echo "  make clean    - Borra build/, ejecutable y tests_runner"
	@echo "  make rebuild  - Limpieza completa + recompilar todo"
	@echo "  make help     - Esta ayuda"
	@echo ""
	@echo "Windows (MinGW):"
	@echo "  make SFML_PATH=D:/ruta/a/SFML   - Sobrescribe la ruta de SFML"
	@echo "  make ARCH_FLAGS=                - Desactiva -march=native si falla"

.PHONY: all run clean rebuild help test