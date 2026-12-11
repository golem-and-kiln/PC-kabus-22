#ifndef K22_VFS_ACKNEX_FILE_API_H
#define K22_VFS_ACKNEX_FILE_API_H

/* =========================================================================
 * Kabus 22 Acknex C-Script Text File Fixed-Point Variable I/O API
 * ========================================================================= */

#include "engine_globals.h"
#include <stdio.h>

#define ACKNEX_ERR_SCRIPT_FILE_HANDLE  0x05EA
#define ACK_FIXED_FRAC_MASK            0x03FF
#define ACK_FILE_VAR_WRITE_BUF_SIZE    20

var AcknexApi_FileVarRead(FILE *stream);
var AcknexApi_FileVarWrite(FILE *stream, var value);

#endif /* K22_VFS_ACKNEX_FILE_API_H */
