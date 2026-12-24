#ifndef K22_ACKNEX_TYPES_H
#define K22_ACKNEX_TYPES_H

/* =========================================================================
 * Conitec 3D GameStudio / Acknex A6.31 SDK Types & Constants (Kabus 22)
 * Target ABI: x86-32 (MSVC 7.1, 32-bit pointers, 4-byte natural alignment)
 * Parses identically under Clang C11/C++17 and Ghidra 12.2 CParserUtils.
 * ========================================================================= */

#ifdef __GHIDRA__
typedef signed char        int8_t;
typedef short              int16_t;
typedef int                int32_t;
typedef long long          int64_t;
typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;
typedef unsigned long long uint64_t;
#ifndef DECOMP_STATIC_ASSERT
#define DECOMP_STATIC_ASSERT(expr, msg)
#endif
#else
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifndef DECOMP_STATIC_ASSERT
#ifdef __cplusplus
#define DECOMP_STATIC_ASSERT(expr, msg) static_assert(expr, msg)
#else
#define DECOMP_STATIC_ASSERT(expr, msg) _Static_assert(expr, msg)
#endif
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------
 * Acknex 22.10 Fixed-Point Scalar (`var`)
 * ------------------------------------------------------------------------- */
typedef int32_t var;

#define ACK_FIXED_SHIFT        10
#define ACK_FIXED_SCALE        1024
#define ACK_VAR_FROM_INT(x)    ((var)((int32_t)(x) << ACK_FIXED_SHIFT))
#define ACK_INT_FROM_VAR(x)    ((int32_t)((var)(x) >> ACK_FIXED_SHIFT))
#define ACK_FLOAT_FROM_VAR(x)  ((float)(x) * 0.0009765625f)

/* -------------------------------------------------------------------------
 * Engine Flags & Handles (Conitec atypes.h)
 * ------------------------------------------------------------------------- */
#define ACK_ON                 1
#define ACK_OFF                0

/* ENTITY.flags */
#define FLAG1                  (1 << 0)
#define FLAG2                  (1 << 1)
#define FLAG3                  (1 << 2)
#define FLAG4                  (1 << 3)
#define FLAG5                  (1 << 4)
#define FLAG6                  (1 << 5)
#define FLAG7                  (1 << 6)
#define FLAG8                  (1 << 7)

#define INVISIBLE              (1 << 8)
#define PASSABLE               (1 << 9)
#define TRANSLUCENT            (1 << 10)
#define ORIENTED               (1 << 12)
#define OVERLAY                (1 << 12)
#define FACING                 (1 << 13)
#define ZNEAR                  (1 << 14)
#define NOFILTER               (1 << 16)
#define UNLIT                  (1 << 17)
#define SHADOW                 (1 << 18)
#define LIGHT                  (1 << 19)
#define NOFOG                  (1 << 20)
#define BRIGHT                 (1 << 21)
#define DECAL                  (1 << 22)
#define METAL                  (1 << 22)
#define CAST                   (1 << 23)
#define POLYGON                (1 << 26)

/* ENTITY.smask */
#define NOSEND_TYPE            (1 << 0)
#define NOSEND_SCALE           (1 << 1)
#define NOSEND_ORIGIN          (1 << 2)
#define NOSEND_ANGLES          (1 << 3)
#define NOSEND_FRAME           (1 << 4)
#define NOSEND_SKIN            (1 << 5)
#define NOSEND_FLAGS           (1 << 6)
#define NOSEND_AMBIENT         (1 << 7)
#define NOSEND_ALPHA           (1 << 8)
#define NOSEND_LIGHT           (1 << 9)
#define NOSEND_COLOR           (1 << 10)
#define NOSEND_UV              (1 << 11)
#define NOSEND_SOUND           (1 << 12)
#define NOSEND_ATTACH          (1 << 13)
#define NOSEND                 (1 << 15)
#define SEND_NOW               (1 << 20)

/* ENTITY.flags2 */
#define UNTOUCHABLE            (1 << 0)
#define SPOTLIGHT              (1 << 1)
#define DIRECTIONAL            (1 << 2)
#define SKY                    (1 << 17)
#define DOME                   (1 << 18)
#define SCENE                  (1 << 19)
#define CUBE                   (1 << 20)
#define CYLINDER               (1 << 21)
#define LOCAL                  (1 << 25)

/* ENTITY.eflags */
#define FAT                    (1 << 0)
#define NARROW                 (1 << 1)
#define CLIPPED                (1 << 21)

/* Events & ENTITY.emask */
#define EVENT_SURFACE          1
#define EVENT_ENTITY           2
#define EVENT_STUCK            3
#define EVENT_PUSH             4
#define EVENT_IMPACT           5
#define EVENT_FRICTION         6
#define EVENT_DETECT           7
#define EVENT_SCAN             8
#define EVENT_SHOOT            9
#define EVENT_TRIGGER          10
#define EVENT_SONAR            11
#define EVENT_FRAME            12
#define EVENT_RECEIVE          13
#define EVENT_BUTTONUP         15
#define EVENT_TOUCH            16
#define EVENT_RELEASE          17
#define EVENT_CLICK            18
#define EVENT_RIGHTCLICK       19
#define EVENT_DISCONNECT       20

#define DYNAMIC                (1 << 0)
#define ENABLE_SURFACE         (1 << EVENT_SURFACE)
#define ENABLE_ENTITY          (1 << EVENT_ENTITY)
#define ENABLE_STUCK           (1 << EVENT_STUCK)
#define ENABLE_PUSH            (1 << EVENT_PUSH)
#define ENABLE_IMPACT          (1 << EVENT_IMPACT)
#define ENABLE_FRICTION        (1 << EVENT_FRICTION)
#define ENABLE_DETECT          (1 << EVENT_DETECT)
#define ENABLE_SCAN            (1 << EVENT_SCAN)
#define ENABLE_SHOOT           (1 << EVENT_SHOOT)
#define ENABLE_TRIGGER         (1 << EVENT_TRIGGER)
#define ENABLE_SONAR           (1 << EVENT_SONAR)
#define ENABLE_FRAME           (1 << EVENT_FRAME)
#define ENABLE_RECEIVE         (1 << EVENT_RECEIVE)
#define ENABLE_BUTTONUP        (1 << EVENT_BUTTONUP)
#define ENABLE_TOUCH           (1 << EVENT_TOUCH)
#define ENABLE_RELEASE         (1 << EVENT_RELEASE)
#define ENABLE_CLICK           (1 << EVENT_CLICK)
#define ENABLE_RIGHTCLICK      (1 << EVENT_RIGHTCLICK)
#define ENABLE_DISCONNECT      (1 << EVENT_DISCONNECT)

/* c_trace / c_move mode flags */
#define IGNORE_ME              (1 << 0)
#define IGNORE_YOU             (1 << 1)
#define IGNORE_PASSABLE        (1 << 2)
#define IGNORE_PASSENTS        (1 << 3)
#define IGNORE_MODELS          (1 << 4)
#define IGNORE_SPRITES         (1 << 5)
#define IGNORE_CONTENT         (1 << 6)
#define IGNORE_MAPS            (1 << 7)
#define IGNORE_WORLD           (1 << 8)
#define IGNORE_PUSH            (1 << 9)
#define ACTIVATE_SHOOT         (1 << 10)
#define ACTIVATE_SONAR         (1 << 11)
#define ACTIVATE_TRIGGER       (1 << 12)
#define USE_BOX                (1 << 13)
#define GET_HITVERTEX          (1 << 14)
#define USE_AXIS               (1 << 15)
#define USE_AXISR              (1 << 16)
#define SCAN_TEXTURE           (1 << 16)
#define USE_AABB               (1 << 17)
#define GLIDE                  (1 << 18)
#define USE_POLYGON            (1 << 19)
#define IGNORE_FLAG            (1 << 21)

/* scan flags */
#define SCAN_ENTS              (0 << 14)
#define SCAN_PATHS             (2 << 14)
#define SCAN_NODES             (3 << 14)
#define SCAN_POS               (4 << 14)
#define SCAN_LIGHTS            (5 << 14)
#define SCAN_LIMIT             (1 << 18)

/* save flags */
#define SV_VARS                (1 << 0)
#define SV_INFO                (1 << 1)
#define SV_STRINGS             (1 << 2)
#define SV_POINTERS            (1 << 3)
#define SV_BMAPS               (1 << 4)
#define SV_FUNCTIONS           (1 << 5)
#define SV_KEYS                (1 << 6)
#define SV_LEVEL               (1 << 7)
#define SV_SKY                 (1 << 8)
#define SV_VIEWS               (1 << 9)
#define SV_PANELS              (1 << 10)
#define SV_SYS                 (1 << 12)
#define SV_MATERIAL            (1 << 13)
#define SV_PATH                (1 << 14)
#define SV_STRUCT              (1 << 15)
#define SV_PHYSICS             (1 << 17)
#define SV_ALL                 0x000FFFFF

/* particle flags */
#define STREAK                 (1 << 8)
#define BEAM                   (1 << 9)
#define MOVE                   (1 << 11)

/* material flags */
#define TANGENT                (1 << 16)
#define ENABLE_RENDER          (1 << 17)
#define ENABLE_VIEW            (1 << 18)
#define ENABLE_TREE            (1 << 19)

/* bitmap flags */
#define BMPF_ARGB              (1 << 8)
#define BMPF_SAVE              (1 << 9)
#define BMPF_MIPMAPS           (1 << 10)

/* text, view & panel flags */
#define CENTER_X               (1 << 8)
#define CENTER_Y               (1 << 9)
#define CONDENSED              (1 << 13)
#define WIREBOX                (1 << 13)
#define VISIBLE                (1 << 14)
#define AUDIBLE                (1 << 15)
#define WIREFRAME              (1 << 16)
#define NOCULL                 (1 << 18)
#define FILTER                 (1 << 20)
#define NOFLAG1                (1 << 21)

/* network & physics constants */
#define CONNECT_SERVER         1
#define CONNECT_CLIENT         2
#define SEND_VEC               1
#define SEND_ALL               2
#define SEND_RATE              4
#define SEND_UNRELIABLE        8
#define ANM_CYCLE              (1 << 0)
#define ANM_ADD                (1 << 1)
#define ANM_SKIP               (1 << 2)
#define PH_RIGID               1
#define PH_WAVE                2
#define PH_BOX                 0
#define PH_SPHERE              1
#define PH_CYLINDER            2
#define PH_POLY                3
#define PH_BALL                1
#define PH_HINGE               2
#define PH_SLIDER              3
#define PH_WHEEL               4
#define RUN_MAIN               (1 << 0)
#define RUN_LEVEL              (1 << 1)
#define RUN_MODEL              (1 << 2)

/* C_LINK handle type tags ((uint32_t)link.index >> 24) */
#define HBYTE_ENTITY           4
#define HBYTE_ENTITY_LOCAL     5
#define HBYTE_ENTITY_LAYER     8
#define HBYTE_STRING           10
#define HBYTE_FONT             11
#define HBYTE_BMAP             12
#define HBYTE_MATERIAL         13
#define HBYTE_SOUND            14
#define HBYTE_TEXT             20
#define HBYTE_PANEL            21
#define HBYTE_VIEW             22
#define HBYTE_PARTICLE         23

/* -------------------------------------------------------------------------
 * Core 32-Bit Acknex Object Structs
 * ------------------------------------------------------------------------- */
#pragma pack(push, 4)

struct AcknexTypesC_LINK;
struct AcknexTypesSTRING;
struct AcknexTypesSOUND;
struct AcknexTypesBMAP;
struct AcknexTypesMATERIAL;
struct AcknexTypesENTITY;
struct AcknexTypesPARTICLE;
struct AcknexTypesFONT;
struct AcknexTypesTEXT;
struct AcknexTypesPANEL;
struct AcknexTypesVIEW;

typedef struct AcknexTypesVECTOR {
    var x;
    var y;
    var z;
} AcknexTypesVECTOR;

typedef struct AcknexTypesCOLOR {
    var blue;
    var green;
    var red;
} AcknexTypesCOLOR;

typedef struct AcknexTypesCOLOR4 {
    var blue;
    var green;
    var red;
    var alpha;
} AcknexTypesCOLOR4;

typedef struct AcknexTypesANGLE {
    var pan;
    var tilt;
    var roll;
} AcknexTypesANGLE;

typedef struct AcknexTypesC_LINK {
    int32_t        index;
    struct AcknexTypesC_LINK *next;
    char          *name;
} AcknexTypesC_LINK;

typedef uint8_t *EVENT;

typedef struct AcknexTypesSTRING {
    AcknexTypesC_LINK  link;
    char   *chars;
    int32_t length;
    int32_t flags;
} AcknexTypesSTRING;

typedef struct AcknexTypesSOUND {
    AcknexTypesC_LINK   link;
    int32_t  length;
    uint8_t *buffer;
    int32_t  type;
} AcknexTypesSOUND;

typedef struct AcknexTypesBMAP {
    AcknexTypesC_LINK   link;
    int32_t  width;
    int32_t  height;
    int32_t  bytespp;
    void    *ptr;
    uint8_t *pixels;
    int32_t  flags;
    void    *d3dtex;
} AcknexTypesBMAP;

typedef struct AcknexTypesMATERIAL {
    AcknexTypesC_LINK   link;
    var      ambient_blue;
    var      ambient_green;
    var      ambient_red;
    var      diffuse_blue;
    var      diffuse_green;
    var      diffuse_red;
    var      specular_blue;
    var      specular_green;
    var      specular_red;
    var      emissive_blue;
    var      emissive_green;
    var      emissive_red;
    var      map_blue;
    var      map_green;
    var      map_red;
    var      alpha;
    var      power;
    var      sun_albedo;
    var      scale1;
    var      scale2;
    var      cycle;
    var      skill[20];
    float    matrix[16];
    int32_t  flags;
    char    *effect;
    int32_t  unused;
    AcknexTypesBMAP    *skin[4];
    EVENT    event;
} AcknexTypesMATERIAL;

typedef struct AcknexTypesENTITY {
    AcknexTypesC_LINK    link;
    char     *type;
    var       x;
    var       y;
    var       z;
    var       pan;
    var       tilt;
    var       roll;
    var       scale_x;
    var       scale_y;
    var       scale_z;
    int32_t   flags;
    var       frame;
    var       nextframe;
    var       skin;
    var       ambient;
    var       albedo;
    var       alpha;
    var       lightrange;
    var       blue;
    var       green;
    var       red;
    int32_t   emask;
    int32_t   eflags;
    AcknexTypesVECTOR    bmin;
    AcknexTypesVECTOR    bmax;
    var       trigger_range;
    var       push;
    var       floor_dist;
    int32_t   smask;
    int32_t   client_id;
    var       skill[100];
    var       pose;
    AcknexTypesMATERIAL *material;
    int32_t   intern1[3];
    int32_t   flags2;
    char     *attachname;
    EVENT     event;
    EVENT     local;
    var       layer;
    int32_t   intern2;
    char     *string1;
    char     *string2;
} AcknexTypesENTITY;

typedef struct AcknexTypesPARTICLE {
    AcknexTypesC_LINK  link;
    var     lifespan;
    var     x;
    var     y;
    var     z;
    var     vel_x;
    var     vel_y;
    var     vel_z;
    var     size;
    AcknexTypesBMAP   *bmap;
    EVENT   event;
    int32_t flags;
    var     skill_x;
    var     skill_y;
    var     skill_z;
    var     gravity;
    var     unused;
    var     alpha;
    AcknexTypesENTITY *creator;
    var     blue;
    var     green;
    var     red;
    var     skill[4];
} AcknexTypesPARTICLE;

typedef struct AcknexTypesFONT {
    AcknexTypesC_LINK  link;
    int32_t dx;
    int32_t dy;
    int32_t num;
    int32_t cpl;
    char   *type;
    AcknexTypesBMAP    bmap;
} AcknexTypesFONT;

typedef struct AcknexTypesTEXT {
    AcknexTypesC_LINK   link;
    int32_t  type;
    var      layer;
    var      pos_x;
    var      pos_y;
    int32_t  flags;
    var      alpha;
    var      offset_y;
    var      size_y;
    AcknexTypesFONT    *font;
    int32_t  length;
    AcknexTypesSTRING **string;
    var      scale_x;
    var      scale_y;
    var      blue;
    var      green;
    var      red;
    var      strings;
} AcknexTypesTEXT;

typedef struct AcknexTypesPANEL {
    AcknexTypesC_LINK  link;
    int32_t type;
    var     layer;
    var     pos_x;
    var     pos_y;
    int32_t flags;
    var     alpha;
    AcknexTypesBMAP   *bmap;
    var     scale_x;
    var     scale_y;
    var     blue;
    var     green;
    var     red;
    var     size_x;
    var     size_y;
    var     angle;
} AcknexTypesPANEL;

typedef struct AcknexTypesVIEW {
    AcknexTypesC_LINK       link;
    int32_t      type;
    var          layer;
    var          pos_x;
    var          pos_y;
    int32_t      flags;
    var          size_x;
    var          size_y;
    var          x;
    var          y;
    var          z;
    var          pan;
    var          tilt;
    var          roll;
    var          offset_x;
    var          offset_y;
    var          arc;
    var          aspect;
    var          ambient;
    var          fog;
    var          alpha;
    var          portal_x;
    var          portal_y;
    var          portal_z;
    var          pnormal_x;
    var          pnormal_y;
    var          pnormal_z;
    var          fog_start;
    var          fog_end;
    var          unused;
    AcknexTypesENTITY      *genius;
    struct AcknexTypesVIEW *portal;
    AcknexTypesBMAP        *bmap;
    var          clip_near;
    var          clip_far;
} AcknexTypesVIEW;

#pragma pack(pop)

/* -------------------------------------------------------------------------
 * Compile-Time ABI & Offset Verification (x86-32)
 * ------------------------------------------------------------------------- */
#if defined(__i386__) || defined(_M_IX86)
DECOMP_STATIC_ASSERT(sizeof(var) == 4, "Acknex var must be 4 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesVECTOR) == 0x0C, "VECTOR must be 0x0C bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesCOLOR) == 0x0C, "COLOR must be 0x0C bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesCOLOR4) == 0x10, "COLOR4 must be 0x10 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesANGLE) == 0x0C, "ANGLE must be 0x0C bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesC_LINK) == 0x0C, "C_LINK must be 0x0C bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesSTRING) == 0x18, "STRING must be 0x18 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesSOUND) == 0x18, "SOUND must be 0x18 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesBMAP) == 0x28, "BMAP must be 0x28 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesMATERIAL) == 0x110, "MATERIAL must be 0x110 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesENTITY) == 0x258, "ENTITY must be 0x258 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesPARTICLE) == 0x70, "PARTICLE must be 0x70 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesFONT) == 0x48, "FONT must be 0x48 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesTEXT) == 0x50, "TEXT must be 0x50 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesPANEL) == 0x48, "PANEL must be 0x48 bytes");
DECOMP_STATIC_ASSERT(sizeof(AcknexTypesVIEW) == 0x94, "VIEW must be 0x94 bytes");

DECOMP_STATIC_ASSERT(offsetof(AcknexTypesENTITY, flags) == 0x34, "ENTITY.flags offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesENTITY, skill) == 0x94, "ENTITY.skill offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesENTITY, flags2) == 0x238, "ENTITY.flags2 offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesENTITY, string2) == 0x254, "ENTITY.string2 offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesVIEW, flags) == 0x1C, "VIEW.flags offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesVIEW, arc) == 0x48, "VIEW.arc offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesVIEW, bmap) == 0x88, "VIEW.bmap offset mismatch");
DECOMP_STATIC_ASSERT(offsetof(AcknexTypesVIEW, clip_far) == 0x90, "VIEW.clip_far offset mismatch");
#endif

#ifdef __cplusplus
}
#endif

#endif /* K22_ACKNEX_TYPES_H */
