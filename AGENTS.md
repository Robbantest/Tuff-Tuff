# AGENTS.md — Tågbana '94

Guide for continuing work on **Tågbana '94**, a 3D Märklin & Brio model-railway builder and driver set in a 1990s Swedish boy's bedroom.

## Project Overview

- **Stack**: Freestanding **C++20** compiled to **WebAssembly** (`web/game.wasm`) + CSP-safe base64 JS fallback (`web/game.wasm.js`), rendered with a **custom WebGL2 forward renderer** (shadow mapping, RSM-based Global Illumination, procedural textures, see-through occlusion cutaway, particle smoke).
- **Repository**: `Robbantest/Tuff-Tuff` (https://github.com/Robbantest/Tuff-Tuff, branch `main`, public). Live GitHub Pages: https://robbantest.github.io/Tuff-Tuff/.
- **Catalog**: **61 parts** (`PART_COUNT`), shared topology across **Märklin** (`SYSTEM_MARKLIN`) and **Brio** (`SYSTEM_BRIO`) with distinct names, descriptions, materials, textures, and procedural 3D meshes per system.

## Build, Test & Preview Workflow

Run commands from the repository root:

- **Build** (must produce **0 warnings**):
  ```bash
  make -j$(nproc)
  ```
  Compiles `src/**/*.cpp` → `web/game.wasm` (currently **358 KB**) and regenerates `web/game.wasm.js` (currently **1706 KB**, 26 imports, CSP-safe) via `scripts/gen_wasm_js.py`.
- **Unit tests**:
  ```bash
  make test
  ```
  Compiles and runs `build/test_track` (`tests/test_track.cpp` + `catalog.cpp`, `track_graph.cpp`, `train_sim.cpp` with `-DHOST_TEST`). Currently **19/19** tests pass.
- **Preview server**:
  ```bash
  python3 -m http.server 8090 --directory web
  ```
  Launch as a background daemon (`IsDaemon: true`) when serving for preview. Bookmark `http://localhost:8090` in the preview `.url.json` artifact, and instruct the user to reload the Side Panel preview (**Tågbana '94**) — **never** tell the user to open `localhost` directly.
- **Cache busting**: Whenever you rebuild or update JS/WASM modules, keep the `?v=` query string **in sync** across:
  - `web/index.html` (`./app.js?v=tuff4`, `./style.css?v=tuff4`)
  - `web/app.js` (`./bridge.js?v=tuff4`)
  - `web/bridge.js` (`./game.wasm.js?v=tuff4`)
- **Browser visual verification**:
  - Test `http://localhost:8090/?jsfallback=1&v=<tag>` at viewport `800×480` (verifies the CSP-safe JS fallback used by the Side Panel).
  - *SwiftShader tip*: Under software rendering with `?jsfallback=1`, `GI: På` can cause `capturePage` timeouts. If that happens, temporarily toggle `GI: Av` only for screenshot capture and mention it clearly in your reply. Leave `GI: På` as the default in code.
  - Check for **0** JS/WebGL console errors.

## Repository Structure

```text
.
├── .gitignore                  # Ignores build/
├── AGENTS.md                   # This guide
├── Makefile                    # WASM build, JS fallback generation, host unit tests, serve
├── scripts/
│   └── gen_wasm_js.py          # Bundles web/game.wasm into CSP-safe web/game.wasm.js
├── src/
│   ├── core/
│   │   ├── types.hpp           # Primitive typedefs (i32, u32, f32, usize, etc.)
│   │   ├── math.hpp            # Vec2/3/4, Mat4, Ray, AABB, m_* math helpers
│   │   ├── containers.hpp      # Minimal freestanding Vec<T>, StrBuf
│   │   └── runtime.cpp         # Freestanding -nostdlib glue (memset/memcpy/alloc)
│   ├── gfx/
│   │   ├── gl_imports.hpp      # WASM -> WebGL2 JS bridge imports
│   │   ├── mesh.hpp / .cpp     # MeshBuilder primitives (addBox, addBeveledBox, addCylinder, addGableRoof, addArchBlock, etc.)
│   │   ├── shaders.hpp         # Shadow, RSM GI, main PBR-ish forward, and particle GLSL shaders
│   │   ├── textures.hpp / .cpp # Procedural textures (ballast, beechwood, brick, plaster, roof tiles, grass, pine floor, backdrop)
│   │   └── renderer.hpp / .cpp # Frame queues, shadow/RSM/main passes, particles, 3D junction chevrons
│   ├── world/
│   │   ├── catalog.hpp / .cpp  # PartId enum (61 parts), PartDef tables for Märklin & Brio, JSON export
│   │   ├── track_graph.hpp/.cpp# Port definitions, snap math, dual-port auto-orient, Flexräls splines, junction lookahead & lock-in
│   │   ├── train_sim.hpp / .cpp# Rolling stock simulation, cruise control, 0.8s reversal pause, wagon branch history
│   │   ├── surface_snap.hpp    # Raycast support surfaces (station platform, tunnel roof, plazas)
│   │   ├── part_meshes.hpp/.cpp# Procedural 3D geometry for all 61 parts (both systems) + Flexräls spline & depot doors
│   │   └── room_90s.hpp / .cpp # 1990s Swedish bedroom walls, pine floor, bed, bookshelf, Märklin grass board & backdrop
│   └── game/
│       ├── camera.hpp / .cpp   # Orbit, WASD pan, zoom, smooth 3rd-person transition & chase camera
│       └── game.hpp / .cpp     # GameEngine state machine, demo layout, occlusion fading, depot doors, WASM exports
├── tests/
│   └── test_track.cpp          # 19 host-side unit tests for track math, snapping, switches, sim, occlusion, depot, flex track
└── web/
    ├── index.html              # Swedish UI shell, overlays, toolbar, drawer, driving HUD
    ├── style.css               # UI styling (including teal active state for #btn-gi.active)
    ├── app.js                  # Input handling, parts drawer search/tabs, HUD updates, audio
    ├── bridge.js               # WebGL2 host imports & WASM / JS-fallback loader
    ├── game.wasm               # Compiled WASM binary (generated)
    └── game.wasm.js            # CSP-safe JS-wrapped WASM (generated)
```

## Critical Technical Invariants & Pitfalls

1. **Freestanding C++20 (`-nostdlib -fno-exceptions -fno-rtti`)**:
   - Do **not** use the C++ STL.
   - Do **not** use braced initializer lists in range-for loops (`for (f32 x : {a, b})` fails/breaks in this freestanding setup). Always declare a stack array first:
     ```cpp
     const f32 xs[] = {-1.0f, 1.0f};
     for (f32 x : xs) { ... }
     ```
2. **POD `GameEngine` invariant**:
   - `src/game/game.cpp` enforces `static_assert(__is_trivially_constructible(GameEngine))`.
   - **Never** add default member initializers (`= 0`, `= false`, etc.) to structs embedded inside `GameEngine` (`TrackPiece`, `PartMeshEntry`, etc.). Zero-initialize them explicitly in `init()` / `clear()` / `addPiece()`.
3. **Exact track scale & loop math (`src/world/catalog.hpp`)**:
   - `PART_SCALE = 0.28f`
   - `RAW_CURVE_R = 3.0f`
   - `RAW_L_BASE = RAW_CURVE_R * INV_SQRT2` (`~2.12132f`)
   - `RAW_D_OFFSET = RAW_CURVE_R * (1.0f - INV_SQRT2)` (`~0.87868f`)
   - `RAW_L_SHORT = RAW_D_OFFSET` (fits the 5-switch diagonal crossover exactly)
   - `RAW_CURVE_R_OUTER = RAW_CURVE_R + 2.0f * RAW_D_OFFSET` (`~4.75736f`)
   - `RAW_TRACK_TOP_Y = 0.14f`, `RAW_H_ELEV = 1.45f`, `RAW_L_RAMP = RAW_L_BASE * 2.0f`
4. **`Mat4::rotateY(a)` handedness (`src/core/math.hpp`)**:
   - `Mat4::rotateY(+a)` maps `(+1, 0, 0) → (cos a, 0, -sin a)` (rotates toward `-Z`). Keep this in mind for doors, roofs, and directional props.
5. **Mesh winding & Z-fighting rules (`src/gfx/mesh.cpp`, `src/world/part_meshes.cpp`)**:
   - `MeshBuilder::addCylinder` side-wall triangles are wound **outward CCW** (previously inverted, causing hollow boilers). Preserve outward CCW winding for all new geometry.
   - `MeshBuilder::addBeveledBox` insets non-dominant axes by `eps = m_max(b * 0.04f, 0.004f)` to prevent self-Z-fighting.
   - Avoid coplanar or overlapping faces across meshes:
     - Place building walls strictly **above** stone plinths.
     - Keep corner boards (`knutar`) strictly above plinths and proud of wall faces.
     - Separate door frames, doors, window frames, muntins, and glass onto distinct Z/X planes.
     - Keep Brio wooden plaque trees (`PART_TREE_PINE`, `PART_TREE_OAK`, `PART_TREE_AUTUMN`) and safari plaques (`PART_WOOD_ANIMALS`) on non-overlapping Y tiers, distinct lobe depths, and well-separated painted front/back panel Z offsets.
     - Offset overlapping track branch/groove strips slightly in Y on switches, crossings, and Brio arcs.
6. **Always regenerate `web/game.wasm.js`**: Side Panel previews can enforce strict CSP blocking raw `.wasm` fetches; always build via `make` so `web/game.wasm.js` stays in sync with `web/game.wasm`.

## User Preferences & Established Game Design

- **Language**: Always reply to the user in **Swedish**. All UI text, part names, descriptions, and search tags are in Swedish.
- **Build mode controls**:
  - Auto-snap placed parts to open ports of existing parts and align direction automatically.
  - `←` / `→`: Rotate part / cycle snap direction (not `R`).
  - `F`: Flip direction, `Del`: delete mode, `WASD`: pan, right-drag: orbit, scroll: zoom.
  - Searchable, scrollable parts drawer (`☰ Delar`) with category tabs (`Alla`, `Lok`, `Vagnar`, etc.).
- **Driving mode controls**:
  - Clicking **`Kör`** highlights all locomotives on the track; clicking one transitions smoothly to **3rd-person chase view** slightly behind and above the loco (smoke must not block the camera).
  - `↑` / `↓`: **Cruise-control** speed hold (speed does **not** decay when keys are released), with a **0.8 s** stationary pause when switching between forward and reverse.
  - `←` / `→`: Switch upcoming facing-point junctions shown by clear 3D arrows ahead, locked once within `LOCK_DISTANCE` so switches cannot be flipped too late.
  - Moving locomotives **keep running** even when zoomed out in build mode or selecting another loco.
- **Visual & world rules**:
  - **Märklin**: Green diorama grass board + framed sky/hills backdrop inside the 1990s Swedish bedroom.
  - **Brio**: Pale beechwood tracks directly on the bare pinewood bedroom floor — **do NOT add any rug/mat in Brio mode**.
  - **Global Illumination**: On by default (`GI: På`, toggleable in top bar).
  - **Occlusion see-through**: Objects between the camera and the locomotive/focus fade transparently (`occludeFade` + bedroom cutaway cone).
  - **Surface placement** (`src/world/surface_snap.hpp`): `PART_PEOPLE`, `PART_HEDGE`, and trees can be placed on top of station platforms, tunnel roofs, and road plazas.
- **Special parts & demo layout rules (`loadDemoLayout` in `src/game/game.cpp`)**:
  - `PART_STATION` and `PART_DEPOT` are both **`KIND_TRACK`** pieces of length **`2 * L_BASE`**.
  - `PART_DEPOT` (`Lokstall`) has rails running straight through and hinged double doors on **both ends** (`z = 0` and `z = 2 * L_BASE`). Doors open outward automatically when any locomotive or wagon approaches/enters and close when it leaves (`submitDepotDoors`, `doorOpen0` / `doorOpen1`).
  - `PART_BUMPER` (`Stoppbock` / `Stoppkloss`): The **red buffer face** (and dark steel buffer pads in Märklin) faces incoming trains (`-Z`, toward port 0), with support braces behind (`+Z`). Stopping path length is `L_SHORT * 0.28f`.
  - Keep demo layout topology intact (no standalone `Kryssmärke` placed in the demo layout; `PART_DEPOT` connected onto `dp0` port 1 off `r0` port 2).
  - **Startup rolling stock**: Only the grey steam locomotive (`PART_LOCO_1` / `Ånglok BR 89`) starts on the rails, parked forward right at `Tågstation` (`st`, `s = L_BASE * 1.0f`, `dir = 1`). No other locomotives or wagons start placed.

## Current Status

- All **61 parts** implemented and styled for both Märklin and Brio (including `PART_RED_TUNNEL`, `PART_METRO_STATION`, `PART_CARGO_SHIP`, `PART_WOOD_ANIMALS`, and procedural `PART_FLEX`).
- Recent completed & visually verified fixes:
  - Authentic Brio overhaul with curved smooth roofs (`addVaultTube` / fixed `rotateZ` tilt).
  - Solid grey steam locomotive boiler (`addCylinder` winding fix).
  - Drive-through `PART_DEPOT` (`KIND_TRACK`, 2× `Rakspår`) with auto-opening/closing double doors on both ends in both Märklin and Brio.
  - Demo starts with only `PART_LOCO_1` at `Tågstation`, with `c0` as `PART_SWITCH_LEFT` providing an open straight exit from the platform.
  - Both Märklin & Brio bumpers correctly oriented (`-Z` facing incoming train).
  - Z-fighting eliminated across `addBeveledBox`, Brio plaque trees & safari animals, Brio joints/arc grooves, switches/crossings, and building plinths/corner boards/windows (`PART_STATION`, `PART_STUGA`, `PART_SIGNAL_BOX`, `PART_CHURCH`, `PART_VILLA`, `PART_KIOSK`, `PART_BARN`, `PART_ROWHOUSE`).
  - Left-aligned wooden **TUFF-TUFF** main menu with inline SVG logo, `ÄVENTYRET PÅ RÄLS`, green `SPELA` button (opens Märklin/Brio selector), `BANOR`, `INSTÄLLNINGAR` (quality/DPR, GI, audio persisted in `localStorage`), `AVSLUTA`, corner mute/`i` buttons, and topbar `☰ Meny`.
  - Performance optimizations: 5-tap PCF shadow, 8-tap RSM GI (distance-skipped >22 units), cached shadow/RSM passes driven by `markLightingDirty()` & `sceneDynamic`, texture-sorted opaque draws, deduplicated uniforms/WebGL state binds, cached TypedArray views, `bufferSubData` mesh updates, and zero-thrash `updateHud()`.
  - **`PART_FLEX` / `TOOL_CONNECT` (`🔗 Koppla ihop`, hotkey `C`) & Dual-Port Auto-Orient**: Procedural 3D cubic-Hermite spline track bridging any two open track ends across arbitrary X/Z, angle, and elevation (`y = 0` ↔ `H_ELEV`), automatic piers & guardrails on elevated spans, live translucent ghost preview & glowing port chevrons, seamless rebuild on Märklin ↔ Brio switch, plus relaxed `CONNECT_EPS` (`0.18f * PART_SCALE`, `dot <= -0.90f`) and auto-flipping 2-port snapping.
- **Build**: 0 warnings (`web/game.wasm` 358 KB, `web/game.wasm.js` 1706 KB, 26 imports, CSP-safe).
- **Tests**: **19/19** passing in `make test` (including Test 18 for demo `Växel vänster` exit and Test 19 for `PART_FLEX` 3D spline closure, bidirectional loco+wagon traversal & Dual-Port Auto-Orient).
- **Console errors**: **0** JS/WebGL errors in browser verification.
