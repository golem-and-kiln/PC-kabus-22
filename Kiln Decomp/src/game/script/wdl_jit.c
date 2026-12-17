/* C-Script (.wdl) expression parser, AST builder, and native x86 JIT compiler. */

#include "script/wdl_jit.h"
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define jit_stricmp  _stricmp
#define jit_strnicmp _strnicmp
#else
#include <strings.h>
#define jit_stricmp  strcasecmp
#define jit_strnicmp strncasecmp
#endif

static u8  s_jit_code_buf[JIT_CODE_BUF_BYTES];
static char s_jit_token_buf[JIT_TOKEN_BUF_BYTES];
static const char *s_expr_cursor = NULL;
static const K22JitOperatorDef *s_active_operator = NULL;

static const K22JitOperatorDef s_jit_operators[] = {
    { "||", 2,  3, JIT_AST_LOGICAL_OR,  0 },
    { "&&", 2,  4, JIT_AST_LOGICAL_AND, 0 },
    { "!=", 2,  8, JIT_AST_CMP_NE,      0 },
    { "==", 2,  8, JIT_AST_CMP_EQ,      0 },
    { "<=", 2,  9, JIT_AST_CMP_LE,      0 },
    { ">=", 2,  9, JIT_AST_CMP_GE,      0 },
    { "+=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_ADD },
    { "-=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_SUB },
    { "*=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_MUL },
    { "/=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_DIV },
    { "&=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_BIT_AND },
    { "|=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_BIT_OR },
    { "^=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_BIT_XOR },
    { "%=", 2,  2, JIT_AST_ASSIGN,      JIT_AST_MOD },
    { "=",  1,  2, JIT_AST_ASSIGN,      JIT_AST_ASSIGN_PLAIN },
    { ",",  1,  2, JIT_AST_COMMA,       0 },
    { ">>", 2,  5, JIT_AST_SHR,         0 },
    { "<<", 2,  5, JIT_AST_SHL,         0 },
    { "|",  1,  5, JIT_AST_BIT_OR,      0 },
    { "^",  1,  6, JIT_AST_BIT_XOR,     0 },
    { "&",  1,  7, JIT_AST_BIT_AND,     0 },
    { "<",  1,  9, JIT_AST_CMP_LT,      0 },
    { ">",  1,  9, JIT_AST_CMP_GT,      0 },
    { "+",  1, 10, JIT_AST_ADD,         0 },
    { "-",  1, 10, JIT_AST_SUB,         0 },
    { "*",  1, 11, JIT_AST_MUL,         0 },
    { "/",  1, 11, JIT_AST_DIV,         0 },
    { "%",  1, 11, JIT_AST_MOD,         0 },
    { NULL, 0,  0, 0,                   0 }
};

/* Acknex built-in engine API table (unlifted entries reference CCScriptVM_NoOpStub placeholder). */
static const K22BuiltinFuncEntry s_builtin_funcs[] = {
    { "_str", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "_vec", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "absv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ABS", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "accelerate", (void *)(uintptr_t)&AcknexApi_Accelerate, 3, 0x16U },
    { "add_buffer", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "add_folder", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "add_resource", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "add_struct", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ang", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ang_add", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "ang_for_bone", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x16U },
    { "ANG_ROTATE", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "ACOS", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "acosv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ASIN", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "asinv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ATAN", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "atanv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "beep", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "bmap_create", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_for_entity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "bmap_for_screen", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "bmap_height", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_lock", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "bmap_preload", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_purge", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_unlock", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_load", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "bmap_to_cubemap", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_to_mipmap", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_to_normals", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "bmap_to_uv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "bmap_width", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "cd_pause", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "cd_play", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "cd_start", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "cd_track", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "clamp", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "content", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "cosv", (void *)(uintptr_t)&AcknexApi_Cosv, 1, 0x01U },
    { "COS", (void *)(uintptr_t)&AcknexApi_Cosv, 1, 0x01U },
    { "cycle", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "diag", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "digits_set", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "DLL_CLOSE", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "DLL_EXEC", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "DLL_EXEC_VEC", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "DLL_OPEN", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "draw_begin", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "draw_line", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x1AU },
    { "draw_text", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x95U },
    { "draw_textmode", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "effect", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0xA5U },
    { "effect_load", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "effect_local", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0xA5U },
    { "ENT_ALPHASET", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_animate", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "ent_blend", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "ent_blendpose", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "ent_bonemove", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "ent_bonename", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "ent_bonereset", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_bonereset_all", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_bonereset_branch", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_bonerotate", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "ent_bonerotate_parent", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "ent_bones", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_bonescale", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "ENT_CONTENT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "ent_create", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x19U },
    { "ent_createlayer", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "ent_createlocal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x19U },
    { "ENT_CYCLE", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_fixnormals", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ENT_FRAME", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_frames", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_morph", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_morphskin", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ent_move", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "ent_next", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ENT_NEXTPATH", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "ENT_NEXTPOINT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "ENT_PATH", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_playloop", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "ent_playsound", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "ent_preload", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ENT_PREVPOINT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "ent_purge", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_remove", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ENT_VERTEX", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "ent_sendnow", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_skins", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ent_vertices", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ENT_WAYPOINT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "error", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "exec", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "execute", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "expv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "EXP", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "facos", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "fasin", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "fatan", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "fcos", (void *)(uintptr_t)&AcknexApi_Fcos, 2, 0x05U },
    { "file_asc_read", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_asc_write", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_chr_read", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_close", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_cpy", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_delete", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_for_screen", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_length", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_load", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "file_open_append", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_open_game", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_open_read", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_open_write", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "file_rename", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_save", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "file_str_read", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_str_write", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "file_var_read", (void *)(uintptr_t)&AcknexApi_FileVarRead, 1, 0x01U },
    { "file_var_write", (void *)(uintptr_t)&AcknexApi_FileVarWrite, 2, 0x05U },
    { "FIXED", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "FLOAT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "FLOATD", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "FLOATR", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "fsin", (void *)(uintptr_t)&AcknexApi_Fsin, 2, 0x05U },
    { "ftan", (void *)(uintptr_t)&AcknexApi_Ftan, 2, 0x05U },
    { "fraction", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "FRC", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "game_save", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "game_load", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "handle", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "INKEY", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "integer", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "INT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "key_for_str", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "key_pressed", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "key_set", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "level_load", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "logv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "LOG", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "log10v", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "LOG10", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "mat_identity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "mat_inverse", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "mat_multiply", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "mat_scale", (void *)(uintptr_t)&AcknexApi_MatScale, 4, 0x56U },
    { "mat_set", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "mat_transpose", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "maxv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "MAX", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "minv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "MIN", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "mtl_create", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "media_loop", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "media_pause", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "media_play", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "media_playing", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "media_start", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "media_stop", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "media_tune", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "pan_create", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "pan_remove", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "pan_setpos", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x95U },
    { "path_getedge", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x95U },
    { "path_setedge", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x95U },
    { "path_nextnode", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "path_getnode", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0xA5U },
    { "path_setnode", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0xA5U },
    { "path_scan", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0xA9U },
    { "path_scannode", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "path_set", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "path_next", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "pixel_for_bmap", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "pixel_to_bmap", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "pixel_for_vec", (void *)(uintptr_t)&AcknexApi_PixelForVec, 3, 0x16U },
    { "pixel_to_vec", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x5AU },
    { "port_in", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "port_out", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "POW", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "powv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "proc_client", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "proc_local", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "proc_kill", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ptr_for_name", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ptr_for_handle", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "random", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "randomize", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "rel_for_screen", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "rel_to_screen", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "RETURN", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "scan_entity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "scan_path", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "SEND", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "send_skill", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "send_string", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "send_string_to", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "SEND_VEC", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "send_var", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "send_var_to", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "session_connect", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "sign", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "sinv", (void *)(uintptr_t)&AcknexApi_Sinv, 1, 0x01U },
    { "SIN", (void *)(uintptr_t)&AcknexApi_Sinv, 1, 0x01U },
    { "SLEEP", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "snd_create", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "snd_loop", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "SND_LOOPFILE", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "snd_play", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "SND_PLAYFILE", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "snd_playing", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "snd_stop", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "SND_STOPALL", (void *)(uintptr_t)&AcknexApi_SndStopall, 1, 0x01U },
    { "snd_tune", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "sqrtv", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "SQRT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "str_cat", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_clip", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_cmp", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_cmpi", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_cmpni", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_cpy", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_for_asc", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_for_entname", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_for_entfile", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_for_key", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_for_num", (void *)(uintptr_t)&AcknexApi_StrForNum, 2, 0x05U },
    { "str_len", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "str_lwr", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "str_stri", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_to_asc", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "str_to_num", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "str_trunc", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "str_upr", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "SYN_FOR_NAME", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "sys_metrics", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "tanv", (void *)(uintptr_t)&AcknexApi_Tanv, 1, 0x01U },
    { "TAN", (void *)(uintptr_t)&AcknexApi_Tanv, 1, 0x01U },
    { "timer", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 0, 0x00U },
    { "txt_load", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "txt_setinvisible", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "txt_setvisible", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "trace", (void *)(uintptr_t)&AcknexApi_Trace, 2, 0x0AU },
    { "update", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "vec_accelerate", (void *)(uintptr_t)&AcknexApi_VecAccelerate, 4, 0x6AU },
    { "vec_add", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "vec_diff", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x2AU },
    { "vec_dist", (void *)(uintptr_t)&AcknexApi_VecDist, 2, 0x0AU },
    { "vec_dot", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "vec_inverse", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "vec_length", (void *)(uintptr_t)&AcknexApi_VecLength, 1, 0x02U },
    { "vec_lerp", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x6AU },
    { "vec_normalize", (void *)(uintptr_t)&AcknexApi_VecNormalize, 2, 0x06U },
    { "vec_rotate", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "vec_scale", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "vec_set", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "vec_sub", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x0AU },
    { "vec_for_angle", (void *)(uintptr_t)&AcknexApi_VecForAngle, 2, 0x0AU },
    { "vec_to_angle", (void *)(uintptr_t)&AcknexApi_VecToAngle, 2, 0x0AU },
    { "vec_for_bone", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x16U },
    { "vec_for_normal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x16U },
    { "vec_for_vertex", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x16U },
    { "vec_for_max", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "vec_for_mesh", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x16U },
    { "vec_to_mesh", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x16U },
    { "vec_for_min", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "vec_for_screen", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "vec_to_screen", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x06U },
    { "vector", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "view_create", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "video_set", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "video_switch", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "video_window", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x5AU },
    { "WAIT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "WAITT", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "xtest", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "c_trace", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x1AU },
    { "c_move", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x69U },
    { "c_content", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "c_setminmax", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "c_rotate", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x19U },
    { "c_updatehull", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "PH_TRACE", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x1AU },
    { "ph_selectgroup", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "ph_setgravity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x02U },
    { "ph_setcorrections", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "ph_setautodisable", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 4, 0x55U },
    { "phent_settype", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "phent_addcentralforce", (void *)(uintptr_t)&AcknexApi_PhentAddcentralforce, 2, 0x09U },
    { "phent_addforceglobal", (void *)(uintptr_t)&AcknexApi_PhentAddforceglobal, 3, 0x29U },
    { "phent_addforcelocal", (void *)(uintptr_t)&AcknexApi_PhentAddforcelocal, 3, 0x29U },
    { "phent_addtorqueglobal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "phent_addtorquelocal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "phent_getvelocity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x29U },
    { "phent_clearvelocity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "phent_setmass", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "phent_setfriction", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "phent_setmaxspeed", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "phent_setdamping", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "phent_enable", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "phent_setgroup", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x05U },
    { "phent_setelasticity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "phent_getbounds", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "phcon_add", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x15U },
    { "phcon_remove", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 1, 0x01U },
    { "phcon_setparams1", (void *)(uintptr_t)&AcknexApi_PhconSetparams1, 4, 0xA9U },
    { "phcon_setparams2", (void *)(uintptr_t)&AcknexApi_PhconSetparams2, 4, 0xA9U },
    { "phcon_setmotor", (void *)(uintptr_t)&AcknexApi_PhconSetmotor, 4, 0xA9U },
    { "phcon_getposition", (void *)(uintptr_t)&AcknexApi_PhconGetposition, 2, 0x09U },
    { "phent_makelocal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x29U },
    { "phent_addobstruction", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x25U },
    { "phent_getangvelocity", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "phent_addvelcentral", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 2, 0x09U },
    { "phent_addvelglobal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x29U },
    { "phent_addvellocal", (void *)(uintptr_t)&CCScriptVM_NoOpStub, 3, 0x29U },
    { NULL, NULL, 0, 0x00U }
};

static void emit_jit_u8(u8 byte_val)
{
    *g_script_jit_code_buf = byte_val;
    g_script_jit_code_buf += 1;
}

static void emit_jit_u32(u32 imm32)
{
    memcpy(g_script_jit_code_buf, &imm32, sizeof(imm32));
    g_script_jit_code_buf += sizeof(imm32);
}

static void emit_jit_bool_from_eax(void)
{
    emit_jit_u8(JIT_X86_TEST_RM_R);
    emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
    emit_jit_u8(JIT_X86_JZ_SHORT);
    emit_jit_u8(5U);
    emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
    emit_jit_u32(JIT_FIXED_ONE);
}

static s32 jit_invoke_script_callback_three_args(
    void *func_entry, var first_val, var second_val, var third_val)
{
    var saved_first = *g_ack__arg1;
    var saved_second = *g_ack__arg2;
    var saved_third = *g_ack__arg3;
    s32 result_val;

    *g_ack__arg1 = first_val;
    *g_ack__arg2 = second_val;
    *g_ack__arg3 = third_val;
    result_val = CCScriptVM_DispatchFunctionCall(func_entry);
    *g_ack__arg1 = saved_first;
    *g_ack__arg2 = saved_second;
    *g_ack__arg3 = saved_third;
    return result_val;
}

static s32 jit_invoke_script_callback_four_args(
    void *func_entry, var first_val, var second_val, var third_val, var fourth_val)
{
    var saved_first = *g_ack__arg1;
    var saved_second = *g_ack__arg2;
    var saved_third = *g_ack__arg3;
    var saved_fourth = *g_ack__arg4;
    s32 result_val;

    *g_ack__arg1 = first_val;
    *g_ack__arg2 = second_val;
    *g_ack__arg3 = third_val;
    *g_ack__arg4 = fourth_val;
    result_val = CCScriptVM_DispatchFunctionCall(func_entry);
    *g_ack__arg1 = saved_first;
    *g_ack__arg2 = saved_second;
    *g_ack__arg3 = saved_third;
    *g_ack__arg4 = saved_fourth;
    return result_val;
}

static void emit_jit_call_script(const K22JitExprNode *node, K22JitExprNode *nodes)
{
    u32 dispatch_addr = 0U;

    CScriptJit_EmitWDLX86JitExprCode(node->right);
    if (node->op == JIT_AST_CALL_SCRIPT_N_ADDR || node->op == JIT_AST_CALL_SCRIPT_N_IND_ADDR) {
        CScriptJit_EmitExpressionNodeJitCode(&nodes[node->right]);
    }
    emit_jit_u8(JIT_X86_PUSH_EAX);
    emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
    emit_jit_u32(node->value);
    if (node->op == JIT_AST_CALL_SCRIPT_N_IND || node->op == JIT_AST_CALL_SCRIPT_N_IND_ADDR) {
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EAX_IND);
    }
    emit_jit_u8(JIT_X86_PUSH_EAX);
    emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
    if (node->left == JIT_STACK_1ARG_OFFSET) {
        dispatch_addr = (u32)(uintptr_t)&CCScriptVM_InvokeScriptCallbackWithOneArg;
    } else if (node->left == JIT_STACK_2ARG_OFFSET) {
        dispatch_addr = (u32)(uintptr_t)&CCScriptVM_InvokeScriptCallbackWithTwoArgs;
    } else if (node->left == JIT_STACK_3ARG_OFFSET) {
        dispatch_addr = (u32)(uintptr_t)&jit_invoke_script_callback_three_args;
    } else if (node->left == JIT_STACK_4ARG_OFFSET) {
        dispatch_addr = (u32)(uintptr_t)&jit_invoke_script_callback_four_args;
    }
    emit_jit_u32(dispatch_addr);
    emit_jit_u8(JIT_X86_GRP5_CALL);
    emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
    emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
    emit_jit_u32((u32)node->left);
    emit_jit_u8(JIT_X86_SUB_R_RM);
    emit_jit_u8(JIT_X86_MODRM_ESP_EBX);
}

static u32 emit_jit_assign(K22JitExprNode *node, K22JitExprNode *nodes)
{
    K22JitExprNode *lhs_node;
    K22JitExprNode *target_node;
    s32 target_idx;

    CScriptJit_EmitWDLX86JitExprCode(node->right);
    emit_jit_u8(JIT_X86_PUSH_EAX);
    lhs_node = &nodes[node->left];
    target_idx = node->left;
    target_node = lhs_node;
    g_scr_state_93 = (u32)(uintptr_t)node;
    g_scr_state_98 = (u32)(uintptr_t)lhs_node;
    if (lhs_node->op == JIT_AST_BITFIELD_MASK) {
        target_idx = lhs_node->left;
        target_node = &nodes[target_idx];
        g_scr_state_98 = (u32)(uintptr_t)target_node;
        g_scr_state_93 = (u32)(uintptr_t)lhs_node;
    }
    if (target_node->op == JIT_AST_LOAD_GLOBAL) {
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(target_node->value);
    } else {
        CScriptJit_EmitWDLX86JitExprCode(target_idx);
        g_script_jit_code_buf -= 2;
    }
    emit_jit_u8(JIT_X86_MOV_RM_R);
    emit_jit_u8(JIT_X86_MODRM_EBX_EAX);
    emit_jit_u8(JIT_X86_POP_EAX);

    g_scr_state_98 = (u32)(uintptr_t)lhs_node;
    if (lhs_node->op == JIT_AST_BITFIELD_MASK) {
        if (nodes[node->right].op == JIT_AST_BITFIELD_MASK) {
            return (u32)-1;
        }
        emit_jit_u8(JIT_X86_TEST_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        emit_jit_u8(JIT_X86_JZ_SHORT);
        emit_jit_u8(9U);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EBX_IND);
        emit_jit_u8(JIT_X86_OR_EAX_IMM32);
        emit_jit_u32(lhs_node->value);
        emit_jit_u8(JIT_X86_JMP_SHORT);
        emit_jit_u8(9U);
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(lhs_node->value);
        emit_jit_u8(JIT_X86_GRP3_32);
        emit_jit_u8(JIT_X86_MODRM_NOT_EAX);
        emit_jit_u8(JIT_X86_AND_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EBX_IND);
    }
    emit_jit_u8(JIT_X86_MOV_RM_R);
    emit_jit_u8(JIT_X86_MODRM_EBX_IND);
    return 0U;
}

static void emit_jit_compare(K22JitExprNode *node)
{
    u8 jcc_opcode = JIT_X86_JZ_SHORT;

    CScriptJit_CompileBinaryExpressionNode(node);
    if (node->op == JIT_AST_CMP_LT) {
        jcc_opcode = JIT_X86_JG_SHORT;
    } else if (node->op == JIT_AST_CMP_GT) {
        jcc_opcode = JIT_X86_JL_SHORT;
    } else if (node->op == JIT_AST_CMP_LE) {
        jcc_opcode = JIT_X86_JGE_SHORT;
    } else if (node->op == JIT_AST_CMP_GE) {
        jcc_opcode = JIT_X86_JLE_SHORT;
    } else if (node->op == JIT_AST_CMP_NE) {
        jcc_opcode = JIT_X86_JNZ_SHORT;
    }
    emit_jit_u8(JIT_X86_CMP_RM_R);
    emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
    emit_jit_u8(jcc_opcode);
    emit_jit_u8(4U);
    emit_jit_u8(JIT_X86_XOR_RM_R);
    emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
    emit_jit_u8(JIT_X86_JZ_SHORT);
    emit_jit_u8(5U);
    emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
    emit_jit_u32(JIT_FIXED_ONE);
}

static const K22BuiltinFuncEntry *find_builtin_func(const char *name)
{
    s32 idx;

    for (idx = 0; s_builtin_funcs[idx].name != NULL; ++idx) {
        if (jit_stricmp(s_builtin_funcs[idx].name, name) == 0) {
            return &s_builtin_funcs[idx];
        }
    }
    return NULL;
}

static s32 parse_builtin_call_expr(const K22BuiltinFuncEntry *builtin_entry)
{
    K22JitExprNode *nodes;
    s32 node_idx;
    s32 pass_mask;
    s32 param_node;
    s32 call_op;

    if (builtin_entry->param_count == 0) {
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_CALL_BUILTIN_0, -1, -1);
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
        nodes[node_idx].value = (u32)(uintptr_t)builtin_entry->func_ptr;
        return node_idx;
    }
    if (builtin_entry->param_count == 1) {
        g_scr_state_134 = g_scr_state_133;
        param_node = CScriptJit_ParseExpressionPrecedence(1, 0);
        call_op = ((builtin_entry->param_types & JIT_ARG_TYPE_MASK) == JIT_ARG_TYPE_REF)
            ? JIT_AST_CALL_BUILTIN_1_ADDR
            : JIT_AST_CALL_BUILTIN_1;
        node_idx = CScriptJit_AllocExpressionNode(call_op, -1, param_node);
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
        nodes[node_idx].value = (u32)(uintptr_t)builtin_entry->func_ptr;
        return node_idx;
    }
    pass_mask = (s32)builtin_entry->param_types >> 2;
    g_scr_state_134 = g_scr_state_133;
    param_node = CScriptJit_ParseExpressionPrecedence(1, pass_mask);
    call_op = ((builtin_entry->param_types & JIT_ARG_TYPE_MASK) == JIT_ARG_TYPE_REF)
        ? JIT_AST_CALL_BUILTIN_N_ADDR
        : JIT_AST_CALL_BUILTIN_N;
    node_idx = CScriptJit_AllocExpressionNode(call_op, -1, param_node);
    nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
    g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
    nodes[node_idx].value = (u32)(uintptr_t)builtin_entry->func_ptr;
    nodes[node_idx].left = builtin_entry->param_count * -4;
    return node_idx;
}

static s32 parse_script_call_expr(void)
{
    K22OperandInfo operand;
    K22ScriptFuncDesc *func_desc;
    K22JitExprNode *nodes;
    const char *expanded_name;
    s32 node_idx;
    s32 param_node;
    s32 pass_mask;
    s32 call_op;

    memset(&operand, 0, sizeof(operand));
    operand.expected_type = JIT_OPERAND_TYPE_FUNC;
    expanded_name = CScriptCompiler_ExpandMacro(s_jit_token_buf);
    CScriptCompiler_ResolveWDLSymbolParameter(expanded_name, &operand, 1);
    func_desc = (K22ScriptFuncDesc *)operand.sym_obj;
    if (func_desc == NULL || operand.resolved_type != JIT_OPERAND_TYPE_FUNC) {
        return -1;
    }
    if (operand.field_ptr == NULL) {
        if (*s_expr_cursor == ')') {
            node_idx = CScriptJit_AllocExpressionNode(JIT_AST_CALL_SCRIPT_0, -1, -1);
        } else {
            pass_mask = (s32)func_desc->arg_types >> 2;
            g_scr_state_134 = g_scr_state_133;
            param_node = CScriptJit_ParseExpressionPrecedence(1, pass_mask);
            call_op = ((func_desc->arg_types & JIT_ARG_TYPE_MASK) == JIT_ARG_TYPE_REF)
                ? JIT_AST_CALL_SCRIPT_N_ADDR
                : JIT_AST_CALL_SCRIPT_N;
            node_idx = CScriptJit_AllocExpressionNode(call_op, -1, param_node);
        }
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
        nodes[node_idx].value = (u32)(uintptr_t)func_desc;
        nodes[node_idx].left = (func_desc->arg_count == 0)
            ? JIT_STACK_1ARG_OFFSET
            : (func_desc->arg_count * -4) - 4;
        return node_idx;
    }
    if (*s_expr_cursor == ')') {
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_CALL_SCRIPT_0_IND, -1, -1);
    } else {
        g_scr_state_134 = g_scr_state_133;
        param_node = CScriptJit_ParseExpressionPrecedence(1, 0);
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_CALL_SCRIPT_N_IND, -1, param_node);
    }
    nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
    g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
    nodes[node_idx].value = (u32)(uintptr_t)func_desc;
    nodes[node_idx].left = JIT_STACK_1ARG_OFFSET;
    return node_idx;
}

static s32 parse_bracket_index_expr(void)
{
    K22OperandInfo operand;
    K22ScriptVarRecord *sym_var;
    K22JitExprNode *nodes;
    const char *expanded_name;
    s32 index_expr;
    s32 node_idx;

    s_expr_cursor += 1;
    g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
    g_scr_state_102 += 1U;
    memset(&operand, 0, sizeof(operand));
    expanded_name = CScriptCompiler_ExpandMacro(s_jit_token_buf);
    if (CScriptCompiler_ParseAndValidateWDLOperand(expanded_name, &operand, 1) == 0U) {
        return -1;
    }
    if (operand.field_ptr == (void *)g_ack__arg1 ||
        operand.field_ptr == (void *)g_ack__arg2 ||
        operand.field_ptr == (void *)g_ack__arg3 ||
        operand.field_ptr == (void *)g_ack__arg4) {
        g_scr_state_134 = g_scr_state_133;
        index_expr = CScriptJit_ParseExpressionPrecedence(1, 0);
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_INDEX_PTR_ARRAY, -1, index_expr);
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
        nodes[node_idx].value = (u32)(uintptr_t)operand.field_ptr;
    } else {
        g_scr_state_134 = g_scr_state_133;
        index_expr = CScriptJit_ParseExpressionPrecedence(1, 0);
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_INDEX_ARRAY, -1, index_expr);
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
        nodes[node_idx].value = (u32)(uintptr_t)operand.field_ptr;
        sym_var = (K22ScriptVarRecord *)operand.sym_obj;
        if (operand.resolved_type == JIT_OPERAND_TYPE_ARRAY) {
            nodes[node_idx].left = (sym_var->count_fixed >> JIT_FIXED_FRAC_BITS) << 2;
        } else if (operand.resolved_type == JIT_OPERAND_TYPE_BMAP_OR_ARRAY) {
            if (operand.expected_type != JIT_OPERAND_TYPE_VAR_EXPECT) {
                return -1;
            }
            nodes[node_idx].left = (s32)(sym_var->stride_count << 2);
        } else if (operand.resolved_type == JIT_OPERAND_TYPE_ENTITY_ARR) {
            nodes[node_idx].left = JIT_SKILL_ARRAY_OFFSET;
        } else {
            return -1;
        }
    }
    if (*s_expr_cursor == ']') {
        g_scr_state_102 -= 1U;
        s_expr_cursor += 1;
        g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
    }
    return node_idx;
}

static void update_lookahead_operator(void)
{
    s32 idx;

    s_active_operator = NULL;
    g_scr_state_109 = 0U;
    if (*s_expr_cursor == '\0') {
        return;
    }
    for (idx = 0; s_jit_operators[idx].symbol != NULL; ++idx) {
        if (jit_strnicmp(s_jit_operators[idx].symbol, s_expr_cursor, (size_t)s_jit_operators[idx].token_len) == 0) {
            s_active_operator = &s_jit_operators[idx];
            g_scr_state_109 = (u32)(uintptr_t)s_active_operator;
            return;
        }
    }
}

/* Allocates and initializes a 16-byte AST expression node, growing the pool if needed. */
s32 CScriptJit_AllocExpressionNode(s32 ast_op, s32 left, s32 right)
{
    K22JitExprNode *nodes;
    K22JitExprNode *new_nodes;

    g_scr_state_97 += 1U;
    if ((s32)g_scr_state_106 < (s32)g_scr_state_97) {
        u32 new_capacity = g_scr_state_106 + JIT_AST_GROW_STEP;
        new_nodes = (K22JitExprNode *)Acknex_AllocZeroMemory(new_capacity * (u32)sizeof(K22JitExprNode));
        if (new_nodes == NULL) {
            return -1;
        }
        if (g_script_jit_ast_nodes != NULL) {
            memcpy(new_nodes, g_script_jit_ast_nodes, (size_t)g_scr_state_106 * sizeof(K22JitExprNode));
            Acknex_StrForNumImpl(g_script_jit_ast_nodes);
        }
        g_scr_state_106 += JIT_AST_GROW_INIT;
        g_script_jit_ast_nodes = new_nodes;
    }
    nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
    nodes[g_scr_state_97].op = ast_op;
    nodes[g_scr_state_97].value = 0U;
    nodes[g_scr_state_97].left = left;
    nodes[g_scr_state_97].right = right;
    return (s32)g_scr_state_97;
}

/* Parses a unary operator, parenthesized expression, function call, array index, or primary operand. */
s32 CScriptJit_ParseWDLUnaryOrPrimaryExpr(void)
{
    K22OperandInfo operand;
    K22JitExprNode *nodes;
    const K22BuiltinFuncEntry *builtin_entry;
    const char *expanded_name;
    char *token_out;
    char first_ch;
    s32 node_idx;
    s32 child_idx;

    first_ch = *s_expr_cursor;
    if (first_ch == '\0' || ((s32)g_scr_state_133 - (s32)g_scr_state_134) > 0) {
        return -1;
    }
    if (first_ch == '-') {
        s_expr_cursor += 1;
        g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
        child_idx = CScriptJit_ParseWDLUnaryOrPrimaryExpr();
        return CScriptJit_AllocExpressionNode(JIT_AST_NEG, -1, child_idx);
    }
    if (first_ch == '~') {
        s_expr_cursor += 1;
        g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
        child_idx = CScriptJit_ParseWDLUnaryOrPrimaryExpr();
        return CScriptJit_AllocExpressionNode(JIT_AST_BIT_NOT, -1, child_idx);
    }
    if (first_ch == '!' && s_expr_cursor[1] != '=') {
        s_expr_cursor += 1;
        g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
        child_idx = CScriptJit_ParseWDLUnaryOrPrimaryExpr();
        return CScriptJit_AllocExpressionNode(JIT_AST_LOGICAL_NOT, -1, child_idx);
    }

    token_out = s_jit_token_buf;
    while (*s_expr_cursor != '\0' && strchr("-*+/()[]<>=!~&|^%,", (int)*s_expr_cursor) == NULL) {
        *token_out = *s_expr_cursor;
        token_out += 1;
        s_expr_cursor += 1;
    }
    *token_out = '\0';
    g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;

    if (*s_expr_cursor == '(') {
        s_expr_cursor += 1;
        g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
        g_scr_state_102 += 1U;
        if (s_jit_token_buf[0] == '\0') {
            g_scr_state_134 = g_scr_state_133;
            node_idx = CScriptJit_ParseExpressionPrecedence(1, 0);
        } else {
            builtin_entry = find_builtin_func(s_jit_token_buf);
            if (builtin_entry != NULL && builtin_entry->func_ptr != NULL) {
                node_idx = parse_builtin_call_expr(builtin_entry);
            } else {
                node_idx = parse_script_call_expr();
                if (node_idx < 0) {
                    return -1;
                }
            }
        }
        if (*s_expr_cursor == ')') {
            g_scr_state_102 -= 1U;
            s_expr_cursor += 1;
            g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;
        }
        return node_idx;
    }

    if (*s_expr_cursor == '[') {
        return parse_bracket_index_expr();
    }

    if (s_jit_token_buf[0] == '@') {
        s32 str_index = (s32)atol(&s_jit_token_buf[1]);
        const char *str_literal = (const char *)(uintptr_t)((&g_scr_state_143)[str_index]);

        CScriptCompiler_CreateOrRegisterStringSymbol(str_literal, " ", 0, 0U);
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_CONST_INT, -1, -1);
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
        nodes[node_idx].op = JIT_AST_CONST_INT;
        nodes[node_idx].value = g_scr_state_178;
        return node_idx;
    }

    if (s_jit_token_buf[0] == '\0') {
        return -1;
    }

    node_idx = CScriptJit_AllocExpressionNode(JIT_AST_CONST_INT, -1, -1);
    nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
    g_scr_state_101 = (u32)(uintptr_t)&nodes[node_idx];
    memset(&operand, 0, sizeof(operand));
    operand.field_ptr = &nodes[node_idx].value;
    expanded_name = CScriptCompiler_ExpandMacro(s_jit_token_buf);
    if (CScriptCompiler_ParseAndValidateWDLOperand(expanded_name, &operand, 1) == 0U) {
        return -1;
    }

    if ((operand.flags & JIT_OPERAND_FLAG_MEMBER_PTR) != 0U) {
        nodes[node_idx].op = JIT_AST_LOAD_MEMBER;
        nodes[node_idx].value = (u32)(uintptr_t)operand.sym_obj;
        nodes[node_idx].left = (s32)operand.member_offset;
    } else if (operand.sym_obj == NULL) {
        nodes[node_idx].op = JIT_AST_CONST_INT;
        nodes[node_idx].value = operand.const_value;
    } else if (operand.expected_type == operand.resolved_type &&
               (u32)(uintptr_t)operand.sym_obj == operand.const_value) {
        nodes[node_idx].op = JIT_AST_CONST_INT;
        nodes[node_idx].value = operand.const_value;
    } else {
        nodes[node_idx].op = JIT_AST_LOAD_GLOBAL;
        nodes[node_idx].value = (u32)(uintptr_t)operand.field_ptr;
    }

    if (operand.expected_type == JIT_OPERAND_TYPE_BITFIELD) {
        node_idx = CScriptJit_AllocExpressionNode(JIT_AST_BITFIELD_MASK, node_idx, node_idx);
        nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
        nodes[node_idx].value = operand.const_value;
    }
    return node_idx;
}

/* Clears the expression AST node pool and resets the active root node index. */
void CScriptJit_ResetExpressionBuffer(void)
{
    if (g_script_jit_ast_nodes != NULL && g_scr_state_106 != 0U) {
        memset(g_script_jit_ast_nodes, 0, (size_t)g_scr_state_106 * sizeof(K22JitExprNode));
    }
    g_scr_state_107 = 0U;
}

/* Copies the compiled x86 machine-code bytes from the staging buffer into dst_buf. */
void CScriptJit_CopyCompiledBytecode(u32 *dst_buf)
{
    size_t byte_count = (size_t)(g_script_jit_code_buf - s_jit_code_buf) + 4U;

    memcpy(dst_buf, s_jit_code_buf, byte_count);
}

/* Emits left and right subexpressions with an intermediate PUSH EAX / POP EBX pair. */
void CScriptJit_CompileBinaryExpressionNode(K22JitExprNode *node)
{
    CScriptJit_EmitWDLX86JitExprCode(node->left);
    emit_jit_u8(JIT_X86_PUSH_EAX);
    CScriptJit_EmitWDLX86JitExprCode(node->right);
    emit_jit_u8(JIT_X86_POP_EBX);
}

/* Converts an already-emitted rvalue expression into a pointer address for pass-by-reference args. */
void CScriptJit_EmitExpressionNodeJitCode(K22JitExprNode *node)
{
    K22JitExprNode *nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
    void *target_ptr;

    while (node->op == JIT_AST_ARG_PASS || node->op == JIT_AST_ARG_PASS_ADDR) {
        node = &nodes[node->left];
    }
    target_ptr = (void *)(uintptr_t)node->value;
    if (target_ptr == (void *)g_ack__arg1 ||
        target_ptr == (void *)g_ack__arg2 ||
        target_ptr == (void *)g_ack__arg3 ||
        target_ptr == (void *)g_ack__arg4) {
        return;
    }
    if (node->op == JIT_AST_LOAD_GLOBAL) {
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(node->value);
    } else if (node->op == JIT_AST_LOAD_MEMBER || node->op == JIT_AST_INDEX_ARRAY) {
        g_script_jit_code_buf -= 2;
    }
}

/* Recursively lowers an AST expression subtree into native x86 fixed-point machine code. */
u32 CScriptJit_EmitWDLX86JitExprCode(s32 node_index)
{
    K22JitExprNode *nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
    K22JitExprNode *node;
    u8 *jit_limit = (u8 *)(uintptr_t)g_scr_state_95;

    if ((s32)g_scr_state_97 < node_index || node_index < 0 ||
        nodes == NULL || jit_limit < g_script_jit_code_buf) {
        return (u32)-1;
    }

    node = &nodes[node_index];
    switch (node->op) {
    case JIT_AST_ADD:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_ADD_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        return 0U;

    case JIT_AST_SUB:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_SUB_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EBX_EAX);
        emit_jit_u8(JIT_X86_MOV_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        return 0U;

    case JIT_AST_BIT_NOT:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_GRP3_32);
        emit_jit_u8(JIT_X86_MODRM_NOT_EAX);
        return 0U;

    case JIT_AST_LOGICAL_NOT:
        g_scr_state_98 = (u32)(uintptr_t)&nodes[node->right];
        if (nodes[node->right].op == JIT_AST_BITFIELD_MASK) {
            return (u32)-1;
        }
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_TEST_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(JIT_FIXED_ONE);
        emit_jit_u8(JIT_X86_JZ_SHORT);
        emit_jit_u8(2U);
        emit_jit_u8(JIT_X86_XOR_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        return 0U;

    case JIT_AST_NEG:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_GRP3_32);
        emit_jit_u8(JIT_X86_MODRM_NEG_EAX);
        return 0U;

    case JIT_AST_DIV:
        CScriptJit_EmitWDLX86JitExprCode(node->left);
        emit_jit_u8(JIT_X86_PUSH_EAX);
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_MOV_RM_R);
        emit_jit_u8(JIT_X86_MODRM_ECX_EAX);
        emit_jit_u8(JIT_X86_POP_EAX);
        emit_jit_u8(JIT_X86_MOV_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EDX_EAX);
        emit_jit_u8(JIT_X86_SHIFT32_IMM8);
        emit_jit_u8(JIT_X86_MODRM_SAR_EDX);
        emit_jit_u8((u8)JIT_DIV_SIGN_EXT_SHIFT);
        emit_jit_u8(JIT_X86_SHIFT32_IMM8);
        emit_jit_u8(JIT_X86_MODRM_SHL_EAX);
        emit_jit_u8((u8)JIT_FIXED_FRAC_BITS);
        emit_jit_u8(JIT_X86_GRP3_32);
        emit_jit_u8(JIT_X86_MODRM_IDIV_ECX);
        return 0U;

    case JIT_AST_MUL_ROUND_ALT:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_GRP3_32);
        emit_jit_u8(JIT_X86_MODRM_IMUL_EBX);
        emit_jit_u8(JIT_X86_ESC_0F);
        emit_jit_u8(JIT_X86_SHRD_RM_R_IMM8);
        emit_jit_u8(JIT_X86_MODRM_ADC_EAX);
        emit_jit_u8((u8)JIT_FIXED_FRAC_BITS);
        emit_jit_u8(JIT_X86_GRP1_IMM8);
        emit_jit_u8(JIT_X86_MODRM_ADC_EAX);
        emit_jit_u8(0U);
        return 0U;

    case JIT_AST_MUL:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_GRP3_32);
        emit_jit_u8(JIT_X86_MODRM_IMUL_EBX);
        emit_jit_u8(JIT_X86_GRP1_IMM8);
        emit_jit_u8(JIT_X86_MODRM_CMP_EDX_IMM);
        emit_jit_u8(0xFFU);
        emit_jit_u8(JIT_X86_JNZ_SHORT);
        emit_jit_u8(8U);
        emit_jit_u8(JIT_X86_ADD_EAX_IMM32);
        emit_jit_u32(JIT_FIXED_NEG_ROUND_BIAS);
        emit_jit_u8(JIT_X86_GRP1_IMM8);
        emit_jit_u8(JIT_X86_MODRM_ADC_EDX);
        emit_jit_u8(0U);
        emit_jit_u8(JIT_X86_ESC_0F);
        emit_jit_u8(JIT_X86_SHRD_RM_R_IMM8);
        emit_jit_u8(JIT_X86_MODRM_ADC_EAX);
        emit_jit_u8((u8)JIT_FIXED_FRAC_BITS);
        return 0U;

    case JIT_AST_CALL_BUILTIN_0:
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32(node->value);
        emit_jit_u8(JIT_X86_GRP5_CALL);
        emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
        return 0U;

    case JIT_AST_CALL_BUILTIN_1:
    case JIT_AST_CALL_BUILTIN_1_ADDR:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        if (node->op == JIT_AST_CALL_BUILTIN_1_ADDR) {
            CScriptJit_EmitExpressionNodeJitCode(&nodes[node->right]);
        }
        emit_jit_u8(JIT_X86_PUSH_EAX);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32(node->value);
        emit_jit_u8(JIT_X86_GRP5_CALL);
        emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
        emit_jit_u8(JIT_X86_POP_EBX);
        return 0U;

    case JIT_AST_ARG_PASS:
    case JIT_AST_ARG_PASS_ADDR:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        if (node->op == JIT_AST_ARG_PASS_ADDR) {
            CScriptJit_EmitExpressionNodeJitCode(&nodes[node->right]);
        }
        emit_jit_u8(JIT_X86_PUSH_EAX);
        CScriptJit_EmitWDLX86JitExprCode(node->left);
        return 0U;

    case JIT_AST_CALL_BUILTIN_N_ADDR:
    case JIT_AST_CALL_BUILTIN_N:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        if (node->op == JIT_AST_CALL_BUILTIN_N_ADDR) {
            CScriptJit_EmitExpressionNodeJitCode(&nodes[node->right]);
        }
        emit_jit_u8(JIT_X86_PUSH_EAX);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32(node->value);
        emit_jit_u8(JIT_X86_GRP5_CALL);
        emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32((u32)node->left);
        emit_jit_u8(JIT_X86_SUB_R_RM);
        emit_jit_u8(JIT_X86_MODRM_ESP_EBX);
        return 0U;

    case JIT_AST_CALL_SCRIPT_0:
    case JIT_AST_CALL_SCRIPT_0_IND:
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(node->value);
        if (node->op == JIT_AST_CALL_SCRIPT_0_IND) {
            emit_jit_u8(JIT_X86_MOV_R_RM);
            emit_jit_u8(JIT_X86_MODRM_EAX_IND);
        }
        emit_jit_u8(JIT_X86_PUSH_EAX);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32((u32)(uintptr_t)&CCScriptVM_InvokeScriptCallbackDirect);
        emit_jit_u8(JIT_X86_GRP5_CALL);
        emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
        emit_jit_u8(JIT_X86_POP_EBX);
        return 0U;

    case JIT_AST_CALL_SCRIPT_N:
    case JIT_AST_CALL_SCRIPT_N_IND:
    case JIT_AST_CALL_SCRIPT_N_ADDR:
    case JIT_AST_CALL_SCRIPT_N_IND_ADDR:
        emit_jit_call_script(node, nodes);
        return 0U;

    case JIT_AST_CONST_INT:
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(node->value);
        return 0U;

    case JIT_AST_LOAD_GLOBAL:
        emit_jit_u8(JIT_X86_MOV_EAX_MOFFS32);
        emit_jit_u32(node->value);
        return 0U;

    case JIT_AST_LOAD_MEMBER:
        emit_jit_u8(JIT_X86_MOV_EAX_MOFFS32);
        emit_jit_u32(node->value);
        emit_jit_u8(JIT_X86_TEST_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        emit_jit_u8(JIT_X86_JNZ_SHORT);
        emit_jit_u8(14U);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32((u32)(uintptr_t)&CCScriptVM_NoOpStub);
        emit_jit_u8(JIT_X86_GRP5_CALL);
        emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32((u32)(uintptr_t)&g_scr_state_110);
        emit_jit_u8(JIT_X86_JMP_SHORT);
        emit_jit_u8(5U);
        emit_jit_u8(JIT_X86_ADD_EAX_IMM32);
        emit_jit_u32((u32)node->left);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EAX_IND);
        return 0U;

    case JIT_AST_INDEX_ARRAY:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_SHIFT32_IMM8);
        emit_jit_u8(JIT_X86_MODRM_SHR_EAX);
        emit_jit_u8((u8)JIT_ARRAY_SHIFT_BITS);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32(node->value);
        emit_jit_u8(JIT_X86_ADD_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EAX_IND);
        return 0U;

    case JIT_AST_INDEX_PTR_ARRAY:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_SHIFT32_IMM8);
        emit_jit_u8(JIT_X86_MODRM_SHR_EAX);
        emit_jit_u8((u8)JIT_ARRAY_SHIFT_BITS);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32(node->value);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EBX_EBX_IND);
        emit_jit_u8(JIT_X86_ADD_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EAX_IND);
        return 0U;

    case JIT_AST_CMP_LT:
    case JIT_AST_CMP_GT:
    case JIT_AST_CMP_LE:
    case JIT_AST_CMP_GE:
    case JIT_AST_CMP_EQ:
    case JIT_AST_CMP_NE:
        emit_jit_compare(node);
        return 0U;

    case JIT_AST_LOGICAL_AND:
        CScriptJit_EmitWDLX86JitExprCode(node->left);
        emit_jit_u8(JIT_X86_PUSH_EAX);
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_TEST_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        emit_jit_u8(JIT_X86_POP_EAX);
        emit_jit_u8(JIT_X86_JZ_SHORT);
        emit_jit_u8(11U);
        emit_jit_u8(JIT_X86_TEST_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        emit_jit_u8(JIT_X86_JZ_SHORT);
        emit_jit_u8(9U);
        emit_jit_u8(JIT_X86_MOV_EAX_IMM32);
        emit_jit_u32(JIT_FIXED_ONE);
        emit_jit_u8(JIT_X86_JNZ_SHORT);
        emit_jit_u8(2U);
        emit_jit_u8(JIT_X86_XOR_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EAX);
        return 0U;

    case JIT_AST_LOGICAL_OR:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_OR_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        emit_jit_bool_from_eax();
        return 0U;

    case JIT_AST_BIT_AND:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_AND_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        return 0U;

    case JIT_AST_BIT_XOR:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_XOR_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        return 0U;

    case JIT_AST_BIT_OR:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_OR_RM_R);
        emit_jit_u8(JIT_X86_MODRM_EAX_EBX);
        return 0U;

    case JIT_AST_MOD:
        CScriptJit_EmitWDLX86JitExprCode(node->right);
        emit_jit_u8(JIT_X86_PUSH_EAX);
        CScriptJit_EmitWDLX86JitExprCode(node->left);
        emit_jit_u8(JIT_X86_PUSH_EAX);
        emit_jit_u8(JIT_X86_MOV_EBX_IMM32);
        emit_jit_u32((u32)(uintptr_t)&CMath_WrapModuloPositive);
        emit_jit_u8(JIT_X86_GRP5_CALL);
        emit_jit_u8(JIT_X86_MODRM_CALL_EBX);
        emit_jit_u8(JIT_X86_POP_EBX);
        emit_jit_u8(JIT_X86_POP_EBX);
        return 0U;

    case JIT_AST_ASSIGN:
        return emit_jit_assign(node, nodes);

    case JIT_AST_BITFIELD_MASK:
        CScriptJit_EmitWDLX86JitExprCode(node->left);
        emit_jit_u8(JIT_X86_AND_EAX_IMM32);
        emit_jit_u32(node->value);
        emit_jit_bool_from_eax();
        return 0U;

    case JIT_AST_SHR:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_MOV_R8_RM8);
        emit_jit_u8(JIT_X86_MODRM_CL_AH);
        emit_jit_u8(JIT_X86_SHIFT8_IMM8);
        emit_jit_u8(JIT_X86_MODRM_SAR_CL);
        emit_jit_u8(2U);
        emit_jit_u8(JIT_X86_SHIFT32_CL);
        emit_jit_u8(JIT_X86_MODRM_SAR_EBX);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EBX_EAX);
        return 0U;

    case JIT_AST_SHL:
        CScriptJit_CompileBinaryExpressionNode(node);
        emit_jit_u8(JIT_X86_MOV_R8_RM8);
        emit_jit_u8(JIT_X86_MODRM_CL_AH);
        emit_jit_u8(JIT_X86_SHIFT8_IMM8);
        emit_jit_u8(JIT_X86_MODRM_SAR_CL);
        emit_jit_u8(2U);
        emit_jit_u8(JIT_X86_SHIFT32_CL);
        emit_jit_u8(JIT_X86_MODRM_SHL_EBX);
        emit_jit_u8(JIT_X86_MOV_R_RM);
        emit_jit_u8(JIT_X86_MODRM_EBX_EAX);
        return 0U;

    default:
        return (u32)-1;
    }
}

/* Guards against end-of-input or parse errors before descending into binary precedence parsing. */
s32 CScriptJit_ParseExpressionPrecedence(s32 precedence, s32 pass_mode_mask)
{
    if (s_expr_cursor == NULL || *s_expr_cursor == '\0' ||
        ((s32)g_scr_state_133 - (s32)g_scr_state_134) > 0) {
        return -1;
    }
    return CScriptJit_ParseWDLBinaryPrecedenceExpr(precedence, pass_mode_mask);
}

/* Recursively parses binary, assignment, and comma operators at the given precedence level. */
s32 CScriptJit_ParseWDLBinaryPrecedenceExpr(s32 precedence, s32 pass_mode_mask)
{
    K22JitExprNode *nodes;
    const K22JitOperatorDef *op_entry;
    s32 left_node;
    s32 right_node;
    s32 next_prec;
    s32 pass_op;

    if (precedence == JIT_MAX_PRECEDENCE_LEVEL) {
        left_node = CScriptJit_ParseWDLUnaryOrPrimaryExpr();
        update_lookahead_operator();
        return left_node;
    }

    next_prec = precedence + 1;
    left_node = CScriptJit_ParseExpressionPrecedence(next_prec, pass_mode_mask);
    if (((s32)g_scr_state_133 - (s32)g_scr_state_134) > 0) {
        return -1;
    }

    while (s_active_operator != NULL && *s_expr_cursor != '\0' &&
           s_active_operator->precedence == precedence) {
        op_entry = s_active_operator;
        s_expr_cursor += op_entry->token_len;
        g_scr_state_105 = (u32)(uintptr_t)s_expr_cursor;

        if (op_entry->ast_op == JIT_AST_ASSIGN) {
            right_node = CScriptJit_ParseExpressionPrecedence(op_entry->precedence - 1, pass_mode_mask);
            left_node = CScriptJit_AllocExpressionNode(JIT_AST_ASSIGN, left_node, right_node);
        } else if (op_entry->ast_op == JIT_AST_COMMA) {
            if (pass_mode_mask != 0) {
                right_node = CScriptJit_ParseExpressionPrecedence(next_prec, pass_mode_mask);
                pass_op = (((u32)pass_mode_mask & JIT_ARG_TYPE_MASK) == JIT_ARG_TYPE_VAL)
                    ? JIT_AST_ARG_PASS
                    : JIT_AST_ARG_PASS_ADDR;
                left_node = CScriptJit_AllocExpressionNode(pass_op, left_node, right_node);
            }
            pass_mode_mask >>= 2;
            g_scr_state_108 = 1U;
        } else {
            right_node = CScriptJit_ParseExpressionPrecedence(next_prec, pass_mode_mask);
            left_node = CScriptJit_AllocExpressionNode(op_entry->ast_op, left_node, right_node);
        }

        if (((s32)g_scr_state_133 - (s32)g_scr_state_134) > 0) {
            return -1;
        }
        if (op_entry->ast_op == JIT_AST_ASSIGN) {
            if ((s32)g_scr_state_96 > 0) {
                CScriptCompiler_ReportScriptError("Bad or missing parameter", "too many assigns", 0, NULL, "0");
            }
            g_scr_state_96 += 1U;
            if (op_entry->compound_op != JIT_AST_ASSIGN_PLAIN) {
                nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
                right_node = CScriptJit_AllocExpressionNode(
                    op_entry->compound_op, nodes[left_node].left, nodes[left_node].right);
                nodes = (K22JitExprNode *)g_script_jit_ast_nodes;
                nodes[left_node].right = right_node;
            }
        }
    }

    update_lookahead_operator();
    return left_node;
}

/* Emits the x86 function prologue, compiles the root AST node, and appends the epilogue. */
void CScriptJit_CompileExpressionToMachineCode(void)
{
    g_scr_state_95 = (u32)(uintptr_t)(s_jit_code_buf + JIT_CODE_LIMIT_OFFSET);
    s_jit_code_buf[0] = JIT_X86_PUSH_EBP;
    s_jit_code_buf[1] = JIT_X86_MOV_R_RM;
    s_jit_code_buf[2] = JIT_X86_MOV_EBP_ESP_LO;
    s_jit_code_buf[3] = JIT_X86_PUSH_EBX;
    g_script_jit_code_buf = s_jit_code_buf + 4;
    CScriptJit_EmitWDLX86JitExprCode((s32)g_scr_state_107);
    emit_jit_u8(JIT_X86_POP_EBX);
    emit_jit_u8(JIT_X86_POP_EBP);
    *g_script_jit_code_buf = JIT_X86_RET;
}

/* Parses and JIT-compiles a WDL expression string, returning bytecode size or -1 on error. */
s32 CScriptJit_JitCompileExpression(const char *expr_str)
{
    s32 root_node;

    s_expr_cursor = expr_str;
    g_scr_state_105 = (u32)(uintptr_t)expr_str;
    g_scr_state_102 = 0U;
    g_scr_state_97 = 0U;
    g_scr_state_134 = g_scr_state_133;
    root_node = CScriptJit_ParseExpressionPrecedence(1, 0);
    g_scr_state_107 = (u32)root_node;
    if (s_expr_cursor != NULL && *s_expr_cursor == '\0' &&
        g_scr_state_102 == 0U && root_node >= 0 && root_node <= (s32)g_scr_state_97) {
        CScriptJit_CompileExpressionToMachineCode();
        return (s32)(g_script_jit_code_buf - s_jit_code_buf) + 4;
    }
    CScriptJit_ResetExpressionBuffer();
    return -1;
}
