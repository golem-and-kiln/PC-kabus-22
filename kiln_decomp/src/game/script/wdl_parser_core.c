/* WDL script lexer, token stream navigation, numeric/string parameter parsing, and keyword lookup. */

#include "script/wdl_parser_core.h"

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

static s32 wdl_window_eof_callback(void)
{
    u32 *token_slot = (u32 *)(uintptr_t)g_scr_state_153;

    *token_slot = 0U;
    return 1;
}

static void store_parsed_double(f64 parsed_value)
{
    *(f64 *)(void *)&g_scr_state_152 = parsed_value;
}

/* Clears the three active WDL parser diagnostic/warning/error callbacks. */
void CScriptCompiler_ResetScriptParserCallbacks(void)
{
    g_script_parser_warn_cb = NULL;
    g_script_parser_err_cb = NULL;
    g_script_parser_diag_cb = NULL;
}

/* Handles the conditional WINDOW block keyword and toggles statement skipping callbacks. */
u32 CScriptCompiler_ParseWindowKeyword(void)
{
    const char *keyword = (const char *)(uintptr_t)g_scr_state_151;
    u32 *token_slot = (u32 *)(uintptr_t)g_scr_state_153;

    if (k22_stricmp(keyword, "WINDOW") == 0) {
        if ((g_ren_state_57 & WDL_FLAG_WINDOW_ACTIVE) != 0U) {
            return 1U;
        }
        *token_slot = 0U;
    } else {
        if ((g_ren_state_57 & WDL_FLAG_WINDOW_ACTIVE) == 0U) {
            return 0U;
        }
        *token_slot = 0U;
    }
    g_script_parser_diag_cb = NULL;
    g_script_parser_warn_cb = (void *)(uintptr_t)2U;
    g_script_parser_err_cb = (void *)(uintptr_t)&wdl_window_eof_callback;
    return 1U;
}

/* Validates an integer or decimal numeric string; returns 0 if valid or -1 on syntax error. */
s32 CScriptCompiler_ValidateNumericString(const char *text, char mode_char)
{
    char cur_char;

    while (*text == ' ') {
        text += 1;
    }
    if (*text == '+' || *text == '-') {
        text += 1;
    }

    cur_char = *text;
    while (cur_char != '\0') {
        if (cur_char == '.') {
            if (mode_char == 'I') {
                return -1;
            }
            text += 1;
            cur_char = *text;
            if (cur_char == '\0') {
                return 0;
            }
            while (cur_char >= '0' && cur_char <= '9') {
                text += 1;
                cur_char = *text;
                if (cur_char == '\0') {
                    return 0;
                }
            }
            return -1;
        }
        if (cur_char < '0' || cur_char > '9') {
            return -1;
        }
        text += 1;
        cur_char = *text;
    }
    return 0;
}

/* Unescapes a quoted WDL string literal in-place while mirroring it to the line log buffer. */
void CScriptCompiler_ParseQuotedString(void)
{
    u8 *src = (u8 *)(uintptr_t)g_scr_state_157;
    u8 *dst = src;
    u8 *log_out = (u8 *)(uintptr_t)g_scr_state_158;
    const u8 *log_limit = (const u8 *)(void *)&g_scr_state_146;

    while (*src != 0U) {
        u8 cur_char = *src;

        if (cur_char == (u8)'\n') {
            g_scr_state_148 += 1U;
        }
        cur_char = *src;
        if (cur_char == (u8)'"') {
            *log_out = (u8)'"';
            log_out += 1;
            g_scr_state_158 = (u32)(uintptr_t)log_out;
            *src = 0U;
            *dst = 0U;
            return;
        }
        if (cur_char == (u8)'\\') {
            src += 1;
            g_scr_state_157 = (u32)(uintptr_t)src;
            cur_char = *src;
            if (cur_char == (u8)'"') {
                *dst = (u8)'"';
            } else if (cur_char == (u8)'\\') {
                *dst = (u8)'\\';
            } else {
                *dst = (cur_char == (u8)'n') ? (u8)'\n' : 0U;
            }
        } else {
            *dst = cur_char;
        }

        *log_out = *dst;
        if (log_out < log_limit) {
            log_out += 1;
            g_scr_state_158 = (u32)(uintptr_t)log_out;
        }
        src += 1;
        g_scr_state_157 = (u32)(uintptr_t)src;
        dst += 1;
    }

    *log_out = 0U;
}

/* Skips leading whitespace, records the next WDL token pointer, and returns a delimiter or token cursor. */
char *CScriptCompiler_AdvanceWDLLexerCharAndLineCount(void)
{
    const char *ws_table = (const char *)(void *)&g_core_state_97;
    const char *delim_table = (const char *)(void *)&g_core_state_96;
    char *log_limit = (char *)(void *)&g_scr_state_146;
    char *log_out = (char *)(uintptr_t)g_scr_state_158;
    char *cursor = (char *)(uintptr_t)g_scr_state_157;
    char *token_start;
    char **token_base = (char **)(void *)&g_scr_state_143;
    s32 *token_types = (s32 *)(void *)&g_scr_state_141;

    if (ws_table[(s32)(s8)*cursor] != '\0') {
        do {
            if (*cursor == '\n') {
                g_scr_state_148 += 1U;
                *cursor = ' ';
                log_out = (char *)(uintptr_t)g_scr_state_158;
            }
            if (log_out != NULL && log_out < log_limit) {
                *log_out = ws_table[(s32)(s8)*cursor];
                log_out += 1;
                g_scr_state_158 = (u32)(uintptr_t)log_out;
            }
            cursor += 1;
        } while (ws_table[(s32)(s8)*cursor] != '\0');

        if ((char *)(uintptr_t)g_scr_state_157 != cursor) {
            *(char *)(uintptr_t)g_scr_state_157 = '\0';
            log_out = (char *)(uintptr_t)g_scr_state_158;
        }
    }

    if (log_out == NULL) {
        log_out = (char *)(void *)&g_ack_runtime;
        g_scr_state_158 = (u32)(uintptr_t)log_out;
    }

    token_start = cursor;
    g_scr_state_157 = (u32)(uintptr_t)cursor;

    while (*(char *)(uintptr_t)g_scr_state_157 != '\0') {
        char *cur = (char *)(uintptr_t)g_scr_state_157;
        char cur_char;

        if (*cur == '\n') {
            g_scr_state_148 += 1U;
        }
        cur_char = *cur;
        if (delim_table[(s32)(s8)cur_char] != '\0') {
            if (log_out < log_limit) {
                *log_out = delim_table[(s32)(s8)cur_char];
                g_scr_state_158 += 1U;
            }
            *(u8 *)(void *)&g_scr_state_162 = (u8)*cur;
            *(u8 *)(void *)&g_scr_state_161 = (u8)*cur;
            *cur = '\0';
            return (char *)(void *)&g_scr_state_161;
        }
        if (ws_table[(s32)(s8)cur_char] != '\0') {
            if (log_out < log_limit) {
                *log_out = ws_table[(s32)(s8)cur_char];
                g_scr_state_158 += 1U;
            }
            *cur = '\0';
            break;
        }

        if (log_out < log_limit) {
            *log_out = cur_char;
            log_out += 1;
            g_scr_state_158 = (u32)(uintptr_t)log_out;
        }

        if (cur == token_start) {
            char **token_cursor = (char **)(uintptr_t)g_scr_state_153;
            s32 token_index;

            *token_cursor = cur;
            token_index = (s32)(token_cursor - token_base);
            if (token_index < WDL_TOKEN_INDEX_LIMIT) {
                token_cursor += 1;
                g_scr_state_153 = (u32)(uintptr_t)token_cursor;
            }
            token_types[token_index] = 0;
            *token_cursor = NULL;
            log_out = (char *)(uintptr_t)g_scr_state_158;
        }

        *(u8 *)(void *)&g_scr_state_162 = (u8)*cur;
        cur += 1;
        g_scr_state_157 = (u32)(uintptr_t)cur;
    }

    return (char *)(uintptr_t)g_scr_state_157;
}

/* Advances past skipped tokens and returns the next script token with optional macro expansion. */
char *CScriptCompiler_GetNextScriptToken(void)
{
    char **token_base = (char **)(void *)&g_scr_state_143;
    s32 *token_types = (s32 *)(void *)&g_scr_state_141;
    char **token_cursor = (char **)(uintptr_t)g_scr_state_153;
    char *token = *token_cursor;

    for (;;) {
        s32 token_index;

        g_ren_state_53 += 1U;
        if (token == NULL) {
            return NULL;
        }
        token_index = (s32)(token_cursor - token_base);
        if (token_index >= WDL_TOKEN_INDEX_LIMIT) {
            return NULL;
        }
        g_scr_state_155 = (u32)token_types[token_index];
        if (g_scr_state_155 != WDL_TOK_COMMENT_OR_SKIP) {
            token_cursor += 1;
            g_scr_state_153 = (u32)(uintptr_t)token_cursor;
            if (g_scr_state_159 == 0U && g_scr_state_155 != WDL_TOK_QUOTED_STRING) {
                return (char *)(uintptr_t)CScriptCompiler_ExpandMacro(token);
            }
            return token;
        }
        token_cursor += 1;
        g_scr_state_153 = (u32)(uintptr_t)token_cursor;
        token = *token_cursor;
        g_scr_state_155 = WDL_TOK_COMMENT_OR_SKIP;
    }
}

/* Strips whitespace from a WDL expression, expands any LHS macro, and JIT-compiles it. */
s32 CScriptCompiler_ParseAndCompileExpression(const char *expr_text)
{
    char *expr_buf = (char *)(void *)&g_scr_state_99;
    char *lhs_buf = (char *)(void *)&g_scr_state_94;
    char *op_pos;
    s32 out_len = 0;
    s32 compile_status;

    while (*expr_text != '\0' && out_len < WDL_EXPR_BUF_LIMIT) {
        if (strchr(" \n\t\f\b\r\a", (s32)(u8)*expr_text) == NULL) {
            expr_buf[out_len] = *expr_text;
            out_len += 1;
        }
        expr_text += 1;
    }
    expr_buf[out_len] = '\0';

    op_pos = strpbrk(expr_buf + 1, "=+-*|&^~%/[]");
    if (op_pos != NULL) {
        ptrdiff_t prefix_len = op_pos - expr_buf;

        if (prefix_len <= WDL_EXPR_LHS_MAX_LEN) {
            strncpy(lhs_buf, expr_buf, (size_t)prefix_len);
            lhs_buf[prefix_len] = '\0';
            if (lhs_buf[0] != '\0') {
                const char *expanded = CScriptCompiler_ExpandMacro(lhs_buf);

                if (strlen(expanded) > WDL_EXPR_LHS_MAX_LEN) {
                    return -1;
                }
                strcpy(lhs_buf, expanded);
            }
        }
    }

    compile_status = CScriptJit_JitCompileExpression(expr_buf);
    if (g_scr_state_96 == 0U) {
        lhs_buf[0] = '\0';
    }
    return compile_status;
}

/* Consumes the next token and reports a missing-parameter error if required is nonzero. */
char *CScriptCompiler_ParseRequiredParameter(s32 required)
{
    char *token = CScriptCompiler_GetNextScriptToken();

    g_ren_state_56 = (u32)(uintptr_t)token;
    if (required != 0 && token == NULL) {
        CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, NULL, NULL, "9");
    }
    return token;
}

/* Parses a 1-based array suffix after prefix, converts to 0-based index, and checks bounds. */
s32 CScriptCompiler_ParseArrayIndex(const char *token, const char *prefix, s32 max_count)
{
    size_t prefix_len = strlen(prefix);
    s32 index = (s32)atol(token + prefix_len) - 1;

    if (index < 0 || index >= max_count) {
        CScriptCompiler_ReportScriptError(
            "Range over/underrun", (const char *)(uintptr_t)g_scr_state_151, NULL, NULL, NULL);
    }
    return index;
}

/* Consumes the next parameter token or clears parsed numeric state on EOF. */
u32 CScriptCompiler_ExpectParameterToken(void)
{
    char *token = CScriptCompiler_GetNextScriptToken();

    g_ren_state_56 = (u32)(uintptr_t)token;
    if (token != NULL) {
        *(u8 *)(void *)&g_ren_state_55 = 1U;
        return 0U;
    }
    if (*(u8 *)(void *)&g_ren_state_55 == 1U) {
        CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, NULL, NULL, "9");
    }
    g_ren_state_54 = 0U;
    store_parsed_double(0.0);
    g_scr_state_150 = 0U;
    *(u8 *)(void *)&g_ren_state_55 = 1U;
    return 0xFFFFFFFFU;
}

/* Consumes the next token and converts it to a 22.10 fixed-point var stored in g_scr_state_150. */
s32 CScriptCompiler_ParseFixedPointNumber(s32 mode)
{
    char *token = CScriptCompiler_GetNextScriptToken();
    f64 parsed_num;
    s32 fixed_val;

    g_ren_state_56 = (u32)(uintptr_t)token;
    if (mode == 1 && token == NULL) {
        CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, NULL, NULL, "9");
    }
    if (token == NULL) {
        return 0;
    }
    if (mode >= 1 && CScriptCompiler_ValidateNumericString(token, '\0') < 0) {
        g_ren_state_56 = 0U;
        return 0;
    }

    parsed_num = atof(token);
    store_parsed_double(parsed_num);
    fixed_val = (s32)(parsed_num * (f64)ACKNEX_FIXED_SCALE_F);
    g_scr_state_150 = (u32)fixed_val;
    g_ren_state_54 = (u32)(fixed_val >> ACK_FIXED_SHIFT);
    return fixed_val;
}

/* Consumes and validates a numeric parameter, storing its double and 22.10 fixed-point values. */
u32 CScriptCompiler_ParseFloatParameter(void)
{
    char *token = CScriptCompiler_GetNextScriptToken();
    f64 parsed_num;
    s32 fixed_val;

    g_ren_state_56 = (u32)(uintptr_t)token;
    if (token == NULL) {
        if (*(u8 *)(void *)&g_ren_state_55 == 1U) {
            CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, NULL, NULL, "12");
        }
        g_ren_state_54 = 0U;
        g_scr_state_150 = 0U;
        store_parsed_double(0.0);
        *(u8 *)(void *)&g_ren_state_55 = 1U;
        return 0xFFFFFFFFU;
    }

    *(u8 *)(void *)&g_ren_state_55 = 1U;
    if (CScriptCompiler_ValidateNumericString(token, '\0') < 0) {
        CScriptCompiler_ReportScriptError("Number syntax", token, NULL, NULL, "13");
        store_parsed_double(0.0);
        g_ren_state_56 = 0U;
        g_ren_state_54 = 0U;
        g_scr_state_150 = 0U;
        return 0xFFFFFFFFU;
    }

    parsed_num = atof(token);
    store_parsed_double(parsed_num);
    fixed_val = (s32)(parsed_num * (f64)ACKNEX_FIXED_SCALE_F);
    g_scr_state_150 = (u32)fixed_val;
    g_ren_state_54 = (u32)(fixed_val >> ACK_FIXED_SHIFT);
    return 0U;
}

/* Concatenates remaining tokens of the current statement into the shared line buffer. */
void CScriptCompiler_ConcatenateStringTokens(void)
{
    char *out_buf = (char *)(void *)&g_ack_runtime;
    char **token_base = (char **)(void *)&g_scr_state_143;
    s32 *token_types = (s32 *)(void *)&g_scr_state_141;
    char **token_cursor = (char **)(uintptr_t)g_scr_state_153;
    char fmt_buf[12];

    out_buf[0] = '\0';
    while (*token_cursor != NULL) {
        s32 token_index = (s32)(token_cursor - token_base);
        const char *piece;

        if (token_types[token_index] == WDL_TOK_QUOTED_STRING) {
            sprintf(fmt_buf, "@%d", token_index);
            piece = fmt_buf;
        } else {
            piece = *token_cursor;
        }

        strcat(out_buf, piece);
        if (strlen(out_buf) >= WDL_LINE_BUF_LIMIT) {
            CScriptCompiler_ReportScriptError("String length", out_buf, NULL, NULL, "4");
            return;
        }
        token_cursor += 1;
        g_scr_state_153 = (u32)(uintptr_t)token_cursor;
    }
}

/* Allocates or updates a named/anonymous script STRING object and links it into the global list. */
AcknexTypesSTRING *CScriptCompiler_CreateOrRegisterStringSymbol(
    const char *init_text,
    const char *symbol_name,
    s32 length,
    u32 flags)
{
    K22ScriptStringObj *str_obj;
    K22ScriptStringObj *head;
    K22SymbolEntry *sym_entry;

    if (init_text == NULL && length == 0) {
        CScriptCompiler_ReportScriptError("Syntax error -", symbol_name, NULL, "STRING", "282");
        return NULL;
    }

    if (k22_stricmp(symbol_name, " ") != 0) {
        if (Acknex_RegisterSymbol(symbol_name, WDL_TYPE_STRING, NULL, 0) == -2 ||
            g_ren_state_48 == 0U) {
            return NULL;
        }
        sym_entry = (K22SymbolEntry *)(uintptr_t)g_ren_state_48;
        str_obj = (K22ScriptStringObj *)sym_entry->obj_ptr;
        if (str_obj != NULL) {
            Acknex_StrForNumImpl(str_obj->base.chars);
            str_obj->base.chars = NULL;
            Acknex_StrCatImpl(&str_obj->base, init_text, length, (s32)flags);
            return &str_obj->base;
        }
    }

    str_obj = (K22ScriptStringObj *)Acknex_AllocZeroMemory(sizeof(K22ScriptStringObj));
    head = (K22ScriptStringObj *)(uintptr_t)g_scr_state_178;
    if (head == NULL) {
        str_obj->base.link.index = WDL_STRING_HANDLE_BASE;
    } else {
        str_obj->base.link.index = head->base.link.index + 1;
    }
    str_obj->base.link.next = (AcknexTypesC_LINK *)head;
    g_scr_state_178 = (u32)(uintptr_t)str_obj;

    if (k22_stricmp(symbol_name, " ") == 0) {
        str_obj->base.link.name = " ";
    } else {
        sym_entry = (K22SymbolEntry *)(uintptr_t)g_ren_state_48;
        sym_entry->obj_ptr = str_obj;
        str_obj->base.link.name = sym_entry->name;
    }
    Acknex_StrCatImpl(&str_obj->base, init_text, length, (s32)flags);
    return &str_obj->base;
}

/* Matches the current keyword against keyword and parses a float parameter into out_value. */
u32 CScriptCompiler_MatchTokenAndAdvance(const char *keyword, var *out_value)
{
    if (k22_stricmp((const char *)(uintptr_t)g_scr_state_151, keyword) == 0) {
        CScriptCompiler_ParseFloatParameter();
        *out_value = (var)g_scr_state_150;
        return 1U;
    }
    return 0U;
}

/* Parses a VAR / VAR_INFO / VAR_NSAVE declaration with optional scalar or array initializers. */
s32 CScriptCompiler_ParseVarDeclaration(void)
{
    const char *stmt_kw = (const char *)(uintptr_t)g_scr_state_151;
    u32 flags = 0U;
    const char *decl_name;
    s32 array_len;
    s32 count;
    s32 init_count;
    var init_values[WDL_VAR_INIT_MAX];
    s32 defined;

    if (k22_stricmp(stmt_kw, "VAR_INFO") == 0) {
        flags = WDL_VAR_FLAG_INFO;
    } else if (k22_stricmp(stmt_kw, "VAR_NSAVE") == 0) {
        flags = WDL_VAR_FLAG_NSAVE;
    } else if (k22_stricmp(stmt_kw, "VAR") != 0) {
        return 0;
    }

    decl_name = CScriptCompiler_ParseRequiredParameter(1);
    if (decl_name == NULL) {
        return -1;
    }

    init_count = 0;
    count = 3;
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

    defined = Acknex_DefineGlobalScriptVarOrArray(decl_name, count, flags, init_count, init_values);
    return (defined != 0) ? 1 : -1;
}

/* Matches an indexed array keyword prefix and assigns the parsed float parameter to out_array. */
u32 CScriptCompiler_AssignArrayElementValue(const char *prefix, s32 max_count, var *out_array)
{
    const char *current_token = (const char *)(uintptr_t)g_scr_state_151;
    size_t prefix_len = strlen(prefix);
    s32 index;

    if (k22_strnicmp(current_token, prefix, prefix_len) != 0) {
        return 0U;
    }

    index = (s32)atol(current_token + prefix_len) - 1;
    if (index < 0 || index >= max_count) {
        CScriptCompiler_ReportScriptError("Range over/underrun", current_token, NULL, NULL, NULL);
    }
    CScriptCompiler_ParseFloatParameter();
    out_array[index] = (var)g_scr_state_150;
    return 1U;
}

/* Searches an engine object property keyword table for member_name and fills out_desc. */
u32 CScriptCompiler_FindEngineKeyword(
    const char *member_name,
    const K22KeywordEntry *table,
    K22WdlOperandDesc *out_desc)
{
    s32 index;

    if (table == NULL || out_desc == NULL || member_name == NULL) {
        return 0U;
    }

    for (index = 0; table[index].name != NULL; index += 1) {
        if ((table[index].flags & WDL_KW_FLAG_ARRAY_INDEXED) != 0U) {
            size_t prefix_len = strlen(table[index].name);

            if (k22_strnicmp(member_name, table[index].name, prefix_len) == 0) {
                s32 elem_idx = CScriptCompiler_ParseArrayIndex(
                    member_name, table[index].name, table[index].extra);

                out_desc->member_ptr =
                    (u8 *)out_desc->obj_ptr + table[index].offset + (elem_idx * 4);
                out_desc->resolved_type = table[index].value_type;
                return 1U;
            }
        }

        if (k22_stricmp(member_name, table[index].name) == 0) {
            out_desc->member_ptr = (u8 *)out_desc->obj_ptr + table[index].offset;
            out_desc->resolved_type = table[index].value_type;
            if (table[index].value_type == WDL_TYPE_ARRAY) {
                out_desc->const_value = table[index].extra;
            }
            if ((table[index].flags & WDL_KW_FLAG_READONLY) != 0U) {
                out_desc->flags |= WDL_OP_FLAG_CONST;
            }
            if ((table[index].flags & WDL_KW_FLAG_DEPRECATED) != 0U) {
                CScriptCompiler_ReportScriptCompilerDiagnostic(
                    "Old version keyword", member_name, NULL, NULL, "38", "Warning");
            }
            return 1U;
        }
    }
    return 0U;
}
