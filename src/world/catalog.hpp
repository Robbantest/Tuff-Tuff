#pragma once

#include "core/math.hpp"
#include "core/containers.hpp"

enum TrainSystem : i32 {
    SYSTEM_MARKLIN = 0,
    SYSTEM_BRIO    = 1
};

enum PartCategory : i32 {
    CAT_TRACKS    = 0,
    CAT_LOCOS     = 1,
    CAT_WAGONS    = 2,
    CAT_BUILDINGS = 3,
    CAT_TUNNELS   = 4,
    CAT_SIGNS     = 5,
    CAT_SCENERY   = 6,
    CAT_COUNT
};

enum PartKind : i32 {
    KIND_TRACK   = 0,
    KIND_LOCO    = 1,
    KIND_WAGON   = 2,
    KIND_SCENERY = 3
};

enum SwitchKind : i32 {
    SW_NONE      = 0,
    SW_LEFT      = 1,
    SW_RIGHT     = 2,
    SW_Y         = 3,
    SW_THREE_WAY = 4
};

// Realistic model-train scale factor inside the 1990s Swedish bedroom (even more buildable area!)
constexpr f32 PART_SCALE        = 0.28f;

// Raw procedural mesh geometry constants (exact 45-deg loop & siding math)
constexpr f32 INV_SQRT2         = 0.7071067811865475244f;
constexpr f32 RAW_CURVE_R       = 3.0f;
constexpr f32 RAW_L_BASE        = RAW_CURVE_R * INV_SQRT2;            // ~2.12132f
constexpr f32 RAW_D_OFFSET      = RAW_CURVE_R * (1.0f - INV_SQRT2); // ~0.87868f
constexpr f32 RAW_L_SHORT       = RAW_D_OFFSET;                     // (sqrt(2)-1)*L_BASE: fits 5-switch diagonal crossover exactly!
constexpr f32 RAW_CURVE_R_OUTER = RAW_CURVE_R + 2.0f * RAW_D_OFFSET;// ~4.75736f
constexpr f32 RAW_TRACK_TOP_Y   = 0.14f;
constexpr f32 RAW_H_ELEV        = 1.45f;                            // Clear train passage under elevated tracks
constexpr f32 RAW_L_RAMP        = RAW_L_BASE * 2.0f;                // Smooth two-segment ramp length

// Scaled world-space track geometry constants
constexpr f32 CURVE_R       = RAW_CURVE_R * PART_SCALE;
constexpr f32 L_BASE        = RAW_L_BASE * PART_SCALE;
constexpr f32 L_SHORT       = RAW_L_SHORT * PART_SCALE;
constexpr f32 D_OFFSET      = RAW_D_OFFSET * PART_SCALE;
constexpr f32 CURVE_R_OUTER = RAW_CURVE_R_OUTER * PART_SCALE;
constexpr f32 TRACK_TOP_Y   = RAW_TRACK_TOP_Y * PART_SCALE;
constexpr f32 H_ELEV        = RAW_H_ELEV * PART_SCALE;
constexpr f32 L_RAMP        = RAW_L_RAMP * PART_SCALE;

// Canonical part IDs (shared layout topology between Märklin & Brio, with
// distinct names, descriptions, colors, and 3D geometry per system)
enum PartId : i32 {
    // Spår (16)
    PART_STRAIGHT = 0,
    PART_STRAIGHT_SHORT,
    PART_STRAIGHT_LONG,
    PART_CURVE_45,
    PART_CURVE_22,
    PART_CURVE_90,
    PART_CURVE_OUTER_45,
    PART_RAMP_PIER,
    PART_RAMP_NO_PIER,
    PART_ELEVATED_CURVE_45,
    PART_SWITCH_LEFT,
    PART_SWITCH_RIGHT,
    PART_SWITCH_Y,
    PART_SWITCH_3WAY,
    PART_CROSSING_90,
    PART_BUMPER,

    // Lok (4)
    PART_LOCO_1,
    PART_LOCO_2,
    PART_LOCO_3,
    PART_LOCO_4,

    // Vagnar (5)
    PART_WAGON_PASSENGER,
    PART_WAGON_CARGO,
    PART_WAGON_TIMBER,
    PART_WAGON_TANK,
    PART_WAGON_MAIL,

    // Stationer & Kranar (7) — PART_STATION is KIND_TRACK (2x straight tracks integrated!)
    PART_STATION,
    PART_DEPOT,
    PART_CRANE,
    PART_STUGA,
    PART_SIGNAL_BOX,
    PART_CHURCH,
    PART_VILLA,

    // Tunnlar & Broar (4) — inline track pieces!
    PART_TUNNEL,
    PART_BRIDGE,
    PART_HIGH_BRIDGE,
    PART_LEVEL_CROSSING,

    // Skyltar & Ljus (5)
    PART_SIGNAL,
    PART_LAMP,
    PART_SIGN_CROSS,
    PART_SIGN_SPEED,
    PART_CATENARY,

    // Omgivning (10)
    PART_TREE_PINE,
    PART_TREE_OAK,
    PART_ROCK,
    PART_CAR,
    PART_ROAD_STRAIGHT,
    PART_ROAD_CURVE,
    PART_HEDGE,
    PART_FENCE,
    PART_BUS,
    PART_TRUCK,
    PART_KIOSK,
    PART_BARN,
    PART_ROWHOUSE,
    PART_TREE_AUTUMN,
    PART_PEOPLE,
    PART_RED_TUNNEL,
    PART_METRO_STATION,
    PART_CARGO_SHIP,
    PART_WOOD_ANIMALS,
    PART_FLEX,

    PART_COUNT
};

struct PartDef {
    PartId id;
    PartCategory category;
    PartKind kind;
    SwitchKind switchKind;
    const char* name;
    const char* desc;
    const char* tags;
    const char* accentHex;
    bool emitsSteam;
    bool emitsLight;
    Vec3 lightColor;
    f32 lightRadius;
    Vec3 lightLocalPos;
    f32 locoHalfLen;
    Vec3 fpCamLocalPos;   // Camera eye relative to loco center (+Z = forward!)
    Vec3 fpLookOffset;    // Look target ahead along +Z
    Vec3 headlightLocalPos;
};

const char* category_label(PartCategory cat);
const PartDef* get_part_def(TrainSystem sys, i32 partId);
void build_catalog_json(TrainSystem sys, StrBuf& out);
