#ifndef K22_TYPES_PHYSICS_H
#define K22_TYPES_PHYSICS_H

/* =========================================================================
 * ODE Rigid Body, Joint, Contact Cluster & Water Ripple Grid Types
 * ========================================================================= */

#include "acknex_types.h"
#include "types/math.h"
#include "types/collision.h"

#pragma pack(push, 4)

typedef struct K22RigidBody {
    void    *ode_body;
    void    *ode_geom;
    AcknexTypesENTITY  *entity;
    s32      body_type;
    K22Vec3f mass_center;
    f32      mass;
    u8       enabled;
    u8       pad_0x0021[3];
} K22RigidBody;

typedef struct K22WaterRippleGrid {
    s32   width;
    s32   height;
    f32  *curr_height;
    f32  *prev_height;
    f32   damping;
} K22WaterRippleGrid;

#pragma pack(pop)

#endif /* K22_TYPES_PHYSICS_H */
