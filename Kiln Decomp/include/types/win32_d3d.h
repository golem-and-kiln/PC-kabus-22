#ifndef K22_TYPES_WIN32_D3D_H
#define K22_TYPES_WIN32_D3D_H

/* =========================================================================
 * Portable Win32 & Direct3D 9 / DirectInput / DirectSound Opaque Handles
 * ========================================================================= */

#include "common.h"

typedef u32 K22D3dColor;

typedef void *K22Handle;
typedef void *K22Hwnd;
typedef void *K22Hmenu;
typedef void *K22Hdc;
typedef void *K22Hinstance;

typedef struct K22CriticalSection {
    u8 opaque[24];
} K22CriticalSection;

typedef struct K22D3dViewport9 {
    u32 x;
    u32 y;
    u32 width;
    u32 height;
    f32 min_z;
    f32 max_z;
} K22D3dViewport9;

typedef struct K22Rect {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
} K22Rect;

typedef struct K22IDirect3D9 K22IDirect3D9;
typedef struct K22IDirect3DDevice9 K22IDirect3DDevice9;
typedef struct K22IDirect3DTexture9 K22IDirect3DTexture9;
typedef struct K22IDirect3DSurface9 K22IDirect3DSurface9;
typedef struct K22IDirect3DVertexBuffer9 K22IDirect3DVertexBuffer9;
typedef struct K22IDirect3DIndexBuffer9 K22IDirect3DIndexBuffer9;
typedef struct K22IDirect3DVertexDeclaration9 K22IDirect3DVertexDeclaration9;
typedef struct K22ID3DXEffect K22ID3DXEffect;
typedef struct K22ID3DXMesh K22ID3DXMesh;

K22_ASSERT_X86_LAYOUT(sizeof(K22CriticalSection) == 24, "K22CriticalSection must be 24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dViewport9) == 24, "K22D3dViewport9 must be 24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Rect) == 16, "K22Rect must be 16 bytes");

#endif /* K22_TYPES_WIN32_D3D_H */
