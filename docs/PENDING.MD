# Night Tales — Tareas Pendientes (Roadmap Técnico)

> Documento vivo. Actualizar cuando se completen tareas.
> Última actualización: post-v1.2.0 (diciembre 2026)
> Ver también: `docs/LORE.md` (narrativa y diseño)

---

## 🎯 Estado actual

**Versión estable en `main`:** v1.2.0 (o el último merge).
**Versión en `develop`:** igual que `main` hasta empezar nueva feature.

**Implementado hasta ahora:**
- Generación procedural (4 layouts, 5 conexiones).
- Crafteo (pico, cuchillo, lanza).
- Vidas, cordura conectada a vidas, dificultad.
- Voz Eco + pensamientos + flores nocturnas.
- Criaturas (ardillas, aves, sombras) con FSM.
- Combate (ESPACIO, 3 armas, drop de fragmentos).
- Portales activables (Tori, 3 fragmentos, 10 días).
- Colisión de sombras.
- Recolección animada (lenta vs rápida).
- 21 tests automatizados (`make test`).

---

## 🔧 1. Refactors técnicos menores (quick wins)

Tareas pequeñas, sin impacto funcional. Hacer cuando haya un rato libre.

### 1.1. Doble llamada a `find_interactable_portal` en `draw_interaction_prompt`

**Dónde:** `src/game.cpp`, `draw_interaction_prompt()`.

**Problema:** la función se llama 2 veces. La primera para `has_portal`, la segunda para obtener `Conexion* conn`.

**Fix:** pasar `conn` en la primera llamada y eliminar la segunda.

**Coste:** 2 min. **Prioridad:** baja.

**Contexto:** la firma actual es:
```cpp
bool find_interactable_portal(Island** out_target, sf::Vector2f* out_spawn, Conexion** out_conn = nullptr);