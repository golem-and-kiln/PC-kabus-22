/* WDL macro preprocessor, engine/compiler variable exports, symbol resolution, and script diagnostics. */

#include "script/wdl_symbols.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp  _stricmp
#define k22_strnicmp _strnicmp
#else
#include <strings.h>
#define k22_stricmp  strcasecmp
#define k22_strnicmp strncasecmp
#endif

static const K22InputKeyBinding k_input_key_bindings[] = {
    {"bksp", 14}, {"enter", 28}, {"esc", 1}, {"alt", 56},
    {"ctrl", 29}, {"shiftl", 42}, {"shiftr", 54}, {"space", 57},
    {"tab", 15}, {"f1", 59}, {"f2", 60}, {"f3", 61},
    {"f4", 62}, {"f5", 63}, {"f6", 64}, {"f7", 65},
    {"f8", 66}, {"f9", 67}, {"f10", 68}, {"f11", 87},
    {"f12", 88}, {"a", 30}, {"b", 48}, {"c", 46},
    {"d", 32}, {"e", 18}, {"f", 33}, {"g", 34},
    {"h", 35}, {"i", 23}, {"j", 36}, {"k", 37},
    {"l", 38}, {"m", 50}, {"n", 49}, {"o", 24},
    {"p", 25}, {"q", 16}, {"r", 19}, {"s", 31},
    {"t", 20}, {"u", 22}, {"v", 47}, {"w", 17},
    {"x", 45}, {"y", 21}, {"z", 44}, {"cuu", 72},
    {"cud", 80}, {"cur", 77}, {"cul", 75}, {"pgup", 73},
    {"pgdn", 81}, {"home", 71}, {"end", 79}, {"ins", 82},
    {"del", 83}, {"car", 52}, {"cal", 51}, {"slash", 53},
    {"equals", 13}, {"period", 52}, {"comma", 51}, {"brackl", 26},
    {"brackr", 27}, {"semic", 39}, {"bksl", 43}, {"apos", 40},
    {"minusc", 12}, {"grave", 41}, {"apo", 13}, {"minus", 53},
    {"plus", 27}, {"sz", 12}, {"ae", 40}, {"ue", 26},
    {"oe", 39}, {"1", 2}, {"2", 3}, {"3", 4},
    {"4", 5}, {"5", 6}, {"6", 7}, {"7", 8},
    {"8", 9}, {"9", 10}, {"0", 11}, {"scrlk", 70},
    {"pause", 69}, {NULL, 0}
};

static const K22KeywordEntry k_vector_keyword_table[] = {
    {"VAL", 0x04, WDL_TYPE_VAR, 0U, 0},
    {"X", 0x04, WDL_TYPE_VAR, 0U, 0},
    {"Y", 0x08, WDL_TYPE_VAR, 0U, 0},
    {"Z", 0x0C, WDL_TYPE_VAR, 0U, 0},
    {"PAN", 0x04, WDL_TYPE_VAR, 0U, 0},
    {"TILT", 0x08, WDL_TYPE_VAR, 0U, 0},
    {"ROLL", 0x0C, WDL_TYPE_VAR, 0U, 0},
    {"BLUE", 0x04, WDL_TYPE_VAR, 0U, 0},
    {"GREEN", 0x08, WDL_TYPE_VAR, 0U, 0},
    {"RED", 0x0C, WDL_TYPE_VAR, 0U, 0},
    {NULL, 0, 0, 0U, 0}
};

static const K22KeywordEntry k_string_keyword_table[] = {
    {"length", 0x0C, WDL_TYPE_VAR, WDL_KW_FLAG_READONLY, 0},
    {"info", 0x00, WDL_TYPE_ARRAY, 0U, 0x01000000},
    {"nsave", 0x00, WDL_TYPE_ARRAY, 0U, 0x10000000},
    {NULL, 0, 0, 0U, 0}
};

/* Looks up a keyboard binding name and returns its DirectInput scan code or -1. */
s32 CScriptCompiler_FindInputKeyBindingByName(const char *key_name)
{
    const K22InputKeyBinding *entry = k_input_key_bindings;

    while (entry->name != NULL) {
        if (k22_stricmp(entry->name, key_name) == 0) {
            return entry->scancode;
        }
        entry += 1;
    }
    return -1;
}

/* Returns name if a macro with that name is currently defined, or NULL otherwise. */
const char *CScriptCompiler_IsMacroDefined(const char *name)
{
    const K22MacroNode *node;

    if (name == NULL || *name == '\0') {
        return NULL;
    }

    for (node = (const K22MacroNode *)(uintptr_t)g_scr_state_160; node != NULL; node = node->next) {
        if (k22_stricmp(node->name, name) == 0) {
            return name;
        }
    }
    return NULL;
}

/* Expands name through the active macro table, returning "" for empty strings or name if undefined. */
const char *CScriptCompiler_ExpandMacro(const char *name)
{
    const K22MacroNode *node;

    if (*name == '\0') {
        return "";
    }

    for (node = (const K22MacroNode *)(uintptr_t)g_scr_state_160; node != NULL; node = node->next) {
        if (k22_stricmp(node->name, name) == 0) {
            if (g_scr_state_155 != WDL_TOK_ARRAY_LBRACK) {
                g_scr_state_155 = (u32)node->token_type;
            }
            return node->value;
        }
    }
    return name;
}

/* Populates out_ptrs with pointers to runtime engine input and status variables. */
void CScriptCompiler_ExportEngineVariablePointers(u32 **out_ptrs)
{
    const K22InputKeyBinding *entry = k_input_key_bindings;
    s32 offset_idx;

    while (entry->name != NULL) {
        *out_ptrs = &g_scr_state_173 + entry->scancode;
        out_ptrs += 1;
        entry += 1;
    }

    out_ptrs[0] = &g_scr_state_170;
    out_ptrs[1] = &g_scr_state_171;
    out_ptrs[2] = &g_scr_state_172;
    out_ptrs += 3;

    for (offset_idx = 0; offset_idx < WDL_ENGINE_VAR_BLOCK_LEN; offset_idx += 1) {
        *out_ptrs = &g_scr_state_169 + offset_idx;
        out_ptrs += 1;
    }
    for (offset_idx = 0; offset_idx < WDL_ENGINE_VAR_BLOCK_LEN; offset_idx += 1) {
        *out_ptrs = &g_scr_state_174 + offset_idx;
        out_ptrs += 1;
    }
}

/* Zeroes all compiler input-mirror buffers and joystick/system callback state slots. */
void CScriptCompiler_ResetCompilerState(void)
{
    u32 *key_slots = &g_scr_state_60;
    s32 slot_idx;

    g_scr_state_77 = 0U;
    g_scr_state_83 = 0U;
    g_scr_state_82 = 0U;
    g_scr_state_81 = 0U;
    g_scr_state_86 = 0U;
    g_scr_state_85 = 0U;
    g_scr_state_84 = 0U;

    for (slot_idx = 0; slot_idx < WDL_COMP_ZERO_BLOCK_DWORDS; slot_idx += 1) {
        key_slots[slot_idx] = 0U;
    }

    g_scr_state_22 = 0U;
    g_scr_state_62 = 0U;
    g_scr_state_23 = 0U;
    g_scr_state_63 = 0U;
    g_scr_state_24 = 0U;
    g_scr_state_64 = 0U;
    g_scr_state_25 = 0U;
    g_scr_state_65 = 0U;
    g_scr_state_26 = 0U;
    g_scr_state_66 = 0U;
    g_scr_state_27 = 0U;
    g_scr_state_67 = 0U;
    g_scr_state_28 = 0U;
    g_scr_state_68 = 0U;
    g_scr_state_29 = 0U;
    g_scr_state_69 = 0U;
    g_scr_state_30 = 0U;
    g_scr_state_70 = 0U;
    g_scr_state_31 = 0U;
    g_scr_state_71 = 0U;
    g_scr_state_32 = 0U;
    g_scr_state_72 = 0U;
    g_scr_state_33 = 0U;
    g_scr_state_73 = 0U;
}

/* Populates out_ptrs with pointers to compiler callback and input-event state variables. */
void CScriptCompiler_ExportCompilerVariablePointers(u32 **out_ptrs)
{
    const K22InputKeyBinding *entry = k_input_key_bindings;
    s32 offset_idx;

    while (entry->name != NULL) {
        *out_ptrs = &g_scr_state_60 + entry->scancode;
        out_ptrs += 1;
        entry += 1;
    }

    out_ptrs[0] = &g_scr_state_81;
    out_ptrs[1] = &g_scr_state_83;
    out_ptrs[2] = &g_scr_state_82;
    out_ptrs += 3;

    for (offset_idx = 0; offset_idx < WDL_ENGINE_VAR_BLOCK_LEN; offset_idx += 1) {
        *out_ptrs = &g_scr_state_22 + offset_idx;
        out_ptrs += 1;
    }
    for (offset_idx = 0; offset_idx < WDL_ENGINE_VAR_BLOCK_LEN; offset_idx += 1) {
        *out_ptrs = &g_scr_state_62 + offset_idx;
        out_ptrs += 1;
    }

    out_ptrs[0] = &g_scr_state_84;
    out_ptrs[1] = &g_scr_state_85;
    out_ptrs[2] = &g_scr_state_86;
    out_ptrs[3] = &g_scr_state_77;
    out_ptrs[4] = &g_scr_state_78;
    out_ptrs[5] = NULL;
    out_ptrs[6] = &g_ent_state_13;
    out_ptrs[7] = &g_ent_state_14;
    out_ptrs[8] = &g_scr_state_80;
    out_ptrs[9] = &g_ren_state_22;
    out_ptrs[10] = &g_ent_state_10;
    out_ptrs[11] = &g_ent_state_11;
    out_ptrs[12] = &g_ent_state_12;
}

/* Removes and frees all local macros (kind_flag == 4) from the macro linked list. */
void CScriptCompiler_PurgeLocalMacros(void)
{
    u32 *link_slot = &g_scr_state_160;

    while (*link_slot != 0U) {
        K22MacroNode *node = (K22MacroNode *)(uintptr_t)(*link_slot);

        if (node->kind_flag == WDL_MACRO_KIND_LOCAL) {
            *link_slot = (u32)(uintptr_t)node->next;
            if (node->value != NULL) {
                Acknex_StrForNumImpl(node->value);
                node->value = NULL;
            }
            Acknex_StrForNumImpl(node);
        } else {
            link_slot = (u32 *)(void *)&node->next;
        }
    }
}

/* Removes and frees any macro matching name from the macro linked list. */
void CScriptCompiler_UndefineMacro(const char *name)
{
    u32 *link_slot = &g_scr_state_160;

    while (*link_slot != 0U) {
        K22MacroNode *node = (K22MacroNode *)(uintptr_t)(*link_slot);

        if (k22_stricmp(node->name, name) == 0) {
            *link_slot = (u32)(uintptr_t)node->next;
            if (node->value != NULL) {
                Acknex_StrForNumImpl(node->value);
                node->value = NULL;
            }
            Acknex_StrForNumImpl(node);
        } else {
            link_slot = (u32 *)(void *)&node->next;
        }
    }
}

/* Resolves KEY_*, MOUSE_*, JOY_*, JOY2_*, or built-in D3D transform matrix variable names. */
u32 *CScriptCompiler_ResolveInputOrMatrixBinding(const char *name)
{
    if (k22_strnicmp(name, "KEY_", 4) == 0) {
        s32 key_idx = CScriptCompiler_FindInputKeyBindingByName(name + 4);

        if (key_idx >= 0) {
            return &g_scr_state_173 + key_idx;
        }
    }
    if (k22_stricmp(name, "MOUSE_LEFT") == 0) {
        return &g_scr_state_170;
    }
    if (k22_stricmp(name, "MOUSE_RIGHT") == 0) {
        return &g_scr_state_171;
    }
    if (k22_stricmp(name, "MOUSE_MIDDLE") == 0) {
        return &g_scr_state_172;
    }
    if (k22_strnicmp(name, "JOY_", 4) == 0) {
        s32 joy_idx = (s32)atol(name + 4);

        if (joy_idx > 0 && joy_idx < WDL_JOY_INDEX_MAX) {
            return (u32 *)(void *)&g_ack_terrain_cell_size + joy_idx;
        }
    }
    if (k22_strnicmp(name, "JOY2_", 5) == 0) {
        s32 joy2_idx = (s32)atol(name + 5);

        if (joy2_idx > 0 && joy2_idx < WDL_JOY_INDEX_MAX) {
            return (u32 *)(void *)&g_ack_time_sprites + joy2_idx;
        }
    }
    if (k22_stricmp(name, "matView") == 0) {
        return &g_ren_state_522;
    }
    if (k22_stricmp(name, "matViewInv") == 0) {
        return &g_scr_state_183;
    }
    if (k22_stricmp(name, "matProj") == 0) {
        return &g_bsp_state_44;
    }
    if (k22_stricmp(name, "matWorld") == 0) {
        return &g_bsp_state_46;
    }
    return NULL;
}

/* Formats and logs a WDL compiler error or warning with source line and token caret context. */
u32 CScriptCompiler_ReportScriptCompilerDiagnostic(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code,
    const char *severity)
{
    char line_buf[256];
    char fmt_buf[256];
    s32 is_error = (severity != NULL && strcmp(severity, "Error") == 0);
    s32 is_warning = (severity != NULL && strcmp(severity, "Warning") == 0);
    s32 stmt_index;

    if (is_error) {
        u32 prev_reported = g_ren_state_1;

        g_ren_state_1 = 1U;
        if (prev_reported == 0U) {
            return 0U;
        }
    }

    if (is_warning) {
        if (msg != NULL && strcmp(msg, "Element not used") == 0 &&
            (g_ren_state_57 & WDL_FLAG_UNUSED_WARN) == 0U) {
            return 0U;
        }
        if ((g_ren_state_57 & WDL_FLAG_WARNINGS) == 0U) {
            return 0U;
        }
        g_scr_state_135 += 1U;
    } else {
        if ((s32)g_scr_state_149 >= 0) {
            if (g_scr_state_149 == g_scr_state_138) {
                return 0U;
            }
            g_scr_state_138 = g_scr_state_149;
        }
        g_scr_state_133 += 1U;
    }

    if ((u8)g_scr_state_10 != 0U && (s32)g_scr_state_6 > 0 &&
        (s32)(g_scr_state_133 + g_scr_state_135) >= (s32)(g_scr_state_7 + g_scr_state_6)) {
        while (Acknex_PumpWindowMessages() == 0) {
        }
        if ((s32)g_scr_state_149 < 0 && Acknex_ReadInkeyCharFromBuffer() == WDL_KEY_ESCAPE) {
            g_ren_state_57 &= ~WDL_FLAG_WARNINGS;
            g_scr_state_133 += 1U;
            g_scr_state_149 = 0U;
        }
        g_scr_state_7 = g_scr_state_133 + g_scr_state_135;
        Acknex_SendLogMessage("\n");
    }

    stmt_index = (s32)g_scr_state_149;
    *(u8 *)(void *)&g_scr_state_145 = 0U;
    strcpy(line_buf, (const char *)(void *)&g_ack_runtime);
    if (stmt_index < 0) {
        line_buf[0] = '\0';
    }

    if ((u8)g_scr_state_5 == 0U || err_code == NULL) {
        err_code = "";
    }
    if (msg == NULL) {
        msg = "Warning";
    }

    if (g_scr_state_136 != 0U) {
        const char *trimmed = line_buf;
        char **prev_token_table = (char **)(void *)&g_scr_state_142;
        char **token_base = (char **)(void *)&g_scr_state_143;
        s32 col_offset;

        while (*trimmed == ' ') {
            trimmed += 1;
        }
        if (stmt_index < 0) {
            sprintf(fmt_buf, "< %s>\n%s ", trimmed, (const char *)(uintptr_t)g_scr_state_136);
        } else {
            sprintf(
                fmt_buf,
                "< %s>\n%s %d:%d ",
                trimmed,
                (const char *)(uintptr_t)g_scr_state_136,
                (s32)g_scr_state_148,
                (s32)g_ren_state_53 - 1);
        }

        col_offset = (s32)((uintptr_t)prev_token_table[g_ren_state_53] - (uintptr_t)token_base[0]);
        if (col_offset > 0 && col_offset < WDL_DIAG_CARET_MAX_COL) {
            fmt_buf[col_offset + 1] = '^';
        }
        strcpy(line_buf, fmt_buf);
    }

    if (detail_a == NULL) {
        detail_a = "";
    }
    if (detail_b == NULL) {
        detail_b = "";
    }
    if (detail_c == NULL) {
        detail_c = "";
    }

    sprintf(
        fmt_buf,
        "\n%s %s(%s): %s %s %s %s \n",
        line_buf,
        severity,
        err_code,
        msg,
        detail_a,
        detail_b,
        detail_c);

    if ((u8)g_scr_state_10 == 0U) {
        g_scr_state_137 += 1U;
    } else {
        Acknex_SendLogMessage("%s", fmt_buf);
    }

    if ((u8)g_scr_state_10 == 0U && is_error && strcmp(msg, "[Esc] hit") != 0) {
        MessageBeep(0xFFFFFFFFU);
    }
    return 0U;
}

/* Reports a WDL compiler error through the shared diagnostic formatter. */
void CScriptCompiler_ReportScriptError(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code)
{
    CScriptCompiler_ReportScriptCompilerDiagnostic(msg, detail_a, detail_b, detail_c, err_code, "Error");
}

/* Defines or redefines a preprocessor macro in the active macro linked list. */
u32 CScriptCompiler_DefineMacro(const char *name, const char *value, s32 token_type)
{
    K22MacroNode *node;
    char *value_copy;

    if (name == NULL || value == NULL) {
        CScriptCompiler_ReportScriptError("Syntax error -", "missing", "STRING", NULL, "33");
        return 0xFFFFFFFFU;
    }
    if (*name == '\0' || *value == '\0') {
        return 0xFFFFFFFFU;
    }

    node = (K22MacroNode *)(uintptr_t)g_scr_state_160;
    while (node != NULL && k22_stricmp(node->name, name) != 0) {
        K22MacroNode *next_node = node->next;

        node = next_node;
    }

    if (node == NULL) {
        size_t alloc_size = offsetof(K22MacroNode, inline_name) + strlen(name) + 1U;

        node = (K22MacroNode *)Acknex_AllocZeroMemory((u32)alloc_size);
        if (node == NULL) {
            return 0xFFFFFFFEU;
        }
        node->next = (K22MacroNode *)(uintptr_t)g_scr_state_160;
        g_scr_state_160 = (u32)(uintptr_t)node;
        node->name = node->inline_name;
        strcpy(node->inline_name, name);
    } else {
        if (node->kind_flag == WDL_MACRO_KIND_CONST) {
            return 0U;
        }
        if (node->value != NULL) {
            Acknex_StrForNumImpl(node->value);
            node->value = NULL;
        }
        g_ren_state_53 = 2U;
        CScriptCompiler_ReportScriptCompilerDiagnostic(
            "Double definition", name, NULL, NULL, "34", "Warning");
    }

    value_copy = (char *)Acknex_AllocZeroMemory((u32)(strlen(value) + 1U));
    node->value = value_copy;
    if (value_copy == NULL) {
        return 0xFFFFFFFEU;
    }

    strcpy(value_copy, value);
    node->token_type = token_type;
    if (token_type == WDL_MACRO_TOK_CONST) {
        node->kind_flag = WDL_MACRO_KIND_CONST;
        node->token_type = 0;
    } else if (token_type == WDL_MACRO_TOK_LOCAL) {
        node->kind_flag = WDL_MACRO_KIND_LOCAL;
        node->token_type = 0;
    }
    return 0U;
}

/* Resolves an unqualified WDL identifier (symbol, synonym, callback, function, or input/matrix). */
u32 CScriptCompiler_ResolveWDLSymbolParameter(
    const char *name,
    K22WdlOperandDesc *out_desc,
    s32 report_errors)
{
    K22SymbolEntry *sym;

    out_desc->obj_ptr = NULL;
    out_desc->obj_type = 0;
    if (*name == '\0') {
        return 0U;
    }

    if (k22_stricmp(name, "NULL") == 0) {
        out_desc->const_value = 0;
        return 1U;
    }

    sym = Acknex_FindSymbolByType(name, 0);
    out_desc->flags &= WDL_OP_CLEAR_SYNONYM_MASK;

    if (sym != NULL) {
        if (sym->sym_type == WDL_TYPE_SYNONYM) {
            const K22SynonymEntry *syn = (const K22SynonymEntry *)sym->obj_ptr;

            if (syn == NULL) {
                return 0U;
            }
            out_desc->resolved_type = syn->target_type;
            out_desc->member_ptr = syn->target_ptr;
            out_desc->obj_type = syn->target_type;
            out_desc->obj_ptr = syn->target_ptr;
            out_desc->flags |= WDL_OP_FLAG_SYNONYM;
            if (syn->flags != 0U) {
                out_desc->flags |= WDL_OP_FLAG_SYNONYM_EXT;
            }
            return 1U;
        }

        out_desc->obj_ptr = sym->obj_ptr;
        out_desc->obj_type = sym->sym_type;
        if (sym->sym_type == WDL_TYPE_VECTOR_OR_VAR) {
            const WdlSymbolsK22ScriptVarObj *script_var = (const WdlSymbolsK22ScriptVarObj *)out_desc->obj_ptr;

            if ((script_var->flags & WDL_SYM_VAR_READONLY) != 0U) {
                out_desc->flags |= WDL_OP_FLAG_CONST | WDL_OP_FLAG_SYMBOL;
            }
            if ((script_var->flags & WDL_SYM_VAR_CONST) != 0U) {
                out_desc->flags |= WDL_OP_FLAG_READONLY;
            }
            out_desc->member_ptr = (void *)(uintptr_t)&script_var->vec[0];
            out_desc->resolved_type = WDL_TYPE_VAR;
            return 1U;
        }
        if (sym->sym_type == WDL_TYPE_SKILL) {
            WdlSymbolsK22ScriptArrayObj *arr_obj = (WdlSymbolsK22ScriptArrayObj *)out_desc->obj_ptr;

            out_desc->member_ptr = arr_obj->data;
            out_desc->resolved_type = WDL_TYPE_VAR;
            return 1U;
        }

        out_desc->resolved_type = sym->sym_type;
        out_desc->const_value = (s32)(intptr_t)sym->obj_ptr;
        out_desc->flags |= WDL_OP_FLAG_SYMBOL;
        return 1U;
    }

    g_ren_state_1 = 0U;
    out_desc->obj_ptr = CCScriptVM_ResolveEngineCallbackVarByName(name);
    if (out_desc->obj_ptr != NULL) {
        g_ren_state_1 = 1U;
        out_desc->obj_type = WDL_TYPE_FUNC;
        out_desc->resolved_type = WDL_TYPE_FUNC;
        out_desc->member_ptr = out_desc->obj_ptr;
        return 1U;
    }

    g_ren_state_1 = 1U;
    if (out_desc->resolved_type == WDL_TYPE_FUNC) {
        void *func_ptr = CScriptCompiler_DeclareScriptFunction(name);

        out_desc->const_value = (s32)(intptr_t)func_ptr;
        out_desc->obj_ptr = func_ptr;
        out_desc->obj_type = WDL_TYPE_FUNC;
        return 1U;
    }

    out_desc->const_value = 0;
    out_desc->resolved_type = 0;
    out_desc->member_ptr = NULL;
    out_desc->obj_ptr = CScriptCompiler_ResolveInputOrMatrixBinding(name);
    if (out_desc->obj_ptr != NULL) {
        g_ren_state_1 = 1U;
        out_desc->flags |= WDL_OP_FLAG_READONLY;
        out_desc->obj_type = WDL_TYPE_VAR;
        out_desc->resolved_type = WDL_TYPE_VAR;
        out_desc->member_ptr = out_desc->obj_ptr;
        return 1U;
    }

    if (report_errors != 0) {
        CScriptCompiler_ReportScriptError("Parameter unknown", name, NULL, NULL, "63");
    }
    return 0U;
}

/* Evaluates IFDEF/IFNDEF/IFELSE/ENDIF/DEFINE/UNDEF directives on the conditional stack. */
u32 CScriptCompiler_EvaluateWDLPreprocessorDirective(
    u8 **cond_stack_ptr,
    u8 *cond_stack_base)
{
    const char *directive = (const char *)(uintptr_t)g_scr_state_151;

    if (k22_stricmp(directive, "ENDIF") == 0) {
        *cond_stack_ptr -= 1;
        if (*cond_stack_ptr < cond_stack_base) {
            CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, NULL, NULL, "7");
            *cond_stack_ptr = cond_stack_base;
            return 0xFFFFFFFFU;
        }
        return 1U;
    }

    if (k22_stricmp(directive, "IFELSE") == 0) {
        u8 *cur = *cond_stack_ptr;

        if (cur[-1] == 0U) {
            *cur = (*cur == 0U) ? 1U : 0U;
            return 1U;
        }
        *cur = 1U;
        return 1U;
    }

    if (k22_stricmp(directive, "IFDEF") == 0 || k22_stricmp(directive, "IFNDEF") == 0) {
        u8 *next_slot;
        u8 prev_skip;
        const char *defined;

        g_scr_state_159 = 1U;
        CScriptCompiler_ExpectParameterToken();
        g_scr_state_159 = 0U;

        next_slot = *cond_stack_ptr + 1;
        if (next_slot >= cond_stack_base + WDL_IFDEF_MAX_DEPTH) {
            CScriptCompiler_ReportScriptError(
                "Bad or missing parameter", "too many IFDEFs", NULL, NULL, "14");
            *cond_stack_ptr = cond_stack_base + WDL_IFDEF_MAX_DEPTH;
            return 0xFFFFFFFFU;
        }

        prev_skip = **cond_stack_ptr;
        *cond_stack_ptr = next_slot;
        if (prev_skip != 0U) {
            *next_slot = 1U;
            return 1U;
        }

        *next_slot = 0U;
        defined = CScriptCompiler_IsMacroDefined((const char *)(uintptr_t)g_ren_state_56);
        if (k22_stricmp(directive, "IFDEF") == 0) {
            if (defined == NULL) {
                *next_slot = 1U;
            }
        } else if (defined != NULL) {
            *next_slot = 1U;
        }
        return 1U;
    }

    if (**cond_stack_ptr != 0U) {
        return 2U;
    }

    if (k22_stricmp(directive, "DEFINE") == 0) {
        const char *macro_name;

        if (CScriptCompiler_SkipPreprocessorConditionalBlock() != 0) {
            return 1U;
        }
        macro_name = (const char *)(uintptr_t)g_ren_state_56;
        *(u8 *)(void *)&g_ren_state_55 = 0U;
        if (CScriptCompiler_SkipPreprocessorConditionalBlock() != 0) {
            g_ren_state_56 = (u32)(uintptr_t)macro_name;
        }
        CScriptCompiler_DefineMacro(
            macro_name,
            (const char *)(uintptr_t)g_ren_state_56,
            (s32)g_scr_state_155);
        return 1U;
    }

    if (k22_stricmp(directive, "UNDEF") == 0) {
        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return 0xFFFFFFFFU;
        }
        CScriptCompiler_UndefineMacro((const char *)(uintptr_t)g_ren_state_56);
        return 1U;
    }

    return 0U;
}

/* Resolves obj_name.member_name against the appropriate engine object property table. */
u32 CScriptCompiler_ResolveWDLObjectPropertyMember(
    const char *obj_name,
    const char *member_name,
    K22WdlOperandDesc *out_desc,
    s32 report_errors)
{
    K22SymbolEntry *sym;
    const K22KeywordEntry *kw_table = NULL;

    out_desc->obj_ptr = NULL;
    out_desc->member_ptr = NULL;
    out_desc->const_value = 0;
    out_desc->obj_type = 0;
    out_desc->resolved_type = 0;

    if (*obj_name == '\0' || *member_name == '\0') {
        return 0U;
    }

    g_ren_state_1 = (report_errors != 0) ? 1U : 0U;
    g_scr_state_38 = 0U;
    sym = Acknex_FindSymbolByType(obj_name, 0);
    if (sym != NULL) {
        out_desc->obj_type = sym->sym_type;
        if (sym->sym_type == WDL_TYPE_SYNONYM) {
            const K22SynonymEntry *syn = (const K22SynonymEntry *)sym->obj_ptr;

            g_scr_state_38 = (u32)(uintptr_t)syn;
            if (syn != NULL) {
                out_desc->obj_ptr = syn->target_ptr;
                out_desc->obj_type = syn->target_type;
                if (syn->target_ptr == NULL) {
                    g_ren_state_1 = 1U;
                    CScriptCompiler_ReportScriptError(
                        "Parameter unknown", obj_name, "Keyword", NULL, "58");
                    out_desc->obj_type = 0;
                    out_desc->resolved_type = 0;
                    return 0U;
                }
                out_desc->flags |= WDL_OP_FLAG_PTR;
            }
        } else {
            out_desc->obj_ptr = sym->obj_ptr;
        }
    }

    if (out_desc->obj_ptr == NULL) {
        g_ren_state_1 = 1U;
        CScriptCompiler_ReportScriptError("Parameter unknown", obj_name, "Keyword", NULL, "58");
        out_desc->obj_type = 0;
        out_desc->resolved_type = 0;
        return 0U;
    }

    switch (out_desc->obj_type) {
    case WDL_TYPE_ENTITY:
        if (CScriptCompiler_FindEngineKeyword(
                member_name, (const K22KeywordEntry *)(void *)&g_scr_state_1, out_desc) == 0U) {
            CScriptCompiler_ReportScriptError(
                "Parameter unknown", member_name, "Parameter", NULL, "50");
            return 0U;
        }
        return 1U;

    case WDL_TYPE_SKILL:
        kw_table = k_string_keyword_table;
        break;

    case WDL_TYPE_TEXT:
        if (CScriptCompiler_FindEngineKeyword(
                member_name, (const K22KeywordEntry *)(void *)&g_scr_state_4, out_desc) == 0U) {
            CScriptCompiler_ReportScriptError(
                "Parameter unknown", obj_name, "Parameter", NULL, "54");
            return 0U;
        }
        if (g_scr_state_13 != 0U && out_desc->resolved_type == WDL_TYPE_STRING) {
            const AcknexTypesTEXT *text_obj = (const AcknexTypesTEXT *)out_desc->obj_ptr;

            if (g_scr_state_38 != 0U) {
                CScriptCompiler_ReportScriptError(
                    "Syntax error -",
                    "TEXT synonyms not possible in expressions",
                    NULL,
                    NULL,
                    "269");
            }
            out_desc->member_ptr = text_obj->string;
        }
        return 1U;

    case WDL_TYPE_STRING:
        kw_table = (const K22KeywordEntry *)(void *)&g_scr_state_11;
        break;

    case WDL_TYPE_VECTOR_OR_VAR: {
        const WdlSymbolsK22ScriptVarObj *script_var = (const WdlSymbolsK22ScriptVarObj *)out_desc->obj_ptr;

        if ((script_var->flags & WDL_SYM_VAR_READONLY) != 0U) {
            out_desc->flags |= WDL_OP_FLAG_CONST;
        }
        if ((script_var->flags & WDL_SYM_VAR_CONST) != 0U) {
            out_desc->flags |= WDL_OP_FLAG_READONLY;
        }
        if (CScriptCompiler_FindEngineKeyword(member_name, k_vector_keyword_table, out_desc) != 0U) {
            return 1U;
        }
        CScriptCompiler_ReportScriptError("Parameter unknown", obj_name, "Parameter", NULL, "57");
        return 0U;
    }

    case WDL_TYPE_PANEL:
        if (CScriptCompiler_FindEngineKeyword(
                member_name, (const K22KeywordEntry *)(void *)&g_scr_state_9, out_desc) != 0U) {
            return 1U;
        }
        CScriptCompiler_ReportScriptError("Parameter unknown", obj_name, "Parameter", NULL, "55");
        return 0U;

    case WDL_TYPE_FONT:
        kw_table = (const K22KeywordEntry *)(void *)&g_scr_state_12;
        break;

    case WDL_TYPE_VIEW:
        kw_table = (const K22KeywordEntry *)(void *)&g_scr_state_8;
        break;

    default:
        g_ren_state_1 = 1U;
        CScriptCompiler_ReportScriptError("Parameter unknown", obj_name, "Keyword", NULL, "56");
        return 0U;
    }

    if (CScriptCompiler_FindEngineKeyword(member_name, kw_table, out_desc) != 0U) {
        return 1U;
    }
    CScriptCompiler_ReportScriptError("Parameter unknown", obj_name, "Parameter", NULL, "0");
    return 0U;
}
