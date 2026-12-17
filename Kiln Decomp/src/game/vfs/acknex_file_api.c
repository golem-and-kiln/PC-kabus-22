/* Acknex C-Script file_var_read and file_var_write fixed-point stream I/O helpers. */

#include "vfs/acknex_file_api.h"
#include <string.h>

/* Reads a whitespace-delimited float from stream and converts it to 22.10 fixed-point var. */
var AcknexApi_FileVarRead(FILE *stream)
{
    f32 parsed_value = 0.0f;

    if (stream == NULL) {
        Acknex_ErrorDispatch_Error(ACKNEX_ERR_SCRIPT_FILE_HANDLE, "Script", 0);
    }

    fscanf(stream, "%f ", &parsed_value);
    return (var)(parsed_value * ACKNEX_FIXED_SCALE_F);
}

/* Formats a 22.10 fixed-point var as integer or 3-decimal float and writes it to stream. */
var AcknexApi_FileVarWrite(FILE *stream, var value)
{
    char text_buf[ACK_FILE_VAR_WRITE_BUF_SIZE];
    size_t text_len;
    size_t written;

    if (stream == NULL) {
        Acknex_ErrorDispatch_Error(ACKNEX_ERR_SCRIPT_FILE_HANDLE, "Script", 0);
    }

    if ((value & ACK_FIXED_FRAC_MASK) == 0) {
        sprintf(text_buf, "%d ", ACK_INT_FROM_VAR(value));
    } else {
        sprintf(text_buf, "%.3f ", (f64)((f32)value / ACKNEX_FIXED_SCALE_F));
    }

    text_len = strlen(text_buf);
    written = fwrite(text_buf, 1U, text_len, stream);
    return ACK_VAR_FROM_INT((s32)written);
}
