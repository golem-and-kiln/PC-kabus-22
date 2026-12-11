#ifndef K22_MATH_CRT_STRING_H
#define K22_MATH_CRT_STRING_H

/* =========================================================================
 * Kabus 22 MSVC 7.1 std::string & std::logic_error Runtime Helpers
 * ========================================================================= */

#include "engine_globals.h"

#define K22_STD_STRING_SSO_CAP    16U
#define K22_STD_STRING_SSO_INIT   15U
#define K22_STD_STRING_MAX_LEN    0xFFFFFFFEU
#define K22_STD_STRING_NPOS       0xFFFFFFFFU
#define K22_SCALAR_DTOR_FREE_FLAG 1U

#pragma pack(push, 4)

typedef struct K22StdString {
    u32 allocator_pad;
    union {
        char  inline_buf[K22_STD_STRING_SSO_CAP];
        char *heap_ptr;
    } storage;
    u32 size;
    u32 res;
} K22StdString;

typedef struct K22StdLogicError {
    const void *const *vtable;
    const char        *what_ptr;
    u8                 do_free;
    u8                 pad_0x09[3];
    K22StdString       message;
} K22StdLogicError;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22StdString) == 0x1C, "K22StdString must be 0x1C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22StdString, size) == 0x14, "K22StdString.size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22StdString, res) == 0x18, "K22StdString.res mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22StdLogicError) == 0x28, "K22StdLogicError must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22StdLogicError, message) == 0x0C, "K22StdLogicError.message mismatch");

/* MSVC CRT runtime helpers declared in config/symbol_addrs.txt */
void *crt_operator_new(u32 size_bytes);
void  crt_CxxThrowException_8(void *exception_object, const void *throw_info);
void  crt_proc_005b6d90(void);
void  crt_proc_005b6de8(void);
void *crt_proc_005badc4(void *self);
void  crt_proc_005bae5c(void *self);

void             *CRT_CatchStringReserve(u32 requested_size);
void              CRT_CatchStringReallocate(K22StdString *str);
void              CRT_FreeStdStringStorage(K22StdLogicError *exc);
void              CRT_StringReallocateBuffer(K22StdString *str, char *new_buf, u32 new_cap, u32 copy_len);
K22StdString     *CRT_StringErase(K22StdString *str, u32 offset, u32 count);
K22StdLogicError *CRT_ScalarDeletingDtor_StdString(K22StdLogicError *exc, u8 flags);
void              CRT_StringReserveCapacity(K22StdString *str, u32 new_size, u32 old_len);
K22StdString     *CRT_StringAssignSubstring(K22StdString *dst, const K22StdString *src, u32 offset, u32 count);
K22StdLogicError *CRT_ConstructExceptionWithString(K22StdLogicError *self, const K22StdString *msg);
K22StdString     *CRT_StringAssignCharBuffer(K22StdString *str, const char *src, u32 count);
K22StdString     *CRT_AssignStdStringFromCString(K22StdString *str, const char *cstr);

#endif /* K22_MATH_CRT_STRING_H */
