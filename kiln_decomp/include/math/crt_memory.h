#ifndef K22_MATH_CRT_MEMORY_H
#define K22_MATH_CRT_MEMORY_H

/* =========================================================================
 * Kabus 22 CRT Memory, Vector Range & Exception Runtime Helpers
 * ========================================================================= */

#include "engine_globals.h"
#include "math/crt_string.h"

#define K22_VEC_MAX_DWORDS 0x3FFFFFFFU

#pragma pack(push, 4)

typedef struct K22Uint32Vector {
    u32  allocator_pad;
    u32 *first;
    u32 *last;
    u32 *end;
} K22Uint32Vector;

typedef struct K22ActiveNode {
    u32   pad_0x00[3];
    void *buffer;
} K22ActiveNode;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22Uint32Vector) == 0x10, "K22Uint32Vector must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22Uint32Vector, first) == 0x04, "K22Uint32Vector.first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Uint32Vector, last) == 0x08, "K22Uint32Vector.last mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Uint32Vector, end) == 0x0C, "K22Uint32Vector.end mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ActiveNode, buffer) == 0x0C, "K22ActiveNode.buffer mismatch");

/* Cross-module vector & CRT helpers declared in config/symbol_addrs.txt */
u32  *CPhysicsOde_FillDwordRange(u32 *dst, u32 count, const u32 *value_ptr);
void  CPhysicsOde_FillDwordVectorRange(u32 *first, u32 *last, const u32 *value_ptr);
u32  *CCollisionBsp_UninitializedCopyDwordVectorRange(const u32 *first, const u32 *last, u32 *dst);
void *crt_exception_exception_005bae12(void *self, const void *other);

void              CRT_CatchReserveDwordVector(void *allocated_buf);
void              CRT_CatchInsertVertex44Vector(void *allocated_buf);
void              CRT_CatchInsertStruct64Vector(void *allocated_buf);
void              CRT_CatchInsertStruct24Vector(void *allocated_buf);
void              CRT_CatchVectorReservePointer(void *allocated_buf);
f32               CRT_Thunk_fabs(f32 value);
void              CRT_CopyDwordRangeBackward(const u32 *first, const u32 *last, u32 *dst_end);
f32               CRT_Thunk_pow(f32 base, f32 exponent);
u32              *CRT_CopyDwordRangeForward(const u32 *first, const u32 *last, u32 *dst);
u32              *CRT_CopyDwordRangeTail(const u32 *first, const u32 *last, u32 *dst);
u8                CRT_FreeFirstActiveNodeBuffer(K22ActiveNode **first, K22ActiveNode **last, u8 result_code);
K22StdLogicError *CRT_CopyConstructException(K22StdLogicError *self, const K22StdLogicError *other);
void              CRT_ThrowVectorTooLong(void);
void              CRT_ThrowVectorTooLongGeometry(void);
void              CRT_VectorReservePointerCapacity(K22Uint32Vector *vec, u32 new_capacity);
void              CRT_InsertUint32VectorRange(K22Uint32Vector *vec, u32 *where, u32 count, const u32 *value_ptr);

#endif /* K22_MATH_CRT_MEMORY_H */
