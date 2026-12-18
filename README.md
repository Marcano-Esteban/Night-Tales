# Night Tales

> Un juego 2D de exploración y supervivencia en islas flotantes oníricas, conectadas por cadenas gigantes.

[![CI](https://github.com/Marcano-Esteban/Night-Tales/actions/workflows/ci.yml/badge.svg)](https://github.com/Marcano-Esteban/Night-Tales/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

---

## 📖 Descripción

Night Tales es un juego 2D de exploración y supervivencia con vista cenital, ambientado en un mundo construido por mentes dormidas. Despiertas en una aldea sin recordar cómo llegaste. Un anciano te habla de portales, de flores que solo crecen de noche, y de guardianes que custodian las llaves para volver al mundo real.

Cada partida genera un mundo procedural único a partir de una semilla: islas con biomas variados, conectadas por cadenas gigantes. Exploras, recolectas recursos, gestionas tu hambre y cordura, y viajas entre islas mediante cadenas (peligrosas) o portales (rápidos, pero requieren fragmentos de alma).

El objetivo: **reunir 3 gemas del alma, purificarlas con flores de sueño y activar el portal final**. Solo entonces podrás despertar.

---

## ✨ Características

- **Generación procedural**: 4 layouts × 5 métodos de conexión = **20 combinaciones** posibles. Cada mundo es único, reproducible mediante semilla.
- **Islas con personalidad**: terrenos generados con ruido Perlin + domain warping + máscara radial. Isla central (aldea), islas RANDOM, 3 templos en ruinas y 1 isla del portal final.
- **Dos personajes jugables**: **Manga** (ágil, escalada ×2, visión nocturna) y **Káiser** (fuerte, +2 recolección, rompe rocas grandes). Stats, inventario y habilidades distintas.
- **Sistema de stats**: vida, hambre y cordura. La cordura máxima depende de la vida actual. Morir consume una vida (5/3/1 según dificultad).
- **Criaturas con IA**: ardillas y aves (pasivas, huyen), sombras (hostiles, atacan de noche con buff de velocidad) y **3 jefes** con FSM de tackle + melee.
- **Combate**: puño (3 daño), cuchillo (7), lanza (20). Cooldown y rango configurables. Las armas no se consumen.
- **Crafteo**: 3 recetas iniciales (pico, cuchillo, lanza). Panel modal con tecla C.
- **Portales activables (Tori)**: cada conexión tiene un Tori japonés. Con 3 fragmentos de alma se activa durante 10 días, reduciendo los costos de viaje.
- **Templos y gemas**: 3 templos amurallados (6×6 tiles), cada uno con un guardián, una cerradura y una pila bautismal. Matar al jefe → gema → purificar con flor de sueño → altar final.
- **Ciclo día/noche**: día de 6:00 a 18:00, noche de 18:00 a 6:00. Las flores de sueño solo son visibles y recogibles de noche.
- **Voz Eco**: un soñador caído que te guía. Aparece en momentos clave y te explica el loop del juego.
- **Guardado persistente**: múltiples partidas con nombre único, en archivos de texto plano legibles. Guarda stats, inventario, vidas, deltas de props, flores, portales activos y estado de jefes.
- **Portabilidad**: compila en **Linux, macOS y Windows** con CMake o Make.
- **Tests automatizados**: 21 tests pasando (`make test` o `./tests_runner`).

---

## 🎮 Visuals

*(Capturas y GIFs del gameplay pendientes. Se añadirán cuando el arte de sprites esté completo. Por ahora el juego usa formas geométricas primitivas como placeholder.)*

---

## 🧱 Requisitos

Night Tales necesita **tres cosas** para compilar:

1. **Compilador de C++17**: GCC 11+, Clang 14+, MSVC 2022 o Apple Clang 14+.
2. **CMake 3.24+** (recomendado) **o Make** (alternativa).
3. **SFML 3.0**: se descarga automáticamente si compilas con CMake. Si usas Make, hay que instalarlo en el sistema.

**DeSiGNAR ya viene incluido en el repositorio** (`lib/DeSiGNAR/`). No hay que descargarlo ni instalarlo aparte.

### Paso 0 — Verifica que tienes las herramientas

Antes de compilar, comprueba qué tienes instalado. Abre una terminal (Linux/macOS) o PowerShell/MSYS2 (Windows) y ejecuta estos comandos uno por uno:

```bash
cmake --version      # debe decir "cmake version 3.24" o superior
make --version       # debe decir "GNU Make 4.x" (Linux/macOS/MinGW)
g++ --version        # debe decir "g++ (GCC) 11" o superior (Linux/MinGW)
```

**Resultado esperado**: cada comando imprime un número de versión y no da error. Si algún comando dice `command not found` / `no se reconoce como un comando`, revisa esta tabla:

| Comando que falla | Qué significa | Cómo instalarlo |
|---|---|---|
| `cmake` | Falta CMake | Linux: `sudo pacman -S cmake` o `sudo apt install cmake` · macOS: `brew install cmake` · Windows (MSYS2): `pacman -S mingw-w64-ucrt-x86_64-cmake` |
| `make` | Falta Make | Linux: `sudo pacman -S make` o `sudo apt install build-essential` · macOS: `xcode-select --install` · Windows (MSYS2): `pacman -S mingw-w64-ucrt-x86_64-make` |
| `g++` | Falta compilador | Linux: `sudo pacman -S gcc` o `sudo apt install build-essential` · macOS: `xcode-select --install` · Windows (MSYS2): `pacman -S mingw-w64-ucrt-x86_64-gcc` |

### ¿Cuál usar, CMake o Make?

- **Si no sabes cuál elegir → usa CMake.** Funciona igual en las 3 OSes y descarga SFML automáticamente. No requiere instalar SFML manualmente.
- **Make** es más rápido si ya tienes SFML instalado, pero requiere esa dependencia del sistema.

> **Elige UNA opción por sistema**, no hace falta usar las dos. Los binarios generados son idénticos.

### Requisitos por sistema operativo

| SO | Compilador recomendado | Build system | SFML |
|---|---|---|---|
| **Linux** | GCC 11+ / Clang 14+ | CMake o Make | Vía `pacman`/`apt` (Make) o FetchContent (CMake) |
| **macOS** | Xcode CLT (Apple Clang) | CMake o Make | Vía `brew` (Make) o FetchContent (CMake) |
| **Windows** | MSVC 2022 o MinGW-w64 (MSYS2) | CMake (recomendado) o Make (MinGW) | FetchContent (CMake) o `pacman` (Make) |

---

## 🚀 Compilación

> **Importante**: todos los comandos se ejecutan desde la **raíz del proyecto** (donde está este README). Si ves errores como `make: *** No se encontró ningún makefile`, estás en el directorio equivocado (`cd ..` hasta la raíz).

### Linux

#### Opción A — CMake (recomendado, multiplataforma)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./night_tales
```

Si SFML no está instalado en el sistema, CMake lo descarga y compila vía FetchContent (tarda ~2-3 minutos la primera vez).

> Si ves `Configuring done` y `Generating done` al final del primer comando, todo salió bien. Si aparece `CMake Error`, revisa la sección **Solución de problemas**.

#### Opción B — Make (rápido para desarrollo)

Requiere SFML 3 instalado en el sistema:

```bash
# Arch/CachyOS:
sudo pacman -S sfml

# Debian/Ubuntu:
sudo apt install libsfml-dev
```

Luego:

```bash
make          # compila solo lo que cambió
make run      # compila (si hace falta) y ejecuta
make test     # ejecuta los tests
make clean    # limpia build/
make rebuild  # clean + all
```

### macOS

**Instalar dependencias** (solo la primera vez):

```bash
brew install sfml pkg-config
```

Si no tienes `brew`: instálalo siguiendo las instrucciones de [brew.sh](https://brew.sh).

Luego elige **una** de las dos opciones:

#### Opción A — CMake (recomendado)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./night_tales
```

#### Opción B — Make

```bash
make
make run
```

### Windows — MSYS2 + MinGW (recomendado para usar Make)

**Instalación previa** (solo la primera vez):

1. Instala [MSYS2](https://www.msys2.org/) siguiendo las instrucciones oficiales.
2. Abre la terminal **MSYS2 UCRT64** (busca "MSYS2 UCRT64" en el menú inicio).
3. Instala el toolchain:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   pacman -S mingw-w64-ucrt-x86_64-cmake
   pacman -S mingw-w64-ucrt-x86_64-make
   pacman -S git
   ```
4. Opcional: añade `C:\msys64\ucrt64\bin` al `PATH` de Windows para poder ejecutar el `.exe` desde cmd/PowerShell.

**Compilación** — elige **una** de las dos opciones:

#### Opción A — CMake (recomendado, SFML se descarga solo)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./night_tales.exe
```

Si ves `Configuring done` y `Generating done` al final, todo salió bien. La primera vez tarda 3-5 minutos porque descarga y compila SFML.

#### Opción B — Make (requiere SFML instalado vía pacman)

```bash
pacman -S mingw-w64-ucrt-x86_64-sfml
make SFML_PATH=C:/msys64/ucrt64
make run
```

Si `-march=native` falla en tu MinGW, ejecuta `make ARCH_FLAGS=` (vacío).

### Windows — MSVC (Visual Studio 2022)

La opción más simple si tienes Visual Studio (el Makefile no aplica con MSVC):

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\night_tales.exe
```

No requiere instalar SFML manualmente — FetchContent lo descarga y compila.

### Verificar la compilación

```bash
# Con CMake:
cmake -B build -DBUILD_TESTS=ON
cmake --build build
./tests_runner          # Linux/macOS
.\tests_runner.exe      # Windows (cmd/PowerShell)
./tests_runner.exe      # Windows (MSYS2 bash)

# Con Make:
make test
```

Debe mostrar `21 tests OK, 0 fallos`.

### Solución de problemas

| Error | Causa probable | Solución |
|---|---|---|
| `make: No se encontró ningún makefile` | Estás en el directorio equivocado | `cd` a la raíz del proyecto |
| `fatal error: SFML/Graphics.hpp: No such file` | SFML no instalado | Compila con CMake (FetchContent) o instala SFML del sistema |
| `cannot find -lsfml-graphics` (Windows/MinGW) | SFML no está en la ruta esperada | `make SFML_PATH=C:/ruta/a/SFML` |
| `-march=native` no reconocido (MinGW) | GCC viejo o específico | `make ARCH_FLAGS=` |
| `lib/DeSiGNAR/include/array.hpp: No such file` | Repo clonado incompleto o `DeSiGNAR/` en la raíz | Re-clona con `git clone https://github.com/Marcano-Esteban/Night-Tales.git` (DeSiGNAR viene en `lib/`) |
| CMake tarda 3-5 min la primera vez | FetchContent compila SFML | Normal. Las siguientes builds son rápidas. |
| `No se especificó ningún objetivo` (make) | Estás dentro de `build/` | `cd ..` y ejecuta de nuevo |
| `Invalid CMAKE_POLICY_VERSION_MINIMUM value "3"` (Windows PowerShell) | PowerShell parte el argumento en el punto | Poner comillas: `"-DCMAKE_POLICY_VERSION_MINIMUM=3.5"` |

### CI (GitHub Actions)

Cada push a `main` o `develop` ejecuta builds automáticas en **Linux, macOS y Windows** vía GitHub Actions. Ver [`.github/workflows/ci.yml`](.github/workflows/ci.yml).

Estado actual: [![CI](https://github.com/Marcano-Esteban/Night-Tales/actions/workflows/ci.yml/badge.svg)](https://github.com/Marcano-Esteban/Night-Tales/actions)

---

## 🎯 Controles

| Tecla | Acción |
|---|---|
| **WASD** | Moverse |
| **LShift** | Correr (consume ×2 hambre; requiere hambre ≥ 50%) |
| **E** | Interactuar (escalar árbol, recoger, viajar, abrir cerradura, purificar gema) |
| **Espacio** | Atacar (puño / cuchillo / lanza según inventario) |
| **F** | Comer (consume el primer alimento del inventario) |
| **C** | Abrir/cerrar panel de crafteo |
| **M** | Abrir/cerrar mapa grande |
| **ESC** | Pausa / cerrar diálogo / cerrar panel |

---

## 📂 Estructura del proyecto

```
Night-Tales/
├── include/                    # Cabeceras (.hpp)
│   ├── character.hpp           # Manga, Kaiser, UniqueAbility
│   ├── config.hpp              # TODAS las constantes centralizadas
│   ├── crafting.hpp            # Recipe, CraftingManager
│   ├── creature.hpp            # Creature, CreatureManager (FSM)
│   ├── difficulty.hpp          # Difficulty, DifficultyConfig
│   ├── game.hpp                # Game + NewGameParams
│   ├── geometry.hpp            # namespace geom (segmentos, hex)
│   ├── height_map.hpp          # height_map 2D
│   ├── inventory.hpp           # Inventory, InventorySlot
│   ├── island.hpp              # Island, IslandType, Conexion
│   ├── item.hpp                # ItemType, ItemDef
│   ├── noise_generator.hpp     # Perlin + fBm
│   ├── player.hpp              # player, PlayerState, PlayerStats
│   ├── prop.hpp                # PropType, PropState, Prop
│   ├── save_manager.hpp        # GameSaveData, SaveManager
│   ├── sprite_sheet.hpp        # SpriteSheet, SpriteFrame
│   ├── sprite_sheet_manager.hpp
│   ├── terrain_generator.hpp   # PropSheets, terrain_generator
│   ├── utilyties.hpp           # load_font, create_text
│   └── world.hpp               # World, LayoutStyle, ConnectionStyle
├── src/                        # Implementaciones (.cpp)
│   ├── main.cpp                # Entry point, AppState
│   ├── game.cpp                # Coordinador del gameplay
│   ├── world.cpp               # Generación de mundo
│   ├── island.cpp              # Carga/descarga de islas
│   ├── player.cpp              # Jugador, colisiones, stats
│   ├── creature.cpp            # Criaturas + FSM
│   ├── terrain_generator.cpp   # Terreno, props, fallbacks
│   ├── noise_generator.cpp     # Ruido
│   ├── height_map.cpp
│   ├── inventory.cpp
│   ├── item.cpp
│   ├── prop.cpp
│   ├── crafting.cpp
│   ├── character.cpp
│   ├── difficulty.cpp
│   ├── geometry.cpp            # Geometría pura (testeable)
│   ├── save_manager.cpp
│   ├── sprite_sheet.cpp
│   ├── sprite_sheet_manager.cpp
│   └── utilyties.cpp
├── tests/                      # Tests automatizados
│   ├── test_framework.hpp      # Mini framework propio
│   ├── main_test.cpp           # Entry point
│   ├── test_geometry.cpp       # 12 tests
│   └── test_hex.cpp            # 9 tests
├── assets/                     # Recursos
│   ├── sheets/                 # *.sheet (definiciones de sprites)
│   ├── sprites/                # Imágenes PNG
│   └── fonts/                  # default.ttf
├── docs/                       # Documentación
│   ├── LORE.md                 # Narrativa, mundo, Eco, portales
│   └── PENDING.md              # Roadmap técnico
├── lib/
│   └── DeSiGNAR/               # Librería de contenedores (ULA, incluida en el repo)
├── .github/workflows/ci.yml    # CI (Linux + macOS + Windows)
├── CMakeLists.txt              # Build CMake (cross-platform)
├── Makefile                    # Build Make (Linux/macOS/MinGW)
└── README.md
```

---

## 🏗️ Arquitectura

El proyecto sigue una **arquitectura en capas** con separación de responsabilidades:

| Capa | Componentes | Responsabilidad |
|---|---|---|
| **Presentación** | `main.cpp`, `Game` | Dibujo, HUD, menús, transiciones |
| **Lógica de juego** | `World`, `Island`, `player`, `CreatureManager` | Estado del mundo, jugador, criaturas |
| **Generación procedural** | `terrain_generator`, `noise_generator`, `geometry` | Terreno, props, layouts |
| **Persistencia** | `SaveManager` | Serialización en texto plano |

**Convenciones**:
- Contenedores **DeSiGNAR** (`Designar::DynArray`, `Designar::TreeMap`) — requisito ULA.
- Todas las constantes centralizadas en `config.hpp` (nunca hardcodear).
- Módulos puros (`geometry`, `crafting`, `difficulty`) sin dependencia de SFML.
- Semver: `vX.Y.Z` = major.minor.patch.

Para más detalle, consulta el Documento de Diseño de Software (en `docs/`).

---

## 🗺️ Roadmap

### ✅ Completado

- [x] Generación procedural (4 layouts × 5 conexiones)
- [x] Sistema de props con recolección y respawn
- [x] Inventario y stats (vida, hambre, cordura)
- [x] Ciclo día/noche
- [x] Guardado y carga de partidas (texto plano)
- [x] Menús (inicio, nueva partida, carga, pausa, selección de personaje)
- [x] Crafteo (pico, cuchillo, lanza)
- [x] Combate con criaturas (puño, cuchillo, lanza)
- [x] Criaturas: ardillas, aves, sombras (FSM)
- [x] Portales activables (Tori, 3 fragmentos, 10 días)
- [x] 3 templos con jefes (BOSS_1/2/3) y gemas del alma
- [x] Cerraduras con gating + pilas bautismales
- [x] Diálogo de Eco explicando el loop
- [x] Voz Eco + pensamientos del jugador
- [x] Flores de sueño (nocturnas, 3 en el mundo)
- [x] Día/noche ajustado (6-18 / 18-6)
- [x] CI multi-OS (Linux + macOS + Windows)

### ⏳ Pendiente

- [ ] **Iguanas** (criatura diurna, hostil)
- [ ] Cambio de modelo: iguanas de día / sombras de noche
- [ ] **Cinemática de victoria**
- [ ] **Sprites**: reemplazar formas geométricas por arte
- [ ] **Multijugador local** (split-screen; el código usa `DynArray<player>` ya preparado)
- [ ] **Acertijos de jefes** (opcional: en vez de combate directo)
- [ ] **Menú de opciones** (volumen, resolución, key rebinding)
- [ ] **Y-sort global** (entre props y jugador)
- [ ] **Brújula** en diálogo del anciano
- [ ] **Audio** (música + SFX)

Ver `docs/PENDING.md` para roadmap técnico detallado.

---

## 🤝 Contributing

Las contribuciones son bienvenidas. Si quieres ayudar:

1. Haz un **fork** del repositorio.
2. Crea una rama desde `develop`: `git checkout -b feat/tu-feature develop`.
3. Sigue las convenciones del proyecto (constantes en `config.hpp`, contenedores DeSiGNAR, semver).
4. Corre los tests antes de commitear: `make test` o `./tests_runner`.
5. Abre un **Pull Request** describiendo qué añade y por qué.

Para cambios grandes, abre primero un **issue** para discutir el enfoque.

### Convenciones de commits

- Releases: `vX.Y.Z: título corto`
- Intermedios: `wip: título`, `fix: título`, `refactor: título`
- Ramas: `main` (estable), `develop` (trabajo activo)

---

## 📄 Licencia

Este proyecto está bajo la licencia **MIT**. Consulta [LICENSE](LICENSE) para más detalles.

---

## 🙏 Agradecimientos

- **[SFML 3](https://www.sfml-dev.org/)**: gráficos, ventana, input.
- **[DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)**: contenedores (`DynArray`, `TreeMap`), usado por requisito de la ULA.
- **[Universidad de Los Andes (ULA)](http://www.ula.ve/)**: contexto académico del proyecto.
- **Comunidad de código abierto**: por las herramientas y guías que hacen posible proyectos como este.

---

## 📚 Referencias

- [Documentación de SFML 3](https://www.sfml-dev.org/documentation/3.0.0/)
- [Repositorio de DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)
- [Keep a Changelog](https://keepachangelog.com/en/1.0.0/)
- [Semantic Versioning](https://semver.org/)
- [Make a README](https://www.makeareadme.com/)

---

**¡Gracias por visitar Night Tales!** Si te gusta el proyecto, dale una ⭐ en GitHub.