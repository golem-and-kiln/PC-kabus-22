/* Save-buffer management, script/UI state serialization, WDF header validation, and path dispatch. */

#include "vfs/acknex_save_io_ops.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"

#include <errno.h>

#include <stdio.h>
#include <string.h>

static const char k_default_internal_script[] =
    "on_f2 _save;on_f3 _load;on_f5 _toggle_video;on_f6 _sshot;on_f10 _exit;on_esc _exit;"
    "on_f12 _tog_sounds;on_enter _toggle_screen;on_close _exit;var temp[5];string _tstr;"
    "action _save { game_save(app_name,1,sv_all-sv_info); beep; }"
    "action _load { game_load(app_name,1); }"
    "var _sn;action _sshot {file_for_screen(\"shot_\",_sn);beep;_sn+=1;}"
    "action _exit { exit; }var _mvol_old=50;var _svol_old=50;"
    "action _tog_sounds{if (sound_vol==0){ sound_vol=_svol_old;midi_vol=_mvol_old;return; }"
    "if (midi_vol==0){_svol_old=sound_vol;sound_vol=0;return; }_mvol_old=midi_vol;midi_vol=0;}"
    "view camera {flags visible,audible;}var _camera;var _cam_dist;var _force;var _aforce;"
    "var _speed;var _aspeed;var _dist;entity* player;"
    "action _move_straight {if (player == NULL) { _camera=2; }while (_camera) {"
    "_aforce.tilt = 5*(key_pgup-key_pgdn+mouse_force.y);"
    "if (key_alt==0) {_aforce.pan = -5*(key_force.x+mouse_force.x+joy_force.x);_aforce.roll = 0;}"
    " else {_aforce.pan = 0;_aforce.roll = 5*(key_force.x+mouse_force.x+joy_force.x);}"
    "vec_add(camera.pan,vec_accelerate(_dist,_aspeed,_aforce,0.8));"
    "_force.x=7*(key_force.y+joy_force.y+mouse_right);_force.y=3*(key_comma-key_period);"
    "_force.z=3*(key_home-key_end);vec_accelerate(_dist,_speed,_force,0.5);"
    "if (player != null && _camera==1) {me = player;move me,_dist,nullvector;"
    "camera.genius = my;vec_set(my.pan,camera.pan);vec_set(camera.x,_cam_dist);"
    "vec_rotate(camera.x,camera.pan);vec_add(camera.x,my.x);} else {"
    "camera.genius = null;vec_add(camera.x,vec_rotate(_dist,camera.pan));}wait(1);}}"
    "action _tog_mov {_camera+=1;if (_camera > 2) { _camera=0; }"
    "if (_camera > 0) {beep;if (key_shift==0) { _move_straight(); }}}"
    "action _toggle_video {temp=video_mode;while(1) {if (key_shift==0) {temp+=1;} else {temp-=1;}"
    "if (temp>11) {temp=6;}if (temp<6) {temp=11;}if (video_switch(temp,0,0)) {break;}}}"
    "action _toggle_screen {if (key_alt == 0) { return; }temp = video_screen + 1;"
    "if (temp > 2) { temp = 1; }video_switch(0,0,temp);if (result == 0) { beep; }}"
    "string _cstr[128];text _ctxt { string _cstr; layer 999; }"
    "text _debug_txt {pos_x 2; pos_y 2; layer 999; strings 2; string debug_str,watch_str;}"
    "action _console {_ctxt.pos_x=2;_ctxt.pos_y=screen_size.y-10;_ctxt.visible=1;"
    "inkey(_cstr);if (result==13){execute(_cstr);}_ctxt.visible=0;}"
    "var _dfps;var _dtps;var _dtlv;var _dtcs;var _dtac;var _cang[3];"
    "PANEL _dbg_pan {pos_x 4; pos_y 2; layer 998;"
    "digits 0,2,\" <%.0f>\",_a4font,1,screen_size.x;"
    "digits 0,12,\"fps%5.0f\",_a4font,16,_dfps;digits 0,22,\"kps%5.0f\",_a4font,0.016,_dtps;"
    "digits 0,32,\"x%7.0f\",_a4font,1,camera.x;digits 0,42,\"y%7.0f\",_a4font,1,camera.y;"
    "digits 0,52,\"z%7.0f\",_a4font,1,camera.z;digits 0,62,\"pan%5.0f\",_a4font,1,_cang.pan;"
    "digits 0,72,\"til%5.0f\",_a4font,1,_cang.tilt;digits 0,82,\"rol%5.0f\",_a4font,1,_cang.roll;"
    "digits 65,2,\"ms/frame\",_a4font,0,0;digits 65,12,\"geo%5.1f\",_a4font,1,_dtlv;"
    "digits 65,22,\"ent%5.1f\",_a4font,1,time_entities;digits 65,32,\"par%5.1f\",_a4font,1,time_effects;"
    "digits 65,42,\"mir%5.1f\",_a4font,1,time_portals;digits 65,52,\"pan%5.1f\",_a4font,1,time_panels;"
    "digits 65,62,\"ref%5.1f\",_a4font,1,time_update;digits 65,72,\"srv%5.1f\",_a4font,1,_dtcs;"
    "digits 65,82,\"fnc%5.1f\",_a4font,1,_dtac;digits 65,92,\"phy%5.1f\",_a4font,1,time_physics;"
    "digits 130,2,\" numbers\",_a4font,0,0;digits 130,12,\"ent%5.0f\",_a4font,1,num_entities;"
    "digits 130,22,\"vis%5.0f\",_a4font,1,num_visents;digits 130,32,\"par%5.0f\",_a4font,1,num_particles;"
    "digits 130,42,\"med%5.0f\",_a4font,1,num_mediastreams;digits 130,52,\"fnc%5.0f\",_a4font,1,num_actions;"
    "digits 200,2,\"memory kb\",_a4font,0,0;digits 200,12,\"nex%6.0f\",_a4font,1,nexus;"
    "digits 200,22,\"geo%6.0f\",_a4font,1,d3d_texsurfs;digits 200,32,\"sha%6.0f\",_a4font,1,d3d_texsmaps;"
    "digits 200,42,\"ent%6.0f\",_a4font,1,d3d_texskins;digits 200,52,\"bmp%6.0f\",_a4font,1,d3d_texbmaps;"
    "digits 200,62,\"fre%6.0f\",_a4font,1,d3d_texfree;digits 270,2,\"network\",_a4font,0,0;"
    "digits 270,12,\"lat%4.0f\",_a4font,1,dplay_latency;digits 270,22,\"bps%4.0f\",_a4font,1,dplay_bps;"
    "digits 270,32,\"bpk%4.0f\",_a4font,1,dplay_bpspeak;digits 270,42,\"rel%4.0f\",_a4font,1,dplay_bpsreliable;"
    "digits 270,52,\"unr%4.0f\",_a4font,1,dplay_bpsunreliable;digits 270,62,\"drp%4.0f\",_a4font,1,dplay_dropped;}"
    "action _tog_dbg {beep;if(key_shift) {freeze_mode=(freeze_mode==0);"
    "if(freeze_mode){mouse_mode[1]=mouse_mode;mouse_mode=2;mouse_pointer=2;}"
    "else{mouse_mode=mouse_mode[1];}while(freeze_mode){mouse_pos.x=pointer.x;"
    "mouse_pos.y=pointer.y;if(mouse_left) { watched=mouse_ent; }wait(1);}return;}"
    "if(key_ctrl) {return;}if(d3d_lines==1){_dbg_pan.visible=0;d3d_lines=0;}"
    "else{if(_dbg_pan.visible==1){d3d_lines=1;}else{_dbg_pan.visible=1;"
    "while(_dbg_pan.visible==1){_dfps=0.9*_dfps+0.1/time_frame;"
    "_dtps=0.9*_dtps+0.1*num_vistriangles/time_frame;_dtlv=time_level+time_sky;"
    "_dtcs=time_client+time_server+time_idle;_dtac=time_actions+time_pfuncs;"
    "vec_set(_cang,camera.pan);_cang.pan%=360;_cang.roll%=360;"
    "while(_cang.tilt<-180){_cang.tilt += 360;}while(_cang.tilt>180){_cang.tilt -= 360;}"
    "wait(1);}}}}}DEFINE BG_COLOR,SKY_COLOR;IFDEF HIRES;var video_mode=7;ENDIF;";

static char *ops_raw_cstr(void *storage)
{
    return (char *)storage;
}

static const char *ops_raw_const_cstr(const void *storage)
{
    return (const char *)storage;
}

static void load_event_callback_slot(u32 *slot_ptr)
{
    s32 func_id = (s32)CSaveSystem_ReadBufferDword();

    if (func_id == -1) {
        *slot_ptr = 0U;
    } else if (func_id != 0) {
        *slot_ptr = (u32)(uintptr_t)CWorldEntityMgr_FindEntityById(func_id);
    }
}

static u32 set_wdf_error(u32 sub_code, u32 detail)
{
    g_aud_state_25 = K22_WDF_ERR_INVALID;
    g_aud_state_26 = sub_code;
    g_aud_state_27 = detail;
    return K22_WDF_ERR_INVALID;
}

/* Allocates a zeroed save buffer of byte_count bytes and resets the buffer cursor. */
u32 Acknex_AllocateSaveBuffer(u32 byte_count)
{
    if (g_save_buffer != NULL) {
        Acknex_StrForNumImpl(g_save_buffer);
        g_save_buffer = NULL;
    }
    g_save_buffer_cursor = 0U;
    g_save_buffer = (u8 *)Acknex_AllocZeroMemory(byte_count);
    return (g_save_buffer != NULL) ? byte_count : 0U;
}

/* Unloads the port I/O library and all auto-loaded plugin DLLs. */
void Acknex_UnloadAllPluginLibraries(void)
{
    u32 *plugin_slots = &g_scr_state_130;
    s32 idx;

    Acknex_DiagImpl(",DLL");
    Acknex_UnloadDynamicLibrary();
    for (idx = 0; idx < K22_PLUGIN_DLL_MAX; ++idx) {
        if (plugin_slots[idx] == 0U) {
            return;
        }
        FreeLibrary((HMODULE)(uintptr_t)plugin_slots[idx]);
        plugin_slots[idx] = 0U;
    }
}

/* Returns 1 if filepath's computed checksum matches the embedded whitelist table. */
u32 Acknex_IsFileChecksumWhitelisted(const char *filepath)
{
    const s32 *whitelist = (const s32 *)&g_core_state_17;
    s32 checksum;
    s32 idx;

    if (filepath == NULL || filepath[0] == '\0' || g_core_state_17 == 0U) {
        return 0U;
    }
    checksum = Acknex_ComputeFileChecksum(filepath);
    if (checksum == -1) {
        return 0U;
    }
    for (idx = 0; idx < K22_CHECKSUM_WHITELIST_MAX; ++idx) {
        if (whitelist[idx] == checksum) {
            return 1U;
        }
    }
    return 0U;
}

/* Reads or skips all script var/array payloads from the save buffer in list order. */
u32 Acknex_LoadScriptVariables(void)
{
    K22ScriptVar *script_var_node;

    CSaveSystem_ReadBufferDword();
    for (script_var_node = (K22ScriptVar *)(uintptr_t)g_core_state_154;
         script_var_node != NULL;
         script_var_node = script_var_node->next) {
        s32 byte_len = (script_var_node->count_var >> ACK_FIXED_SHIFT) * 4;
        CSaveSystem_ReadBufferDword();
        if ((script_var_node->flags_and_id & K22_VAR_SKIP_LOAD_MASK) == 0U) {
            Acknex_ReadFromSaveBuffer(script_var_node->data, (u32)byte_len);
        } else {
            Acknex_SeekSaveBufferOffset(byte_len);
        }
    }
    return 0U;
}

/* Restores indexed script var/array entries written by SaveScriptVariables. */
u32 Acknex_ReadVariablesFromSaveBuffer(void)
{
    const K22ScriptVar *head_var = (const K22ScriptVar *)(uintptr_t)g_core_state_154;
    K22ScriptVar **script_var_table = (K22ScriptVar **)(uintptr_t)g_scr_state_179;
    u32 header_tag = CSaveSystem_ReadBufferDword();
    s32 script_var_count;
    s32 idx;

    if (header_tag != head_var->flags_and_id) {
        return (u32)-1;
    }
    script_var_count = (s32)CSaveSystem_ReadBufferDword();
    for (idx = 0; idx < script_var_count; ++idx) {
        u32 script_var_id = CSaveSystem_ReadBufferDword();
        K22ScriptVar *script_var_node = script_var_table[script_var_id & K22_VAR_INDEX_MASK];

        CSaveSystem_ReadBufferDword();
        Acknex_ReadFromSaveBuffer(script_var_node->data, (u32)((script_var_node->count_var >> ACK_FIXED_SHIFT) * 4));
    }
    return 0U;
}

/* Serializes active non-excluded STRING objects into the save buffer. */
u32 Acknex_SaveScriptStrings(void)
{
    const AcknexTypesSTRING *str_obj;
    s32 total_bytes = Acknex_CalcSavedStringsBufferSize();

    CSaveSystem_WriteBufferDword((u32)(total_bytes - 4));
    for (str_obj = (const AcknexTypesSTRING *)(uintptr_t)g_scr_state_178;
         str_obj != NULL;
         str_obj = (const AcknexTypesSTRING *)str_obj->link.next) {
        if ((str_obj->flags & K22_STR_SAVE_ACTIVE_MASK) != 0 &&
            (str_obj->flags & K22_STR_SKIP_SAVE_MASK) == 0) {
            CSaveSystem_WriteBufferDword((u32)str_obj->link.index);
            CSaveSystem_WriteBufferBytes(str_obj->chars, (u32)strlen(str_obj->chars) + 1U);
        }
    }
    return 0U;
}

/* Opens filepath, allocates locked memory for its full contents, and reads it in. */
void *Acknex_ReadEntireFileToMemory(const char *filepath, size_t *size_out)
{
    FILE *stream = fopen(filepath, "rb");
    void *file_buf = NULL;
    size_t file_len;

    if (stream == NULL) {
        return NULL;
    }
    file_len = (size_t)_filelength(_fileno(stream));
    *size_out = file_len;
    if (file_len != 0U) {
        file_buf = Acknex_GlobalAllocLocked((u32)file_len);
        if (file_buf != NULL) {
            fread(file_buf, file_len, 1U, stream);
        }
    }
    fclose(stream);
    return file_buf;
}

/* Loads the hardware port I/O DLL and resolves its InPort/OutPort exports. */
u32 Acknex_LoadPortIoLibrary(const char *dll_path)
{
    HMODULE module_handle;

    if (g_core_state_29 != 0U) {
        return 1U;
    }
    CAssetLoader_CopyStringBounded(ops_raw_cstr(&g_scr_state_89) + 4, dll_path, 0x100);
    module_handle = LoadLibraryA(dll_path);
    g_core_state_29 = (u32)(uintptr_t)module_handle;
    if (module_handle == NULL) {
        return 0U;
    }
    g_core_state_30 = (u32)(uintptr_t)GetProcAddress(module_handle, "InPort");
    g_core_state_31 = (u32)(uintptr_t)GetProcAddress(module_handle, "OutPort");
    return 1U;
}

/* Serializes all BMAPs flagged with BMPF_SAVE into the save buffer. */
u32 Acknex_WriteModifiedBitmapsToSaveBuffer(void)
{
    const AcknexTypesBMAP *bmap;
    u32 saved_count = 0U;

    for (bmap = (const AcknexTypesBMAP *)(uintptr_t)g_ren_state_46;
         bmap != NULL;
         bmap = (const AcknexTypesBMAP *)bmap->link.next) {
        if ((bmap->flags & BMPF_SAVE) != 0) {
            saved_count += 1U;
        }
    }
    CSaveSystem_WriteBufferDword(saved_count);

    for (bmap = (const AcknexTypesBMAP *)(uintptr_t)g_ren_state_46;
         bmap != NULL;
         bmap = (const AcknexTypesBMAP *)bmap->link.next) {
        if ((bmap->flags & BMPF_SAVE) != 0) {
            u32 pixel_bytes = (u32)(bmap->bytespp * bmap->height * bmap->width);
            CSaveSystem_WriteBufferDword((u32)bmap->link.index);
            CSaveSystem_WriteBufferDword(pixel_bytes);
            CSaveSystem_WriteBufferBytes(bmap->pixels, pixel_bytes);
        }
    }
    return 0U;
}

/* Serializes named skill/vector symbols into the save buffer. */
u32 Acknex_WriteSkillsToSaveBuffer(void)
{
    const K22ScriptSymbol *sym;
    u32 saved_count = 0U;

    for (sym = (const K22ScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKILL_SAVED_MASK) != 0U &&
            (sym->flags & K22_SYM_SKIP_SAVE_MASK) == 0U) {
            saved_count += 1U;
        }
    }
    CSaveSystem_WriteBufferDword(saved_count);

    for (sym = (const K22ScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKILL_SAVED_MASK) != 0U &&
            (sym->flags & K22_SYM_SKIP_SAVE_MASK) == 0U) {
            CSaveSystem_WriteBufferBytes(sym->name, (u32)strlen(sym->name) + 1U);
            CSaveSystem_WriteBufferBytes(sym->vec, (u32)sizeof(sym->vec));
        }
    }
    return 0U;
}

/* Serializes script var/array entries marked with the save flag into the save buffer. */
u32 Acknex_SaveScriptVariables(void)
{
    const K22ScriptVar *head_var = (const K22ScriptVar *)(uintptr_t)g_core_state_154;
    const K22ScriptVar *script_var_node;
    u32 saved_count = 0U;

    for (script_var_node = head_var; script_var_node != NULL; script_var_node = script_var_node->next) {
        if ((script_var_node->flags_and_id & K22_VAR_SAVE_FLAG) != 0U) {
            saved_count += 1U;
        }
    }
    CSaveSystem_WriteBufferDword(head_var->flags_and_id);
    CSaveSystem_WriteBufferDword(saved_count);

    for (script_var_node = head_var; script_var_node != NULL; script_var_node = script_var_node->next) {
        if ((script_var_node->flags_and_id & K22_VAR_SAVE_FLAG) != 0U) {
            s32 elem_count = script_var_node->count_var >> ACK_FIXED_SHIFT;
            CSaveSystem_WriteBufferDword(script_var_node->flags_and_id & K22_VAR_INDEX_MASK);
            CSaveSystem_WriteBufferDword((u32)elem_count);
            CSaveSystem_WriteBufferBytes(script_var_node->data, (u32)(elem_count * 4));
        }
    }
    return 1U;
}

/* Deserializes STRING payloads from the save buffer, reallocating dynamic strings as needed. */
u32 Acknex_LoadScriptStrings(void)
{
    s32 remaining_bytes = (s32)CSaveSystem_ReadBufferDword();

    while (remaining_bytes > 0) {
        u32 str_id = CSaveSystem_ReadBufferDword();
        AcknexTypesSTRING *str_obj = Acknex_FindScriptStringById(str_id);
        const char *src_text;
        s32 text_bytes;

        if (str_obj == NULL) {
            return (u32)-1;
        }
        src_text = (const char *)CSaveSystem_GetSaveBufferRemainingBytes();
        text_bytes = (s32)strlen(src_text) + 1;

        if ((str_obj->flags & K22_STR_DYNAMIC_MASK) != 0 && text_bytes != str_obj->length + 1) {
            Acknex_StrForNumImpl(str_obj->chars);
            str_obj->chars = NULL;
            Acknex_StrCatImpl(str_obj, NULL, text_bytes - 1, 0);
        }
        if (str_obj->length < text_bytes) {
            return (u32)-1;
        }
        Acknex_ReadFromSaveBuffer(str_obj->chars, (u32)text_bytes);
        Acknex_CountTextLines(str_obj);
        str_obj->flags |= K22_STR_SAVE_ACTIVE_MASK;
        remaining_bytes += -4 - text_bytes;
    }
    return 0U;
}

/* Validates a loaded WDF resource header, XOR-decrypts its payload, and checks its checksum. */
u32 Acknex_ValidateWdfFileHeader(u8 *file_buf, u32 file_size)
{
    K22WdfHeader *header = (K22WdfHeader *)file_buf;
    s32 checksum;

    if (file_size < K22_WDF_MIN_SIZE) {
        return set_wdf_error(0U, file_size);
    }
    if (memcmp(header->magic, "WDF", 3U) != 0) {
        return set_wdf_error(0U, 0U);
    }
    if (header->file_size != file_size) {
        return set_wdf_error(0U, file_size);
    }
    if (header->version > 1U) {
        return set_wdf_error(0U, header->version);
    }
    checksum = Acknex_XorDecryptBufferAndComputeChecksum(
        file_size - K22_WDF_HEADER_SIZE, header->payload, (s8)header->magic[3]);
    if (header->checksum != checksum) {
        return set_wdf_error(0U, 0U);
    }
    return 0U;
}

/* Parses the built-in default WDL script declarations using a temporary script buffer. */
u32 Acknex_LoadDefaultInternalScript(void)
{
    static const char internal_script_label[] = "internal script";
    u32 saved_script_name = g_scr_state_136;
    size_t script_bytes = strlen(k_default_internal_script) + 1U;
    char saved_app_name[128];
    void *script_copy;
    u32 parse_result;

    if (script_bytes < 2U) {
        return (u32)-1;
    }
    g_scr_state_131 = (u32)(uintptr_t)internal_script_label;
    strcpy(saved_app_name, ops_raw_const_cstr(&g_core_state_190));
    strcpy(ops_raw_cstr(&g_core_state_190), internal_script_label);
    g_scr_state_136 = (u32)(uintptr_t)internal_script_label;

    script_copy = Acknex_EngineAllocAligned((u32)script_bytes);
    if (script_copy == NULL) {
        return (u32)-1;
    }
    memcpy(script_copy, k_default_internal_script, script_bytes);
    parse_result = Acknex_ParseWDLScriptBufferDeclarations(script_copy, 0);
    Acknex_StrForNumImpl(script_copy);

    strcpy(ops_raw_cstr(&g_core_state_190), saved_app_name);
    g_scr_state_136 = saved_script_name;
    return parse_result;
}

/* Executes queued save/load/level-change commands once text input is inactive. */
u32 Acknex_ProcessPendingLevelAndSaveCommands(void)
{
    const char *save_name;
    var slot_var;
    s32 slot_int;

    if ((g_scr_state_164 & K22_CMD_SAVE_BUSY) != 0U) {
        return 1U;
    }
    if (*g_ack_inkey_active == 0) {
        save_name = (const char *)(uintptr_t)g_scr_state_165;
        slot_var = (var)g_scr_state_166;
        slot_int = slot_var >> ACK_FIXED_SHIFT;

        if ((g_scr_state_164 & K22_CMD_SAVE_GAME) != 0U) {
            Acknex_DiagImpl("\nSave(%s,%d)", save_name, slot_int);
            Acknex_SerializeFullGameSaveState(save_name, slot_var);
        } else if ((g_scr_state_164 & K22_CMD_LOAD_GAME) != 0U) {
            Acknex_DiagImpl("\nLoad(%s,%d)", save_name, slot_int);
            Acknex_GameLoadImpl(save_name, slot_var);
        } else if ((g_scr_state_164 & K22_CMD_SAVE_INFO) != 0U) {
            Acknex_DiagImpl("\nSave_info(%s,%d)", save_name, slot_int);
            Acknex_SaveGameInfo(save_name, slot_var);
        } else if ((g_scr_state_164 & K22_CMD_LOAD_INFO) != 0U) {
            Acknex_DiagImpl("\nLoad_info(%s,%d)", save_name, slot_int);
            Acknex_GameLoadImpl(save_name, slot_var);
        } else if ((g_scr_state_164 & K22_CMD_LOAD_LEVEL) != 0U) {
            Acknex_DiagImpl("\nLevel(%s)", save_name);
            Acknex_PurgeLevelAndResetSubsystems(save_name);
        }
    }
    g_scr_state_164 = 0U;
    return 0U;
}

/* Restores serialized PANEL, TEXT, and overlay UI objects matching load_flags. */
u32 Acknex_LoadViewsPanelsAndTextsFromSave(u32 load_flags)
{
    K22SaveUiNode *ui_node;

    for (ui_node = (K22SaveUiNode *)(uintptr_t)g_ent_state_21;
         ui_node != NULL;
         ui_node = (K22SaveUiNode *)ui_node->link.next) {
        if (ui_node->obj_type == K22_UI_TYPE_PANEL) {
            K22SavePanel *panel = (K22SavePanel *)ui_node;
            u32 is_ext = (panel->body.ext.panel_flags2 & K22_PANEL_EXT_SKIP_MASK);

            if (((load_flags & SV_VIEWS) != 0U && is_ext == 0U) ||
                ((load_flags & SV_SKY) != 0U && is_ext != 0U)) {
                s32 event_id;
                panel->pos_x = (var)CSaveSystem_ReadBufferDword();
                panel->pos_y = (var)CSaveSystem_ReadBufferDword();
                panel->flags = (s32)CSaveSystem_ReadBufferDword();
                Acknex_ReadFromSaveBuffer(panel->body.body_data, K22_PANEL_BODY_BYTES);
                Acknex_ReadFromSaveBuffer(panel->body.fields.tail_data, K22_PANEL_TAIL_BYTES);
                event_id = (s32)CSaveSystem_ReadBufferDword();
                if (event_id == -1) {
                    panel->body.fields.event_ref = 0U;
                } else if (event_id != 0) {
                    panel->body.fields.event_ref =
                        (u32)(uintptr_t)CWorldEntityMgr_FindEntityById(event_id);
                }
                panel->body.fields.view_ref =
                    Acknex_FindScriptStructureById(CSaveSystem_ReadBufferDword());
            }
        } else if (ui_node->obj_type == K22_UI_TYPE_TEXT) {
            if ((load_flags & SV_PANELS) != 0U) {
                K22SaveText *text_obj = (K22SaveText *)ui_node;
                s32 str_idx;

                text_obj->pos_x = (var)CSaveSystem_ReadBufferDword();
                text_obj->pos_y = (var)CSaveSystem_ReadBufferDword();
                text_obj->flags = (s32)CSaveSystem_ReadBufferDword();
                text_obj->scale_x = (var)CSaveSystem_ReadBufferDword();
                text_obj->scale_y = (var)CSaveSystem_ReadBufferDword();
                text_obj->bmap = (AcknexTypesBMAP *)(uintptr_t)CSaveSystem_ReadBufferDword();
                text_obj->material = Acknex_FindMaterialById(CSaveSystem_ReadBufferDword());
                text_obj->target_string = Acknex_FindScriptStringById(CSaveSystem_ReadBufferDword());
                for (str_idx = 0; str_idx < text_obj->num_strings; ++str_idx) {
                    text_obj->strings[str_idx] =
                        Acknex_FindScriptStringById(CSaveSystem_ReadBufferDword());
                }
            }
        } else if (ui_node->obj_type == K22_UI_TYPE_OVERLAY && (load_flags & SV_PANELS) != 0U) {
            K22SaveOverlay *overlay = (K22SaveOverlay *)ui_node;
            s32 event_id;

            overlay->pos_x = (var)CSaveSystem_ReadBufferDword();
            overlay->pos_y = (var)CSaveSystem_ReadBufferDword();
            overlay->flags = (s32)CSaveSystem_ReadBufferDword();
            event_id = (s32)CSaveSystem_ReadBufferDword();
            if (event_id == -1) {
                overlay->event_entity = NULL;
            } else if (event_id != 0) {
                overlay->event_entity = CWorldEntityMgr_FindEntityById(event_id);
            }
            overlay->bmap = Acknex_FindBmapById(CSaveSystem_ReadBufferDword());
            overlay->flags = (s32)((u32)overlay->flags & ~K22_OVERLAY_CLEAR_FLAG_MASK);
            overlay->reset_a = K22_OVERLAY_RESET_VAL;
            overlay->reset_b = K22_OVERLAY_RESET_VAL;
        }
    }
    return 0U;
}

/* Builds a full save/load file path into the shared path buffer and validates/creates directories. */
s32 Acknex_FileDispatch_FileCpy(const char *base_name, var slot_num, s32 check_mode, const char *default_ext)
{
    char *full_path = ops_raw_cstr(&g_scr_state_163);
    char *file_buf = ops_raw_cstr(&g_core_state_105);
    const char *savedir = ops_raw_const_cstr(&g_core_state_186);
    struct _finddata_t find_data;
    size_t path_len;

    if (base_name == NULL) {
        return -1;
    }
    full_path[0] = '\0';

    if (slot_num < 0) {
        sprintf(file_buf, "%s", base_name);
    } else {
        char *ext_after_dot = Acknex_Thunk_strrchr(base_name);
        const char *ext = default_ext;
        if (default_ext != NULL && ext_after_dot != NULL) {
            ext_after_dot[-1] = '\0';
            ext = ext_after_dot;
        }
        sprintf(file_buf, "%s%d.%s", base_name, slot_num >> ACK_FIXED_SHIFT, ext);
    }

    if (check_mode < 0) {
        _getcwd(full_path, 0x80);
    } else if (savedir[0] != '\0') {
        if (savedir[1] == ':') {
            strcpy(full_path, savedir);
        } else {
            _getcwd(full_path, 0x80);
            strcat(full_path, "\\");
            strcat(full_path, savedir);
        }
        if (check_mode > 0 && _mkdir(full_path) != 0 && (errno == EACCES || errno == ENOENT)) {
            full_path[0] = '\0';
            return -1;
        }
    }

    path_len = strlen(full_path);
    if (path_len > 0U && full_path[path_len - 1U] != '\\') {
        strcat(full_path, "\\");
    }
    strcat(full_path, file_buf);

    if (check_mode <= 0) {
        if (_findfirst(full_path, &find_data) < 0 || find_data.size == 0U) {
            return -2;
        }
    }
    return 0;
}

/* Restores global script event callback pointers from IDs stored in the save buffer. */
u32 Acknex_LoadScriptEventCallbacksFromSave(void)
{
    u32 *event_slots = &g_scr_state_60;
    u32 *key_slots_a = &g_scr_state_22;
    u32 *key_slots_b = &g_scr_state_62;
    s32 idx;

    for (idx = 0; idx < K22_EVENT_SLOT_COUNT; ++idx) {
        load_event_callback_slot(&event_slots[idx]);
    }
    for (idx = 0; idx < K22_KEY_CALLBACK_COUNT; ++idx) {
        load_event_callback_slot(&key_slots_a[idx]);
        load_event_callback_slot(&key_slots_b[idx]);
    }

    load_event_callback_slot(&g_scr_state_81);
    load_event_callback_slot(&g_scr_state_82);
    load_event_callback_slot(&g_scr_state_83);
    load_event_callback_slot(&g_scr_state_84);
    load_event_callback_slot(&g_scr_state_85);
    load_event_callback_slot(&g_scr_state_86);
    load_event_callback_slot(&g_scr_state_78);
    load_event_callback_slot(&g_scr_state_79);
    load_event_callback_slot(&g_ent_state_13);
    load_event_callback_slot(&g_ent_state_14);
    load_event_callback_slot(&g_ent_state_9);
    load_event_callback_slot(&g_net_state_1);
    load_event_callback_slot(&g_scr_state_77);
    load_event_callback_slot(&g_scr_state_80);
    load_event_callback_slot(&g_ren_state_22);
    load_event_callback_slot(&g_ent_state_10);
    load_event_callback_slot(&g_ent_state_11);
    load_event_callback_slot(&g_ent_state_12);
    return 0U;
}
