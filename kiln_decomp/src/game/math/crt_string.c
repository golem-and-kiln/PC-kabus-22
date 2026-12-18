/* MSVC 7.1 std::basic_string<char> SSO buffer operations and std::logic_error helpers. */

#include "math/crt_string.h"
#include <stdlib.h>
#include <string.h>

static const void *const s_std_logic_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static char *get_std_string_buf(K22StdString *str)
{
    if (str->res < K22_STD_STRING_SSO_CAP) {
        return str->storage.inline_buf;
    }
    return str->storage.heap_ptr;
}

static const char *get_const_std_string_buf(const K22StdString *str)
{
    if (str->res < K22_STD_STRING_SSO_CAP) {
        return str->storage.inline_buf;
    }
    return str->storage.heap_ptr;
}

/* Catch handler fallback for std::string::_Copy that allocates exact requested size. */
void *CRT_CatchStringReserve(u32 requested_size)
{
    return crt_operator_new(requested_size + 1U);
}

/* Catch handler cleanup for std::string::_Copy that frees heap buffer, resets SSO, and rethrows. */
void CRT_CatchStringReallocate(K22StdString *str)
{
    if (str->res >= K22_STD_STRING_SSO_CAP) {
        free(str->storage.heap_ptr);
    }
    str->res = K22_STD_STRING_SSO_INIT;
    str->size = 0U;
    str->storage.inline_buf[0] = '\0';
    crt_CxxThrowException_8(NULL, NULL);
}

/* Releases the std::string payload of a std::logic_error object and runs base destructor. */
void CRT_FreeStdStringStorage(K22StdLogicError *exc)
{
    exc->vtable = s_std_logic_error_vtable;
    if (exc->message.res >= K22_STD_STRING_SSO_CAP) {
        free(exc->message.storage.heap_ptr);
    }
    exc->message.res = K22_STD_STRING_SSO_INIT;
    exc->message.size = 0U;
    exc->message.storage.inline_buf[0] = '\0';
    crt_proc_005bae5c(exc);
}

/* Commits a newly allocated string buffer after copying old contents and freeing prior heap storage. */
void CRT_StringReallocateBuffer(K22StdString *str, char *new_buf, u32 new_cap, u32 copy_len)
{
    if (copy_len != 0U) {
        const char *old_buf = get_const_std_string_buf(str);
        memcpy(new_buf, old_buf, copy_len);
    }
    if (str->res >= K22_STD_STRING_SSO_CAP) {
        free(str->storage.heap_ptr);
    }
    str->storage.inline_buf[0] = '\0';
    str->storage.heap_ptr = new_buf;
    str->res = new_cap;
    str->size = copy_len;
    if (new_cap >= K22_STD_STRING_SSO_CAP) {
        new_buf[copy_len] = '\0';
    } else {
        str->storage.inline_buf[copy_len] = '\0';
    }
}

/* Erases up to count characters starting at offset from a std::string. */
K22StdString *CRT_StringErase(K22StdString *str, u32 offset, u32 count)
{
    u32 avail;

    if (str->size < offset) {
        crt_proc_005b6d90();
    }
    avail = str->size - offset;
    if (avail < count) {
        count = avail;
    }
    if (count != 0U) {
        char *buf = get_std_string_buf(str);
        u32 new_size = str->size - count;

        memmove(buf + offset, buf + offset + count, avail - count);
        str->size = new_size;
        buf[new_size] = '\0';
    }
    return str;
}

/* Scalar deleting destructor for std::logic_error / std::length_error objects. */
K22StdLogicError *CRT_ScalarDeletingDtor_StdString(K22StdLogicError *exc, u8 flags)
{
    CRT_FreeStdStringStorage(exc);
    if ((flags & K22_SCALAR_DTOR_FREE_FLAG) != 0U) {
        free(exc);
    }
    return exc;
}

/* Grows std::string storage capacity with 1.5x exponential growth and copies old_len bytes. */
void CRT_StringReserveCapacity(K22StdString *str, u32 new_size, u32 old_len)
{
    u32 new_cap = new_size | K22_STD_STRING_SSO_INIT;
    char *new_buf;

    if (new_cap > K22_STD_STRING_MAX_LEN) {
        new_cap = new_size;
    } else {
        u32 half_cap = str->res >> 1U;
        if ((new_cap / 3U) < half_cap && str->res <= (K22_STD_STRING_MAX_LEN - half_cap)) {
            new_cap = str->res + half_cap;
        }
    }

    new_buf = (char *)crt_operator_new(new_cap + 1U);
    CRT_StringReallocateBuffer(str, new_buf, new_cap, old_len);
}

/* Assigns a substring src[offset .. offset + count) into dst, handling self-assignment. */
K22StdString *CRT_StringAssignSubstring(
    K22StdString *dst,
    const K22StdString *src,
    u32 offset,
    u32 count)
{
    u32 copy_len;

    if (src->size < offset) {
        crt_proc_005b6d90();
    }
    copy_len = src->size - offset;
    if (count < copy_len) {
        copy_len = count;
    }
    if (dst == src) {
        CRT_StringErase(dst, offset + copy_len, K22_STD_STRING_NPOS);
        CRT_StringErase(dst, 0U, offset);
        return dst;
    }
    if (copy_len > K22_STD_STRING_MAX_LEN) {
        crt_proc_005b6de8();
    }
    if (dst->res < copy_len) {
        CRT_StringReserveCapacity(dst, copy_len, dst->size);
    } else if (copy_len == 0U) {
        char *dst_buf = get_std_string_buf(dst);
        dst->size = 0U;
        dst_buf[0] = '\0';
        return dst;
    }
    if (copy_len != 0U) {
        const char *src_buf = get_const_std_string_buf(src);
        char *dst_buf = get_std_string_buf(dst);

        memcpy(dst_buf, src_buf + offset, copy_len);
        dst->size = copy_len;
        dst_buf[copy_len] = '\0';
    }
    return dst;
}

/* Constructs a std::logic_error from a std::string message. */
K22StdLogicError *CRT_ConstructExceptionWithString(
    K22StdLogicError *self,
    const K22StdString *msg)
{
    crt_proc_005badc4(self);
    self->vtable = s_std_logic_error_vtable;
    self->message.size = 0U;
    self->message.res = K22_STD_STRING_SSO_INIT;
    self->message.storage.inline_buf[0] = '\0';
    CRT_StringAssignSubstring(&self->message, msg, 0U, K22_STD_STRING_NPOS);
    return self;
}

/* Assigns count characters from src into str, handling aliasing into str's own buffer. */
K22StdString *CRT_StringAssignCharBuffer(K22StdString *str, const char *src, u32 count)
{
    const char *own_buf = get_const_std_string_buf(str);

    if (src >= own_buf && src < (own_buf + str->size)) {
        return CRT_StringAssignSubstring(str, str, (u32)(src - own_buf), count);
    }
    if (count > K22_STD_STRING_MAX_LEN) {
        crt_proc_005b6de8();
    }
    if (str->res < count) {
        CRT_StringReserveCapacity(str, count, str->size);
    } else if (count == 0U) {
        char *dst_buf = get_std_string_buf(str);
        str->size = 0U;
        dst_buf[0] = '\0';
        return str;
    }
    if (count != 0U) {
        char *dst_buf = get_std_string_buf(str);

        memcpy(dst_buf, src, count);
        str->size = count;
        dst_buf[count] = '\0';
    }
    return str;
}

/* Initializes a std::string in SSO state and assigns a NUL-terminated C string. */
K22StdString *CRT_AssignStdStringFromCString(K22StdString *str, const char *cstr)
{
    str->res = K22_STD_STRING_SSO_INIT;
    str->size = 0U;
    str->storage.inline_buf[0] = '\0';
    return CRT_StringAssignCharBuffer(str, cstr, (u32)strlen(cstr));
}
