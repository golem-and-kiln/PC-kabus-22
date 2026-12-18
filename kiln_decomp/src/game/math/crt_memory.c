/* CRT math thunks, std::vector<u32> range/capacity operations, and SEH cleanup/throw helpers. */

#include "math/crt_memory.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const void *const s_std_logic_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_std_length_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_length_error_throw_info[4] = {
    NULL,
    (const void *)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static void throw_vector_length_error(void)
{
    K22StdString msg_str;
    K22StdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", 18U);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_std_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_length_error_throw_info);
}

/* Catch funclet for ReserveDwordVector: frees temporary buffer and rethrows. */
void CRT_CatchReserveDwordVector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Catch funclet for InsertVertex44Vector: frees temporary buffer and rethrows. */
void CRT_CatchInsertVertex44Vector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Catch funclet for InsertStruct64Vector: frees temporary buffer and rethrows. */
void CRT_CatchInsertStruct64Vector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Catch funclet for InsertStruct24Vector: frees temporary buffer and rethrows. */
void CRT_CatchInsertStruct24Vector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Catch funclet for VectorReservePointerCapacity: frees temporary buffer and rethrows. */
void CRT_CatchVectorReservePointer(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Float wrapper around double-precision fabs(). */
f32 CRT_Thunk_fabs(f32 value)
{
    return (f32)fabs((f64)value);
}

/* Copies a 32-bit element range [first, last) backward so it ends at dst_end. */
void CRT_CopyDwordRangeBackward(const u32 *first, const u32 *last, u32 *dst_end)
{
    ptrdiff_t count = last - first;

    memmove(dst_end - count, first, (size_t)count * sizeof(u32));
}

/* Float wrapper around double-precision pow(). */
f32 CRT_Thunk_pow(f32 base, f32 exponent)
{
    return (f32)pow((f64)base, (f64)exponent);
}

/* Copies a 32-bit element range [first, last) forward to dst and returns the new end pointer. */
u32 *CRT_CopyDwordRangeForward(const u32 *first, const u32 *last, u32 *dst)
{
    size_t count = (size_t)(last - first);

    memmove(dst, first, count * sizeof(u32));
    return dst + count;
}

/* Copies a 32-bit element range [first, last) to dst and returns the new end pointer. */
u32 *CRT_CopyDwordRangeTail(const u32 *first, const u32 *last, u32 *dst)
{
    size_t count = (size_t)(last - first);

    memmove(dst, first, count * sizeof(u32));
    return dst + count;
}

/* Frees every non-NULL node and its inner buffer in [first, last), returning result_code. */
u8 CRT_FreeFirstActiveNodeBuffer(
    K22ActiveNode **first,
    K22ActiveNode **last,
    u8 result_code)
{
    while (first != last) {
        K22ActiveNode *node = *first;
        if (node != NULL) {
            free(node->buffer);
            free(node);
        }
        first += 1;
    }
    return result_code;
}

/* Copy-constructs a std::logic_error exception and duplicates its std::string payload. */
K22StdLogicError *CRT_CopyConstructException(
    K22StdLogicError *self,
    const K22StdLogicError *other)
{
    crt_exception_exception_005bae12(self, other);
    self->vtable = s_std_logic_error_vtable;
    self->message.size = 0U;
    self->message.res = K22_STD_STRING_SSO_INIT;
    self->message.storage.inline_buf[0] = '\0';
    CRT_StringAssignSubstring(&self->message, &other->message, 0U, K22_STD_STRING_NPOS);
    return self;
}

/* Throws std::length_error("vector<T> too long") for general vector overflow. */
void CRT_ThrowVectorTooLong(void)
{
    throw_vector_length_error();
}

/* Throws std::length_error("vector<T> too long") for geometry/ODE vector overflow. */
void CRT_ThrowVectorTooLongGeometry(void)
{
    throw_vector_length_error();
}

/* Ensures vec has capacity for at least new_capacity 32-bit elements. */
void CRT_VectorReservePointerCapacity(K22Uint32Vector *vec, u32 new_capacity)
{
    u32 current_cap;

    if (new_capacity > K22_VEC_MAX_DWORDS) {
        CRT_ThrowVectorTooLongGeometry();
    }

    current_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    if (current_cap < new_capacity) {
        u32 byte_size = new_capacity * (u32)sizeof(u32);
        u32 *new_buf = (u32 *)crt_operator_new(byte_size);
        u32 current_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);

        CCollisionBsp_UninitializedCopyDwordVectorRange(vec->first, vec->last, new_buf);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_capacity;
        vec->last = new_buf + current_size;
        vec->first = new_buf;
    }
}

/* Inserts count copies of *value_ptr at position where inside vec. */
void CRT_InsertUint32VectorRange(
    K22Uint32Vector *vec,
    u32 *where,
    u32 count,
    const u32 *value_ptr)
{
    u32 fill_value = *value_ptr;
    u32 current_cap;
    u32 current_size;

    if (count == 0U) {
        return;
    }

    current_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    current_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if ((K22_VEC_MAX_DWORDS - current_size) < count) {
        CRT_ThrowVectorTooLongGeometry();
    }

    current_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if (current_cap < (current_size + count)) {
        u32 half_cap = current_cap >> 1U;
        u32 new_cap = ((K22_VEC_MAX_DWORDS - half_cap) < current_cap)
            ? 0U
            : (current_cap + half_cap);
        u32 *new_buf;
        size_t prefix_count;
        u32 *after_fill;
        size_t suffix_count;
        u32 old_size;

        if (new_cap < (current_size + count)) {
            new_cap = current_size + count;
        }
        new_buf = (u32 *)crt_operator_new(new_cap * (u32)sizeof(u32));
        prefix_count = (size_t)(where - vec->first);
        memmove(new_buf, vec->first, prefix_count * sizeof(u32));
        after_fill = CPhysicsOde_FillDwordRange(new_buf + prefix_count, count, &fill_value);
        suffix_count = (size_t)(vec->last - where);
        memmove(after_fill, where, suffix_count * sizeof(u32));

        old_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + old_size + count;
        vec->first = new_buf;
    } else {
        u32 tail_count = (u32)(vec->last - where);

        if (tail_count < count) {
            CRT_CopyDwordRangeTail(where, vec->last, where + count);
            CPhysicsOde_FillDwordRange(vec->last, count - tail_count, &fill_value);
            vec->last += count;
            CPhysicsOde_FillDwordVectorRange(where, vec->last - count, &fill_value);
        } else {
            u32 *old_last = vec->last;
            u32 *split = old_last - count;

            vec->last = CRT_CopyDwordRangeTail(split, old_last, old_last);
            CRT_CopyDwordRangeBackward(where, split, old_last);
            CPhysicsOde_FillDwordVectorRange(where, where + count, &fill_value);
        }
    }
}
