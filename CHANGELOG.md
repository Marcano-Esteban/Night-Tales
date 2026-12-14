# Changelog — Night Tales

Todas las versiones notables del proyecto, siguiendo [SemVer](https://semver.org/).

## [v1.0.0] - 2026-12-14
Primer release estable. **El juego se puede completar de principio a fin.**

### Loop cerrado
- Aldea en isla central con anciano (NPC con diálogo de 6 líneas).
- Templo en isla aleatoria no-central con altar y portal onírico.
- Flor de sueño (1% por isla) como ofrenda para activar el altar.
- Portal se ilumina al usar el altar → entrar → victoria.
- Pantalla de victoria con nombre del personaje.

### Persistencia completa
- Stats del jugador (vida, hambre, cordura) se guardan/cargan.
- Inventario, deltas de props, vidas, dificultad, historia, posición.

### Minimapa
- Marcadores diferenciados: cuadrado amarillo (aldea), cuadrado púrpura (templo), círculo blanco (explorada), gris (no explorada), amarillo con outline (actual).
- Tamaño aumentado (~30% respecto a v0.9.0).

### Extras
- Nombre del jugador usado en el saludo del anciano.
- Flag de historia (toggle en menú de nueva partida).
- Sistema de vidas con respawn según dificultad.

## [v0.9.0] - 2026-12-11
- Menú NEW_GAME_MENU rediseñado (navegación, límites, expansión con F).
- Sistema de dificultad (Fácil/Normal/Difícil) con vidas.
- Sistema de vidas + Game Over + respawn en isla central.
- Multiplicadores de hambre/cordura por dificultad.

## [v0.8.2] - 2026-12-10
- Cierre de deuda técnica: constantes centralizadas en `config.hpp`.
- Bug funcional del respawn de árboles (600s → config).
- Tinte condicional para LARGE_ROCK agotada.

## [v0.8.1] - 2026-12-09
- Refactor de constantes hardcodeadas a `config.hpp`.

## [v0.8.0] - 2026-12-08
- Layout hexagonal (`HEX_GRID`) con jitter.
- `ConnectionStyle::REGILLA` forzado automáticamente.
- Infraestructura de tests (`make test`), 21 tests.
- Módulo `geometry` con matemática hexagonal.

## [v0.7.1] - 2026-12-08
- Validación geométrica de conexiones (gaps G1–G6).
- `add_shortcuts()` implementado (TREE_SHORTCUTS).
- `segment_is_blocked` en proximidad, anillos, hex.

## [v0.7.0] - 2026-12-08
- Sistema de crafteo completo (`CraftingManager`).
- Recetas: pico de piedra, cuchillo de piedra.
- Persistencia de inventario en `.save`.
- Habilidad del pico para Manga (Káiser ya tenía BREAK_ROCKS).
- UI de crafteo modal (C, ESC, ↑↓, ENTER).

## [v0.6.2] - 2026-12-07
- Habilidad BREAK_ROCKS de Káiser.
- Roca grande como yacimiento renovable (DEPLETED, respawn 3 días).
- Debug overlays: colisiones (rojo), interacción (azul), jugador (verde).
- Bonus unificado (`harvest_bonus` en todos los tipos).
- `PROP_INTERACTION_MARGIN` para interacción con props que colisionan.

## [v0.6.1] - 2026-12-07
- `get_primary_player()` reemplaza `players[0]`.
- Constantes centralizadas: portal sanity, run multiplier, frame counts, liana probability, scatter, minimap, window.
- `setup_player` sin copia de player.
- `SaveManager::list_saves()` devuelve `Designar::DynArray`.

## [v0.6.0 y anteriores]
- Sprites integrados (SpriteSheet, SpriteSheetManager, Y-sorting).
- Generación procedural: Perlin, fBm, domain warping.
- 3 layouts (radial padre, radial centro, archipiélago), 4 conexiones.
- Ciclo día/noche visual, reloj, contador de días.
- Inventario con stacks, guardado/carga múltiple, menús básicos.
- HUD: stats, inventario, prompts contextuales, minimapa.