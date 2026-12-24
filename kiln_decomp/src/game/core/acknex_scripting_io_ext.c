/* Extended Acknex scripting declarations, engine startup & WDL compilation, symbol cleanup, and 20-byte contact vector insertion. */

#include "core/acknex_scripting_io_ext.h"

#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp _stricmp
#else
#include <strings.h>
#define k22_stricmp strcasecmp
#endif

static const K22WdlParserCallback s_wdl_block_parsers[] = {
    (K22WdlParserCallback)CScriptCompiler_ParseWindowKeyword,
    (K22WdlParserCallback)CScriptCompiler_ParseDefaultExpressionArgument,
    NULL
};

static const K22WdlParserCallback s_wdl_top_level_parsers[] = {
    (K22WdlParserCallback)CScriptCompiler_SkipRemainingStatementParameters,
    CScriptCompiler_ParseVarDeclaration,
    NULL
};

static s32 run_parser_callback_table(
    const K22WdlParserCallback *table,
    const char *too_many_code,
    const char *missing_code,
    s32 *io_status)
{
    s32 matched = 0;
    s32 idx;

    for (idx = 0; table[idx] != NULL && matched == 0; idx += 1) {
        matched = table[idx]();
        if (matched == -2) {
            *io_status = -2;
        } else if (matched == -1) {
            CScriptCompiler_ReportScriptError(
                "Bad or missing parameter", NULL, NULL, NULL, missing_code);
        } else if (matched == 1 && CScriptCompiler_GetNextScriptToken() != NULL) {
            const char *const *tokens = (const char *const *)(uintptr_t)g_scr_state_153;
            CScriptCompiler_ReportScriptError(
                "Too many parameters", tokens[-1], NULL, NULL, too_many_code);
        }
    }
    return matched;
}

static void copy_bounded_dir_token(char *dst, const char *src, const char *err_code)
{
    if (strlen(src) < K22_WDL_MAX_DIR_LEN) {
        strcpy(dst, src);
    } else {
        CScriptCompiler_ReportScriptError("String length", NULL, NULL, NULL, err_code);
    }
}

static void emit_builtin_engine_defines(void)
{
    static const char *const k_cap_macros[] = {
        "CAPS_FLARE",
        "CAPS_COLOR",
        "CAPS_SHADOW",
        "CAPS_MIRROR",
        "CAPS_BEAM",
        "CAPS_TERRAIN",
        "CAPS_PHYSICS"
    };
    static const struct {
        const char *name;
        s32 value;
    } k_int_macros[] = {
        { "OFF", 0 },
        { "ON", 1 },
        { "EVENT_BLOCK", 1 },
        { "EVENT_ENTITY", 2 },
        { "EVENT_STUCK", 3 },
        { "EVENT_PUSH", 4 },
        { "EVENT_IMPACT", 5 },
        { "EVENT_FRICTION", 6 },
        { "EVENT_DETECT", 7 },
        { "EVENT_SCAN", 8 },
        { "EVENT_SHOOT", 9 },
        { "EVENT_TRIGGER", 10 },
        { "EVENT_SONAR", 11 },
        { "EVENT_FRAME", 12 },
        { "EVENT_TOUCH", 16 },
        { "EVENT_RELEASE", 17 },
        { "EVENT_CLICK", 18 },
        { "EVENT_RIGHTCLICK", 19 },
        { "EVENT_BUTTONUP", 15 },
        { "EVENT_RECEIVE", 13 },
        { "EVENT_DISCONNECT", 20 },
        { "EVENT_JOIN", 32 },
        { "EVENT_LEAVE", 33 },
        { "EVENT_STRING", 34 },
        { "EVENT_VAR", 37 },
        { "CONNECT_SERVER", 1 },
        { "CONNECT_CLIENT", 2 },
        { "CONTENT_EMPTY", 1 },
        { "CONTENT_PASSABLE", 2 },
        { "CONTENT_SOLID", 3 },
        { "IGNORE_ME", 1 },
        { "IGNORE_YOU", 2 },
        { "IGNORE_PASSABLE", 4 },
        { "IGNORE_PASSENTS", 8 },
        { "IGNORE_MODELS", 16 },
        { "IGNORE_SPRITES", 32 },
        { "IGNORE_TERRAIN", 256 },
        { "IGNORE_MAPS", 128 },
        { "IGNORE_PUSH", 512 },
        { "ACTIVATE_SHOOT", 1024 },
        { "ACTIVATE_SONAR", 2048 },
        { "ACTIVATE_TRIGGER", 4096 },
        { "SCAN_TEXTURE", 65536 },
        { "USE_BOX", 8192 },
        { "GET_HITVERTEX", 16384 },
        { "GLIDE", 262144 },
        { "SV_VARS", 1 },
        { "SV_INFO", 2 },
        { "SV_STRINGS", 4 },
        { "SV_SYS", 4096 },
        { "SV_POINTERS", 8 },
        { "SV_BMAPS", 16 },
        { "SV_KEYS", 64 },
        { "SV_FUNCTIONS", 32 },
        { "SV_PANELS", 1024 },
        { "SV_VIEWS", 512 },
        { "SV_SKY", 256 },
        { "SV_LEVEL", 128 },
        { "SV_MATERIAL", 8192 },
        { "SV_PATH", 16384 },
        { "SV_STRUCT", 32768 },
        { "SV_PHYSICS", 131072 },
        { "SV_ALL", 0x000FFFFF },
        { "SEND_VEC", 1 },
        { "SEND_ALL", 2 },
        { "SEND_RATE", 4 },
        { "SEND_UNRELIABLE", 8 },
        { "ANM_CYCLE", 1 },
        { "ANM_ADD", 2 },
        { "PH_RIGID", 1 },
        { "PH_WAVE", 2 },
        { "PH_BOX", 0 },
        { "PH_SPHERE", 1 },
        { "PH_CYLINDER", 2 },
        { "PH_POLY", 3 },
        { "PH_BALL", 1 },
        { "PH_HINGE", 2 },
        { "PH_SLIDER", 3 },
        { "PH_WHEEL", 4 }
    };
    size_t idx;

    CScriptCompiler_EmitParserWarning("RELEASE");
    CScriptCompiler_EmitParserWarning("DIRECT3D");
    if ((g_render_freeze_flag & K22_NET_MODE_SERVER) != 0) {
        CScriptCompiler_EmitParserWarning("SERVER");
    }
    if ((g_render_freeze_flag & K22_NET_MODE_CLIENT) != 0) {
        CScriptCompiler_EmitParserWarning("CLIENT");
    }
    if ((g_ren_state_86 & K22_SCR_MODE_STARTER_BIT) != 0U) {
        CScriptCompiler_EmitParserWarning("WMB");
    }
    for (idx = 0U; idx < ARRAY_COUNT(k_cap_macros); idx += 1U) {
        CScriptCompiler_EmitParserWarning(k_cap_macros[idx]);
    }
    for (idx = 0U; idx < ARRAY_COUNT(k_int_macros); idx += 1U) {
        Acknex_LogIntegerWarning(k_int_macros[idx].name, k_int_macros[idx].value);
    }
}

static void configure_d3d_device_capabilities(const char *adapter_desc)
{
    const K22D3dCaps9Full *caps = (const K22D3dCaps9Full *)(uintptr_t)g_app_state_15;
    u32 min_tex_dim;
    u32 vs_ver;
    u32 ps_ver;

    if ((caps->raster_caps & K22_D3D_CAPS_RASTER_WBUFFER) != 0U) {
        g_ren_state_623 = 1U;
    }
    if (g_bsp_state_3 != 0U) {
        if (caps->max_simultaneous_textures >= 2U && (s8)caps->texture_op_caps < 0) {
            g_bsp_state_3 |= K22_BSP_CAPS_DOT3_OR_SIGNED;
        }
        if ((caps->texture_op_caps & K22_D3D_CAPS_TEXOP_ADD) != 0U &&
            ((s8)caps->texture_op_caps < 0 || (caps->texture_op_caps & K22_D3D_CAPS_CUBE_FILTER) != 0U)) {
            g_bsp_state_3 |= K22_BSP_CAPS_MODULATE2X;
        }
        if ((caps->texture_op_caps & K22_D3D_CAPS_TEXOP_ADD) != 0U &&
            (caps->texture_op_caps & K22_D3D_CAPS_TEXOP_MODULATE2X) != 0U &&
            caps->max_texture_width > 0x200U) {
            g_bsp_state_3 |= K22_BSP_CAPS_ADD;
        }
        if (caps->max_simultaneous_textures < 2U ||
            (caps->texture_op_caps & K22_D3D_CAPS_TEXOP_ADD) == 0U ||
            ((s8)caps->texture_op_caps >= 0 && (caps->texture_op_caps & K22_D3D_CAPS_CUBE_FILTER) == 0U) ||
            (caps->texture_op_caps & K22_D3D_CAPS_TEXOP_MODULATE2X) == 0U ||
            caps->max_texture_width < 0x200U) {
            g_bsp_state_3 &= ~K22_BSP_CAPS_MULTITEX_OK;
        }
        if ((caps->texture_filter_caps & K22_D3D_CAPS_FILTER_MIP) != 0U) {
            g_bsp_state_3 |= K22_BSP_CAPS_MIPFILTER;
        }
        if ((caps->cube_texture_filter_caps & K22_D3D_CAPS_CUBE_FILTER) != 0U) {
            g_bsp_state_3 |= K22_BSP_CAPS_CUBEFILTER;
        }
        if ((caps->texture_caps & K22_D3D_CAPS_TEX_PERSP) != 0U) {
            g_bsp_state_3 |= K22_BSP_CAPS_PERSPECTIVE;
        }
        if ((caps->texture_caps & K22_D3D_CAPS_TEX_CUBEMAP) != 0U) {
            g_bsp_state_3 |= K22_BSP_CAPS_CUBEMAP;
        }
        if ((caps->dev_caps & K22_D3D_CAPS_DEV_TNL) != 0U) {
            g_bsp_state_3 |= K22_BSP_CAPS_HW_TNL;
        }
        if ((caps->dev_caps & K22_D3D_CAPS_DEV_PURE) != 0U) {
            g_bsp_state_3 |= K22_BSP_CAPS_PURE_TNL;
        }
        if ((caps->stencil_caps & K22_D3D_CAPS_STENCIL_TWOSIDED) == 0U) {
            g_bsp_state_3 &= ~K22_BSP_CAPS_TWOSIDED;
        }
    }

    min_tex_dim = (caps->max_texture_width <= caps->max_texture_height)
        ? caps->max_texture_width
        : caps->max_texture_height;
    if (caps->max_active_lights != 0U) {
        g_ren_state_21 = caps->max_active_lights;
    }
    if ((u32)(*g_ack_max_lights >> ACK_FIXED_SHIFT) < g_ren_state_21) {
        g_ren_state_21 = (u32)(*g_ack_max_lights >> ACK_FIXED_SHIFT);
    }
    if (caps->max_vertex_blend_matrices != 0U) {
        g_core_state_24 = caps->max_vertex_blend_matrices;
    }
    if (caps->max_vertex_blend_matrix_index != 0U) {
        g_core_state_25 = caps->max_vertex_blend_matrix_index;
    }
    if (caps->max_point_size != 0.0f) {
        *(f32 *)(void *)&g_core_state_26 = caps->max_point_size;
    }

    vs_ver = caps->vertex_shader_version;
    ps_ver = caps->pixel_shader_version;
    *g_ack_d3d_shaderversion = (var)(
        (((vs_ver & K22_D3D_CAPS_SHADER_MASK_LO) * 100U) + (ps_ver & K22_D3D_CAPS_SHADER_MASK_LO)) * 0x400U +
        (((vs_ver & K22_D3D_CAPS_SHADER_MASK_HI) * 100U) + (ps_ver & K22_D3D_CAPS_SHADER_MASK_HI)) * 0x28U);

    if ((caps->dev_caps & K22_D3D_CAPS_DEV_HWRASTER) != 0U) {
        const char *quality_label;

        Acknex_SendLogMessage("\n%s ", adapter_desc);
        if (g_ren_state_623 == 0U) {
            quality_label = "bad";
        } else if ((g_bsp_state_3 & K22_BSP_CAPS_PURE_TNL) != 0U) {
            quality_label = "pure T&L";
        } else if ((g_bsp_state_3 & K22_BSP_CAPS_HW_TNL) != 0U) {
            quality_label = "T&L";
        } else if ((g_bsp_state_3 & K22_BSP_CAPS_MULTITEX_OK) != 0U) {
            quality_label = "good";
        } else if (g_bsp_state_3 == 0U) {
            quality_label = "weak";
        } else {
            quality_label = "slow";
        }
        Acknex_SendLogMessage(quality_label);
        Acknex_SendLogMessage(" device %x detected", g_bsp_state_3);
    }

    if ((s32)min_tex_dim < (s32)g_ren_state_19) {
        g_ren_state_19 = min_tex_dim;
    }
    if (g_bsp_state_3 == 0U) {
        if ((s32)g_ren_state_19 < K22_TEX_LIMIT_MIN) {
            g_ren_state_19 = (u32)K22_TEX_LIMIT_MIN;
        } else if ((s32)g_ren_state_19 > K22_TEX_LIMIT_SW_MAX) {
            g_ren_state_19 = (u32)K22_TEX_LIMIT_SW_MAX;
        }
    } else if ((s32)g_ren_state_19 < K22_TEX_LIMIT_MIN) {
        g_ren_state_19 = (u32)K22_TEX_LIMIT_MIN;
    } else if ((s32)g_ren_state_19 > K22_TEX_LIMIT_HW_MAX) {
        g_ren_state_19 = (u32)K22_TEX_LIMIT_HW_MAX;
    }
    g_ren_state_20 = K22_MIN_TEX_SIZE_INIT;
    Acknex_DiagImpl("\nD3D device %s %x selected", adapter_desc, g_bsp_state_3);
}

/* Verifies that every declared script function has a body or extern flag after compilation. */
void Acknex_ValidateScriptFunctionDefinitions(void)
{
    if ((g_ren_state_86 & K22_SCR_MODE_COMPILED_MASK) != 0U) {
        const K22ScriptFuncDefNode *func_def = (const K22ScriptFuncDefNode *)(uintptr_t)g_ent_state_8;

        for (; func_def != NULL; func_def = func_def->next) {
            if (func_def->code_ptr == NULL && (func_def->flags & K22_FUNC_DEF_EXTERN_BIT) == 0U) {
                CScriptCompiler_ReportScriptError(
                    "Syntax error -",
                    "nonexistent/empty function",
                    func_def->name,
                    NULL,
                    "97");
            }
        }
    }
}

/* Validates script function definitions, counts savable symbols, and resets parser token state. */
void Acknex_ResetScriptParserState(void)
{
    g_scr_state_149 = 0xFFFFFFFFU;
    g_scr_state_136 = 0U;
    Acknex_ValidateScriptFunctionDefinitions();
    Acknex_CountSavableObjects();
    g_scr_state_149 = 0xFFFFFFFFU;
}

/* Parses scalar or braced array initializers for a var declaration and defines the global var/array. */
s32 Acknex_ParseVarInitializers(u32 script_var_flags)
{
    const char *decl_name = (const char *)(uintptr_t)g_ren_state_56;
    s32 init_count = 0;
    s32 count = 3;
    s32 array_len;
    var init_values[WDL_VAR_INIT_MAX];
    s32 defined;

    CScriptCompiler_ParseFixedPointNumber(0);
    array_len = (s32)g_ren_state_54;
    if (g_ren_state_56 != 0U) {
        if (g_scr_state_155 == WDL_TOK_ARRAY_LBRACK) {
            count = array_len;
            do {
                CScriptCompiler_ParseFixedPointNumber(2);
                if (g_ren_state_56 == 0U) {
                    break;
                }
                init_values[init_count] = (var)g_scr_state_150;
                init_count += 1;
                if (init_count > array_len || init_count >= WDL_VAR_INIT_MAX) {
                    CScriptCompiler_ReportScriptError(
                        "Syntax error -", decl_name, "too many elements", NULL, NULL);
                }
            } while (g_ren_state_56 != 0U);
        } else {
            init_values[0] = (var)g_scr_state_150;
            init_count = 1;
        }
    }

    defined = Acknex_DefineGlobalScriptVarOrArray(decl_name, count, script_var_flags, init_count, init_values);
    return (defined != 0) ? 1 : -1;
}

/* Inserts count copies of *value before pos in a std::vector<K22ContactRecord20>. */
void Acknex_InsertStruct20VectorRange(
    AcknexScriptingIoK22ContactVector20 *vec,
    K22ContactRecord20 *pos,
    u32 count,
    const K22ContactRecord20 *value)
{
    K22ContactRecord20 val_copy = *value;
    u32 cur_cap;
    u32 cur_size;
    u32 tail_count;

    if (count == 0U) {
        return;
    }

    cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if (K22_VEC20_MAX_COUNT - cur_size < count) {
        CRT_ThrowVectorTooLong();
    }

    if (cur_cap < cur_size + count) {
        u32 new_cap = (K22_VEC20_MAX_COUNT - (cur_cap >> 1) < cur_cap) ? 0U : (cur_cap + (cur_cap >> 1));
        K22ContactRecord20 *new_buf;
        size_t prefix_count;

        if (new_cap < cur_size + count) {
            new_cap = Acknex_GetContactVectorElementCount(vec) + count;
        }
        new_buf = (K22ContactRecord20 *)crt_operator_new(new_cap * (u32)sizeof(K22ContactRecord20));
        prefix_count = (size_t)(pos - vec->first);
        Acknex_CopyContactArrayRange(vec->first, pos, new_buf);
        Acknex_FillContactArrayCount(new_buf + prefix_count, count, &val_copy);
        Acknex_CopyContactArrayRange(pos, vec->last, new_buf + prefix_count + count);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + cur_size + count;
        vec->first = new_buf;
        return;
    }

    tail_count = (u32)(vec->last - pos);
    if (tail_count < count) {
        K22ContactRecord20 *old_last = vec->last;

        Acknex_CopyContactArrayRange(pos, old_last, pos + count);
        Acknex_FillContactArrayCountAndAdvance(old_last, count - tail_count, &val_copy);
        vec->last = old_last + count;
        Acknex_FillContactArrayRange(pos, old_last, &val_copy);
        return;
    }

    {
        K22ContactRecord20 *old_last = vec->last;
        K22ContactRecord20 *split_pos = old_last - count;

        Acknex_CopyContactArrayRange(split_pos, old_last, old_last);
        vec->last = old_last + count;
        Acknex_CopyBackward20ByteElements(pos, split_pos, old_last);
        Acknex_FillContactArrayRange(pos, pos + count, &val_copy);
    }
}

/* Frees every registered STRING object and its backing character buffer during engine teardown. */
void Acknex_PurgeAllStringSymbols(void)
{
    while (g_scr_state_178 != 0U) {
        K22ScriptStringObj *str_obj = (K22ScriptStringObj *)(uintptr_t)g_scr_state_178;

        g_scr_state_178 = (u32)(uintptr_t)str_obj->base.link.next;
        if ((str_obj->base.flags & K22_STR_STATIC_BUF_BIT) == 0) {
            Acknex_StrForNumImpl(str_obj->base.chars);
            str_obj->base.chars = NULL;
        }
        if (str_obj->base.link.name != NULL && strcmp(str_obj->base.link.name, " ") != 0) {
            Acknex_RemoveSymbol(str_obj->base.link.name, 0);
        }
        Acknex_StrForNumImpl(str_obj);
    }
    g_scr_state_178 = 0U;
}

/* Frees every registered script var/array object and the variable index lookup table. */
void Acknex_PurgeAllVarSymbols(void)
{
    while (g_core_state_154 != 0U) {
        K22ScriptArrayObj *script_var_obj = (K22ScriptArrayObj *)(uintptr_t)g_core_state_154;

        g_core_state_154 = (u32)(uintptr_t)script_var_obj->next;
        Acknex_RemoveSymbol(script_var_obj->name, 0);
        Acknex_StrForNumImpl(script_var_obj);
    }
    g_core_state_154 = 0U;
    if (g_scr_state_179 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_scr_state_179);
        g_scr_state_179 = 0U;
    }
}

/* Defines or initializes a global script var/array or updates an existing VECTOR/array symbol. */
s32 Acknex_DefineGlobalScriptVarOrArray(
    const char *name,
    s32 count,
    u32 flags,
    s32 init_count,
    const var *init_values)
{
    K22SymbolEntry *existing = Acknex_FindSymbolByType(name, 0);
    s32 clamped_init = (count < init_count) ? count : init_count;
    s32 idx;

    if (existing != NULL) {
        if (existing->sym_type == WDL_TYPE_SKILL) {
            K22ScriptArrayObj *arr = (K22ScriptArrayObj *)existing->obj_ptr;

            if (arr->count_var != (count << ACK_FIXED_SHIFT)) {
                CScriptCompiler_ReportScriptCompilerDiagnostic(
                    "Twice defined", name, NULL, NULL, NULL, "Error");
                return 0;
            }
            for (idx = 0; idx < clamped_init; idx += 1) {
                arr->data[idx] = init_values[idx];
            }
            return (s32)(uintptr_t)arr;
        }
        if (existing->sym_type == WDL_TYPE_VECTOR_OR_VAR && count <= 3) {
            K22ScriptVarObj *vec_obj = (K22ScriptVarObj *)existing->obj_ptr;

            if (clamped_init > 0) {
                vec_obj->vec[0] = init_values[0];
            }
            if (clamped_init > 1) {
                vec_obj->vec[1] = init_values[1];
            }
            if (clamped_init > 2) {
                vec_obj->vec[2] = init_values[2];
            }
            return 1;
        }
        CScriptCompiler_ReportScriptCompilerDiagnostic(
            "Twice defined", name, NULL, NULL, NULL, "Error");
        return 0;
    }

    Acknex_RegisterSymbol(name, WDL_TYPE_SKILL, NULL, 0);
    if (g_ren_state_48 == 0U) {
        CScriptCompiler_ReportScriptCompilerDiagnostic(
            "Twice defined", name, NULL, NULL, NULL, "Error");
        return 0;
    }

    {
        K22SymbolEntry *sym_entry = (K22SymbolEntry *)(uintptr_t)g_ren_state_48;
        u32 alloc_bytes = (u32)(count * (s32)sizeof(var) + (s32)offsetof(K22ScriptArrayObj, data));
        K22ScriptArrayObj *arr = (K22ScriptArrayObj *)Acknex_AllocZeroMemory(alloc_bytes);
        K22ScriptArrayObj *head;
        u32 next_id;

        if (arr == NULL) {
            return 0;
        }
        head = (K22ScriptArrayObj *)(uintptr_t)g_core_state_154;
        next_id = (head == NULL) ? 1U : ((head->flags_and_id & K22_HANDLE_INDEX_MASK) + 1U);
        arr->flags_and_id = next_id | ((flags == 0U) ? K22_VAR_FLAG_DEFAULT : flags);
        arr->next = head;
        g_core_state_154 = (u32)(uintptr_t)arr;
        sym_entry->obj_ptr = arr;
        arr->name = sym_entry->name;
        arr->count_var = count << ACK_FIXED_SHIFT;
        for (idx = 0; idx < clamped_init; idx += 1) {
            arr->data[idx] = init_values[idx];
        }
        return (s32)(uintptr_t)arr;
    }
}

/* Parses top-level or block-level WDL declarations from script_buf into compiler tables. */
u32 Acknex_ParseWDLScriptBufferDeclarations(void *script_buf, s32 flags)
{
    u32 prev_cursor = g_scr_state_157;
    u32 prev_line = g_scr_state_148;
    u32 prev_col = g_scr_state_147;
    char *prev_ifdef_tag = g_script_ifdef_skip_tag;
    u8 ifdef_stack[K22_WDL_IFDEF_STACK_SIZE];
    s32 status = 0;

    if (script_buf == NULL) {
        return 0xFFFFFFFFU;
    }

    g_ren_state_57 |= (u32)flags;
    g_script_ifdef_skip_tag = (char *)ifdef_stack;
    ifdef_stack[0] = 0U;
    Acknex_SetScriptSourceBuffer((char *)script_buf);
    if ((g_ren_state_57 & K22_PARSER_FLAG_INLINE_EXPR) != 0U) {
        Acknex_SetScriptParserCallbacks();
        g_script_parser_diag_cb = NULL;
    }

    for (;;) {
        const char *stmt_kw;
        u8 *ifdef_cursor;
        u32 pp_result;

        g_ren_state_53 = 1U;
        g_ren_state_55 = 1U;
        g_ren_state_1 = 1U;
        if ((s32)g_scr_state_133 > 0) {
            status = -2;
            break;
        }
        if ((s32)CScriptCompiler_TokenizeNextWDLStatement() == -1) {
            break;
        }

        stmt_kw = CScriptCompiler_GetNextScriptToken();
        g_ren_state_56 = (u32)(uintptr_t)stmt_kw;
        g_ren_state_55 = 1U;
        g_scr_state_151 = g_ren_state_56;
        if (stmt_kw == NULL) {
            g_ren_state_54 = 0U;
            *(f64 *)(void *)&g_scr_state_152 = 0.0;
            g_scr_state_150 = 0U;
            g_scr_state_151 = 0U;
            continue;
        }

        ifdef_cursor = (u8 *)g_script_ifdef_skip_tag;
        pp_result = CScriptCompiler_EvaluateWDLPreprocessorDirective(&ifdef_cursor, ifdef_stack);
        g_script_ifdef_skip_tag = (char *)ifdef_cursor;

        if (pp_result != 0U) {
            if (pp_result == 1U) {
                const char *const *tokens = (const char *const *)(uintptr_t)g_scr_state_153;
                const char *next_tok = (tokens != NULL) ? tokens[0] : NULL;
                const u8 *char_table = (const u8 *)&g_core_state_96;

                if (next_tok != NULL && char_table[(u8)next_tok[0]] == 0U) {
                    CScriptCompiler_ReportScriptError(
                        "Wrong or missing ',;'", NULL, NULL, NULL, "15");
                }
            }
            if (status == -2) {
                break;
            }
            continue;
        }

        if ((uintptr_t)g_script_parser_warn_cb == K22_PARSER_STATE_TOP ||
            (uintptr_t)g_script_parser_warn_cb == K22_PARSER_STATE_BLOCK) {
            if ((g_ren_state_57 & K22_PARSER_FLAG_INLINE_EXPR) != 0U) {
                break;
            }
            if ((uintptr_t)g_script_parser_warn_cb == K22_PARSER_STATE_BLOCK) {
                if (run_parser_callback_table(s_wdl_block_parsers, "17", "18", &status) == 0) {
                    CScriptCompiler_ReportScriptError(
                        "Parameter unknown", stmt_kw, NULL, "bad keyword in { }", "19");
                }
            } else if (run_parser_callback_table(s_wdl_top_level_parsers, "20", "21", &status) == 0) {
                if (k22_stricmp(stmt_kw, "BIND") == 0 || k22_stricmp(stmt_kw, "LEVEL") == 0) {
                    CScriptCompiler_ExpectParameterToken();
                } else if (k22_stricmp(stmt_kw, "SAVEDIR") == 0) {
                    if (CScriptCompiler_ExpectParameterToken() == 0U &&
                        (g_ren_state_57 & K22_PARSER_FLAG_NO_INCLUDE) == 0U &&
                        *(const char *)(const void *)&g_core_state_186 == '\0') {
                        copy_bounded_dir_token(
                            (char *)(void *)&g_core_state_186,
                            (const char *)(uintptr_t)g_ren_state_56,
                            "25");
                    }
                } else if (k22_stricmp(stmt_kw, "PLUGINDIR") == 0) {
                    if (CScriptCompiler_ExpectParameterToken() == 0U &&
                        (g_ren_state_57 & K22_PARSER_FLAG_NO_INCLUDE) == 0U) {
                        copy_bounded_dir_token(
                            (char *)(void *)&g_core_state_188,
                            (const char *)(uintptr_t)g_ren_state_56,
                            "25");
                    }
                } else if (k22_stricmp(stmt_kw, "INCLUDE") == 0) {
                    if (CScriptCompiler_ExpectParameterToken() == 0U &&
                        (g_ren_state_57 & K22_PARSER_FLAG_NO_INCLUDE) == 0U) {
                        const char *inc_name = (const char *)(uintptr_t)g_ren_state_56;

                        if (strlen(inc_name) < K22_WDL_MAX_INCLUDE_LEN) {
                            status = Acknex_UpdateImpl(inc_name);
                            if (g_core_state_98 != 0U) {
                                g_script_ifdef_skip_tag = prev_ifdef_tag;
                                g_scr_state_147 = prev_col;
                                g_scr_state_148 = prev_line;
                                g_scr_state_157 = prev_cursor;
                                return (u32)status;
                            }
                            if (status == -1) {
                                CScriptCompiler_ReportScriptError(
                                    "Can't open", inc_name, NULL, NULL, "26");
                                continue;
                            }
                        } else {
                            CScriptCompiler_ReportScriptError(
                                "Filename length", inc_name, NULL, NULL, "26");
                        }
                    }
                } else if (k22_stricmp(stmt_kw, "PRINT") == 0) {
                    if (CScriptCompiler_ExpectParameterToken() == 0U &&
                        (g_ren_state_57 & K22_PARSER_FLAG_NO_INCLUDE) == 0U &&
                        (u8)g_scr_state_10 != 0U) {
                        Acknex_SendLogMessage("%s", (const char *)(uintptr_t)g_ren_state_56);
                    }
                } else if (k22_stricmp(stmt_kw, "PATH") == 0) {
                    if (CScriptCompiler_ExpectParameterToken() == 0U &&
                        (g_ren_state_57 & K22_PARSER_FLAG_NO_INCLUDE) == 0U) {
                        Acknex_AddFolderOrAddResource((const char *)(uintptr_t)g_ren_state_56, 0);
                    }
                } else if (k22_stricmp(stmt_kw, "RESOURCE") == 0) {
                    if (CScriptCompiler_ExpectParameterToken() == 0U &&
                        (g_ren_state_57 & K22_PARSER_FLAG_NO_INCLUDE) == 0U) {
                        CWrsVfs_OpenResourceArchive((const char *)(uintptr_t)g_ren_state_56);
                    }
                } else if (k22_stricmp(stmt_kw, "HALT") != 0) {
                    CScriptCompiler_ReportScriptError(
                        "Keyword unknown", stmt_kw, NULL, NULL, "29");
                }
            }
        } else if (g_script_parser_err_cb == NULL) {
            CScriptCompiler_ReportScriptError(
                "Keyword unknown", stmt_kw, NULL, NULL, "29");
        } else {
            s32 cb_res = ((K22WdlParserCallback)(uintptr_t)g_script_parser_err_cb)();

            if (cb_res == 1) {
                if (CScriptCompiler_GetNextScriptToken() != NULL) {
                    const char *const *tokens = (const char *const *)(uintptr_t)g_scr_state_153;
                    CScriptCompiler_ReportScriptError(
                        "Too many parameters", tokens[-1], NULL, NULL, "1");
                }
            } else if (cb_res == -1) {
                CScriptCompiler_ReportScriptError(
                    "Bad or missing parameter", NULL, NULL, NULL, "2");
            } else if (cb_res == -2) {
                status = -2;
                break;
            } else if (cb_res != -3) {
                CScriptCompiler_ReportScriptError(
                    "Keyword unknown", stmt_kw, NULL, NULL, "29");
            }
        }

        if (status == -2) {
            break;
        }
    }

    if (g_core_state_98 == 0U) {
        if ((g_ren_state_57 & K22_PARSER_FLAG_INLINE_EXPR) == 0U &&
            (g_script_parser_warn_cb != NULL || g_scr_state_143 != 0U)) {
            CScriptCompiler_ReportScriptError(
                "Script error", "missing bracket", NULL, NULL, "31");
        }
        if (g_script_ifdef_skip_tag != (char *)ifdef_stack) {
            CScriptCompiler_ReportScriptError(
                "Bad or missing parameter", "ifdef", NULL, NULL, "341");
        }
    }

    g_script_ifdef_skip_tag = prev_ifdef_tag;
    g_scr_state_148 = prev_line;
    g_scr_state_157 = prev_cursor;
    g_scr_state_147 = prev_col;
    return (u32)status;
}

/* Initializes subsystems, D3D capabilities, builtin symbols, and compiles startup WDL scripts. */
s32 Acknex_InitializeEngineAndCompileScripts(void)
{
    char *script_path = (char *)(void *)&g_core_state_190;
    char *wrs_path = (char *)(void *)&g_core_state_191;
    char *app_name_buf = (char *)(void *)&g_bsp_state_12;
    char *work_dir_buf = (char *)(void *)&g_core_state_185;
    SIZE_T avail_mem_kb = 0U;
    s32 wrs_count;

    if (Acknex_VerifyEngineFileIntegrity((s32)g_core_state_85) < 0) {
        return 0;
    }

    Acknex_SendLogMessage("3D GameStudio \xA9 Conitec . Dieburg . San Diego . www.3dgamestudio.com");
    Acknex_SendLogMessage(
        "\n%s - %s release V%s%s / %s\n",
        "A6 engine",
        "professional",
        "6.31.4",
        "",
        "Nov 18 2004");

    if (script_path[0] != '\0') {
        char work_dir[260];
        char *slash;

        if (strstr(script_path, ".") == NULL) {
            strncpy(wrs_path, script_path, 0x7BU);
            strcat(wrs_path, ".WRS");
            strcat(script_path, ".WDL");
            g_ren_state_86 |= K22_SCR_MODE_WDL_SOURCE;
        }
        if (wrs_path[0] != '\0' && (s32)Acknex_VerifyGameDataLicenseKey(wrs_path) < 0) {
            return 0;
        }

        memset(work_dir, 0, sizeof(work_dir));
        Acknex_CopyPathAndStripExtension(script_path, work_dir);
        slash = strrchr(work_dir, '\\');
        if (slash == NULL) {
            strcpy(app_name_buf, work_dir);
        } else {
            strcpy(app_name_buf, slash + 1);
            *slash = '\0';
            strcpy(work_dir_buf, work_dir);
            crt_proc_005b9a45(work_dir);
            {
                char *base_slash = strrchr(script_path, '\\');
                size_t tail_len = strlen(base_slash + 1) + 1U;
                memmove(script_path, base_slash + 1, tail_len);
            }
        }
        g_scr_state_136 = (u32)(uintptr_t)script_path;
    }

    Acknex_SendLogMessage("\n");
    Acknex_LoadAckportPlugin();
    Acknex_InitScriptTokenizer();
    Acknex_ResetInputBuffers();
    Acknex_AllocateRenderQueues();
    Acknex_ResetTextOverlayState();
    Acknex_RegisterBuiltinEngineMapAndEntitySymbols();
    Acknex_RegisterBuiltinEngineSkillSymbols();
    Acknex_RegisterBuiltinSystemStrings();
    Acknex_RegisterBuiltinColorVariables();
    Acknex_TimerImpl(K22_TIMER_CMD_START);
    Acknex_InitMouseKeyboardAndJoystickInput(&g_app_state_1);

    if (g_render_freeze_flag != 1) {
        if ((g_app_state_1 & K22_DEV_MASK_MOUSE) != 0U) {
            Acknex_SendLogMessage("\nMouse found");
        }
        if ((g_app_state_1 & K22_DEV_MASK_JOYSTICK) != 0U) {
            Acknex_SendLogMessage("\nJoystick found");
        }
        if (Acknex_ResetRenderTargetMetrics() != 0) {
            Acknex_SendLogMessage("\n%s opened", CAudioMgr_GetSoundMixerConfigGlobal());
        }
        CAcknexApp_UpdateClientDimensions();
        {
            const char *adapter_desc =
                ((const K22AcknexAppDescView *)(const void *)&g_acknex_app)->adapter_description;

            if (adapter_desc != NULL) {
                configure_d3d_device_capabilities(adapter_desc);
            }
        }
    }

    wrs_count = CWrsVfs_OpenResourceArchive(wrs_path);
    if (wrs_count < 3) {
        if ((g_ren_state_86 & K22_SCR_MODE_COMPILED_MASK) != 0U) {
            Acknex_SendLogMessage("\nLoading %s...", script_path);
        } else if ((g_ren_state_86 & K22_SCR_MODE_STARTER_BIT) != 0U) {
            Acknex_SendLogMessage("\nCompiling %s - [Esc] to abort..", script_path);
        }
    } else {
        Acknex_SendLogMessage("\nOpening %d resources in %s..", wrs_count, script_path);
    }

    emit_builtin_engine_defines();
    CWorldEntityMgr_InitNetworkSubsystem();
    Acknex_InitBuiltinDefaultMaterials();

    *g_ack_d3d_texmemory = g_video_total_mem_kb;
    *g_ack_d3d_textotal = g_video_total_mem_kb - g_video_free_mem_kb;
    *g_ack_d3d_texfree = g_video_free_mem_kb;
    *g_ack_d3d_triplebuffer = (var)((g_bsp_state_3 & K22_BSP_CAPS_MULTITEX_OK) << ACK_FIXED_SHIFT);
    *g_ack_d3d_texmax = (var)(g_ren_state_19 << ACK_FIXED_SHIFT);
    *(var *)(uintptr_t)g_ent_state_24 = *g_ack_d3d_texmax;
    *(var *)(uintptr_t)g_phys_state_6 = (var)(g_ent_state_1 * 0x2800U);
    *g_ack_d3d_transform = (var)(g_bsp_state_3 & K22_BSP_CAPS_HW_TNL);

    Acknex_LoadSystemFontAndSprite();
    Acknex_LoadDefaultInternalScript();

    if ((g_ren_state_86 & K22_SCR_MODE_COMPILED_MASK) != 0U) {
        if ((g_ren_state_86 & K22_SCR_MODE_WDL_SOURCE) != 0U) {
            if (Acknex_UpdateImpl(script_path) < 0) {
                Acknex_SendLogMessage("\nCan't run %s", script_path);
                return 0;
            }
            if (Acknex_ShutdownEngineOnError("\nScript error") != 0) {
                return 0;
            }
        }
        Acknex_DiagImpl("\nScript %s compiled", script_path);
    }

    Acknex_UpdateVideoModeEngineVars();
    Acknex_BuildVarIndexLookupTable();
    Acknex_ResetScriptParserState();
    if (g_render_freeze_flag != 0) {
        CDPlayNetMgr_InitMultiplayerServerOrClientSession();
    }
    Acknex_AutoLoadPluginDllDirectory();
    Acknex_QueryGlobalMemoryStatus(NULL, NULL, NULL, &avail_mem_kb, NULL);
    if (avail_mem_kb < K22_ERR_LOW_MEMORY_THRESHOLD) {
        Acknex_ErrorDispatch_Error(ACKNEX_ERR_OUT_OF_MEMORY, NULL, 0);
    }
    if ((g_ren_state_57 & K22_PARSER_FLAG_ABORTED) != 0U) {
        Acknex_FreeEngineResources(K22_ERR_ENGINE_ABORT_EXIT);
        return 0;
    }
    if (g_scr_state_133 != 0U) {
        Acknex_SendLogMessage("\nError in script or level");
        Acknex_FreeEngineResources(K22_ERR_ENGINE_ABORT_EXIT);
        return 0;
    }

    g_scr_state_10 = 0U;
    g_core_state_11 = 0U;
    *(f32 *)(void *)&g_core_state_81 = Acknex_TimerImpl(K22_TIMER_CMD_GETAPPTIME);
    Acknex_UpdateKeyboardAndMovementAxes();
    if (g_render_freeze_flag == K22_NET_MODE_CLIENT) {
        CWorldEntityMgr_BroadcastSessionJoined();
    }
    return 1;
}

/* SEH exception filter fallback for Acknex_DllOpenImpl reporting plugin load failure. */
void *Acknex_CatchDllOpen(const char *dll_path)
{
    Acknex_ErrorDispatch_Error(K22_ERR_DLL_OPEN_FAULT, dll_path, 0);
    return NULL;
}

/* Allocates and populates the direct var-ID lookup table from the global var symbol list. */
void Acknex_BuildVarIndexLookupTable(void)
{
    K22ScriptArrayObj *head = (K22ScriptArrayObj *)(uintptr_t)g_core_state_154;
    u32 max_id = head->flags_and_id & K22_HANDLE_INDEX_MASK;
    K22ScriptArrayObj **table = (K22ScriptArrayObj **)Acknex_EngineAllocAligned(
        (max_id + 1U) * (u32)sizeof(K22ScriptArrayObj *));
    K22ScriptArrayObj *cur;

    g_scr_state_179 = (u32)(uintptr_t)table;
    for (cur = head; cur != NULL; cur = cur->next) {
        table[cur->flags_and_id & K22_HANDLE_INDEX_MASK] = cur;
    }
    table[0] = NULL;
}

/* Clamps mouse_pos to screen bounds, updates mouse hotspot coords, and dispatches panel/entity hits. */
void Acknex_UpdateMousePositionAndHitTest(void)
{
    s32 mouse_x;
    s32 mouse_y;

    if (*g_ack_mouse_mode == 0) {
        g_app_state_22 = 0U;
        return;
    }

    mouse_x = g_ack_mouse_pos[0] >> ACK_FIXED_SHIFT;
    mouse_y = g_ack_mouse_pos[1] >> ACK_FIXED_SHIFT;
    if (mouse_x < 0) {
        mouse_x = 0;
    } else if (mouse_x > g_screen_width_px - 1) {
        mouse_x = g_screen_width_px - 1;
    }
    if (mouse_y < 0) {
        mouse_y = 0;
    } else if (mouse_y > g_screen_height_px - 1) {
        mouse_y = g_screen_height_px - 1;
    }

    g_ack_mouse_pos[0] = mouse_x << ACK_FIXED_SHIFT;
    g_ack_mouse_pos[1] = mouse_y << ACK_FIXED_SHIFT;
    g_app_state_19 = (u32)(g_ack_mouse_spot[0] + g_ack_mouse_pos[0]);
    g_app_state_20 = (u32)(g_ack_mouse_spot[1] + g_ack_mouse_pos[1]);
    g_app_state_22 = g_app_state_9;
    Acknex_UpdateMouseButtonsAndDispatchEvents();
}

/* Initializes or assigns a STRING object's backing buffer, flags, and newline line count. */
void Acknex_StrCatImpl(AcknexTypesSTRING *dst, const char *src, s32 length, s32 flags)
{
    K22ScriptStringObj *ext_str = (K22ScriptStringObj *)dst;
    const char *cursor;

    if (src == NULL) {
        ext_str->base.length = length + 1;
        ext_str->base.chars = (char *)Acknex_AllocZeroMemory((u32)(length + 1));
        ext_str->base.flags |= flags;
    } else if (length != 0) {
        ext_str->base.length = length + 1;
        ext_str->base.chars = (char *)(uintptr_t)src;
        ext_str->base.flags |= flags | K22_STR_STATIC_BUF_BIT;
    } else {
        s32 copy_len = (s32)strlen(src) + 1;

        ext_str->base.length = copy_len;
        ext_str->base.chars = (char *)Acknex_AllocZeroMemory((u32)copy_len);
        strcpy(ext_str->base.chars, src);
        ext_str->base.flags |= flags;
    }

    ext_str->ext_index = -1;
    ext_str->ext_state = 1;
    cursor = ext_str->base.chars;
    while (*cursor != '\0') {
        char cur_char = *cursor;

        cursor += 1;
        if (cur_char == '\n') {
            ext_str->ext_state += 1;
        }
    }
}

/* Registers the 14 built-in engine system STRING symbols (MESSAGE, TEX_NAME, APP_NAME, WORK_DIR, etc.). */
void Acknex_RegisterBuiltinSystemStrings(void)
{
    AcknexTypesSTRING *tex_name_str;
    AcknexTypesSTRING *debug_str;
    AcknexTypesSTRING *watch_str;

    g_ent_state_27 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        NULL, "MESSAGE", 0x100, 0x20U);

    tex_name_str = CScriptCompiler_CreateOrRegisterStringSymbol(NULL, "TEX_NAME", 0x50, 0x20U);
    g_core_state_42 = (u32)(uintptr_t)tex_name_str;
    g_bsp_state_11 = (u32)(uintptr_t)tex_name_str;

    debug_str = CScriptCompiler_CreateOrRegisterStringSymbol(NULL, "DEBUG_STR", 0x400, 0x20U);
    g_core_state_39 = (u32)(uintptr_t)debug_str;
    g_core_state_152 = (u32)(uintptr_t)debug_str;

    watch_str = CScriptCompiler_CreateOrRegisterStringSymbol(NULL, "WATCH_STR", 0x800, 0x20U);
    g_core_state_40 = (u32)(uintptr_t)watch_str;
    g_core_state_153 = (u32)(uintptr_t)watch_str;

    g_core_state_43 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_bsp_state_12, "APP_NAME", 0x20, 0x20U);
    g_core_state_44 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_ent_state_31, "LEVEL_NAME", 0x20, 0x20U);
    g_core_state_45 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_ent_state_32, "PLAYER_NAME", 0x20, 0x20U);
    g_core_state_46 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_ent_state_30, "SESSION_NAME", 0x20, 0x20U);
    g_core_state_47 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_net_state_29, "SERVER_NAME", 0x100, 0x20U);
    g_core_state_48 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_net_state_30, "SERVER_IP", 0x20, 0x20U);
    g_core_state_49 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_core_state_185, "WORK_DIR", 0x100, 0x20U);
    g_core_state_50 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_core_state_186, "SAVE_DIR", 0x100, 0U);
    g_core_state_51 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_core_state_183, "EXE_DIR", 0x100, 0U);
    g_core_state_41 = (u32)(uintptr_t)CScriptCompiler_CreateOrRegisterStringSymbol(
        (const char *)(void *)&g_core_state_13, "delimit_str", 2, 0U);
}
