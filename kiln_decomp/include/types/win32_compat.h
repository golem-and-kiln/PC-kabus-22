/* Portable Win32/COM/DirectX/POSIX compatibility shim for cross-platform Clang syntax checks.
 * On Windows (_WIN32) this forwards straight to the real system headers. */
#ifndef K22_TYPES_WIN32_COMPAT_H
#define K22_TYPES_WIN32_COMPAT_H

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOGDI
#define NOGDI
#endif
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <io.h>
#include <direct.h>
#include <objbase.h>
#else
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/select.h>

#ifndef __stdcall
#define __stdcall
#endif
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __thiscall
#define __thiscall
#endif
#ifndef __fastcall
#define __fastcall
#endif
#ifndef WINAPI
#define WINAPI
#endif
#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef PASCAL
#define PASCAL
#endif
#ifndef FAR
#define FAR
#endif
#ifndef NEAR
#define NEAR
#endif
#ifndef CONST
#define CONST const
#endif
#ifndef IN
#define IN
#endif
#ifndef OUT
#define OUT
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#endif
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef uint32_t DWORD;
typedef uint32_t UINT;
typedef int32_t INT;
typedef int32_t LONG;
typedef uint32_t ULONG;
typedef uint16_t USHORT;
typedef int16_t SHORT;
typedef int64_t LONGLONG;
typedef uint64_t ULONGLONG;
typedef float FLOAT;
typedef char CHAR;
typedef unsigned char UCHAR;
typedef wchar_t WCHAR;
typedef void VOID;
typedef void *PVOID;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef WCHAR *LPWSTR;
typedef const WCHAR *LPCWSTR;
typedef DWORD *LPDWORD;
typedef WORD *LPWORD;
typedef BYTE *LPBYTE;
typedef LONG *LPLONG;
typedef BOOL *LPBOOL;
typedef int *LPINT;
typedef uintptr_t UINT_PTR;
typedef intptr_t INT_PTR;
typedef intptr_t LONG_PTR;
typedef uintptr_t ULONG_PTR;
typedef uintptr_t DWORD_PTR;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef int32_t HRESULT;
typedef uint32_t COLORREF;
typedef uint32_t MMRESULT;
typedef uint32_t FOURCC;
typedef uintptr_t SOCKET;
typedef void *HANDLE;
typedef void *HWND;
typedef void *HINSTANCE;
typedef void *HMODULE;
typedef void *HDC;
typedef void *HICON;
typedef void *HCURSOR;
typedef void *HBRUSH;
typedef void *HFONT;
typedef void *HMENU;
typedef void *HBITMAP;
typedef void *HPALETTE;
typedef void *HGLOBAL;
typedef void *HRGN;
typedef void *HWAVEOUT;
typedef void *HMMIO;

typedef struct K22WinGuid {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID IID;
typedef GUID CLSID;
typedef const GUID *REFIID;
typedef const GUID *REFCLSID;
typedef const GUID *REFGUID;

typedef struct K22WinPoint { LONG x; LONG y; } POINT, *LPPOINT;
typedef struct K22WinRect { LONG left; LONG top; LONG right; LONG bottom; } RECT, *LPRECT;
typedef const RECT *LPCRECT;
typedef struct K22WinSize { LONG cx; LONG cy; } SIZE, *LPSIZE;
typedef union K22WinLargeInt {
    struct { DWORD LowPart; LONG HighPart; };
    LONGLONG QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;
typedef union K22WinULargeInt {
    struct { DWORD LowPart; DWORD HighPart; };
    ULONGLONG QuadPart;
} ULARGE_INTEGER, *PULARGE_INTEGER;
typedef struct K22WinMsg {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG, *LPMSG;
typedef struct K22WinCriticalSection {
    void *Opaque[6];
} CRITICAL_SECTION, *LPCRITICAL_SECTION;
typedef struct K22WinOverlapped {
    ULONG_PTR Internal;
    ULONG_PTR InternalHigh;
    DWORD Offset;
    DWORD OffsetHigh;
    HANDLE hEvent;
} OVERLAPPED, *LPOVERLAPPED;
typedef struct K22WinSecurityAttrs {
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
} SECURITY_ATTRIBUTES, *LPSECURITY_ATTRIBUTES;
typedef struct K22WinFindDataA {
    DWORD dwFileAttributes;
    DWORD ftCreationTime[2];
    DWORD ftLastAccessTime[2];
    DWORD ftLastWriteTime[2];
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    CHAR cFileName[MAX_PATH];
    CHAR cAlternateFileName[14];
} WIN32_FIND_DATAA, *LPWIN32_FIND_DATAA;
typedef struct K22WinFileTime { DWORD dwLowDateTime; DWORD dwHighDateTime; } FILETIME, *LPFILETIME;
typedef struct K22WinSystemTime {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME, *LPSYSTEMTIME;
typedef struct K22WinWaveFormatEx {
    WORD wFormatTag, nChannels;
    DWORD nSamplesPerSec, nAvgBytesPerSec;
    WORD nBlockAlign, wBitsPerSample, cbSize;
} WAVEFORMATEX, *LPWAVEFORMATEX;
typedef struct K22WinSockAddr {
    uint16_t sa_family;
    char sa_data[14];
} SOCKADDR, *LPSOCKADDR;
struct in_addr { uint32_t s_addr; };
typedef struct in_addr IN_ADDR;
typedef struct K22WinSockAddrIn {
    int16_t sin_family;
    uint16_t sin_port;
    IN_ADDR sin_addr;
    char sin_zero[8];
} SOCKADDR_IN, *LPSOCKADDR_IN;

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef DWORD (*LPTHREAD_START_ROUTINE)(LPVOID);
typedef struct K22WinWndClassA {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
} WNDCLASSA, *LPWNDCLASSA;
typedef struct K22WinWndClassExA {
    UINT cbSize;
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
    HICON hIconSm;
} WNDCLASSEXA, *LPWNDCLASSEXA;
typedef struct K22WinKeyState { BYTE k[256]; } K22WinKeyState;
typedef struct K22WinPaletteEntry { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
typedef struct K22WinBitmapInfoHeader {
    DWORD biSize; LONG biWidth; LONG biHeight; WORD biPlanes; WORD biBitCount;
    DWORD biCompression; DWORD biSizeImage; LONG biXPelsPerMeter; LONG biYPelsPerMeter;
    DWORD biClrUsed; DWORD biClrImportant;
} BITMAPINFOHEADER;
typedef struct K22WinRGBQuad { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct K22WinBitmapInfo { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO;
typedef struct K22WinMmIoInfo { DWORD dwFlags; DWORD fccIOProc; void *pIOProc; UINT wErrorRet; DWORD htask; LONG cchBuffer; LPSTR pchBuffer; LPSTR pchNext; LPSTR pchEndRead; LPSTR pchEndWrite; LONG lBufOffset; LONG lDiskOffset; DWORD adwInfo[3]; DWORD dwReserved1; DWORD dwReserved2; HMMIO hmmio; } MMIOINFO;
typedef struct K22WinMmCkInfo { FOURCC ckid; DWORD cksize; FOURCC fccType; DWORD dwDataOffset; DWORD dwFlags; } MMCKINFO;
typedef struct K22WinWsadata { WORD wVersion; WORD wHighVersion; char szDescription[257]; char szSystemStatus[129]; unsigned short iMaxSockets; unsigned short iMaxUdpDg; char *lpVendorInfo; } WSADATA, *LPWSADATA;

/* Common Win32 / CRT / MMSYSTEM constants & stubs for syntax checks */
#define CP_ACP 0
#define MB_OK 0
#define MB_ICONERROR 0x10
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define GENERIC_READ 0x80000000U
#define GENERIC_WRITE 0x40000000U
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define MEM_COMMIT 0x1000
#define MEM_RESERVE 0x2000
#define MEM_RELEASE 0x8000
#define PAGE_READWRITE 0x04
#define PAGE_EXECUTE_READWRITE 0x40
#define GMEM_FIXED 0
#define GMEM_ZEROINIT 0x40
#define GMEM_MOVEABLE 0x02
#define PM_REMOVE 1
#define WM_QUIT 0x0012
#define WM_DESTROY 0x0002
#define WM_CLOSE 0x0010
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define SW_SHOW 5
#define SW_HIDE 0
#define WS_OVERLAPPEDWINDOW 0x00CF0000U
#define WS_POPUP 0x80000000U
#define WS_VISIBLE 0x10000000U
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define WAIT_OBJECT_0 0
#define INFINITE 0xFFFFFFFFU
#define SOCKET_ERROR (-1)
#define INVALID_SOCKET ((SOCKET)(~0))
#define AF_INET 2
#define SOCK_DGRAM 2
#define SOCK_STREAM 1
#define IPPROTO_UDP 17
#define IPPROTO_TCP 6
#define INADDR_ANY 0
#define TIMERR_NOERROR 0
#define _O_RDONLY O_RDONLY
#define _O_WRONLY O_WRONLY
#define _O_RDWR O_RDWR
#define _O_CREAT O_CREAT
#define _O_TRUNC O_TRUNC
#define _O_BINARY 0
#define _S_IREAD S_IRUSR
#define _S_IWRITE S_IWUSR

/* Forward declarations for commonly invoked Win32 APIs (all guarded #ifndef _WIN32) */
extern DWORD GetTickCount(void);
extern DWORD GetLastError(void);
extern void SetLastError(DWORD err);
extern DWORD GetCurrentThreadId(void);
extern DWORD GetCurrentProcessId(void);
extern void Sleep(DWORD ms);
extern BOOL QueryPerformanceCounter(LARGE_INTEGER *lp);
extern BOOL QueryPerformanceFrequency(LARGE_INTEGER *lp);
extern void InitializeCriticalSection(LPCRITICAL_SECTION cs);
extern void DeleteCriticalSection(LPCRITICAL_SECTION cs);
extern void EnterCriticalSection(LPCRITICAL_SECTION cs);
extern void LeaveCriticalSection(LPCRITICAL_SECTION cs);
extern HANDLE CreateFileA(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern BOOL ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern BOOL WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern DWORD SetFilePointer(HANDLE, LONG, LPLONG, DWORD);
extern DWORD GetFileSize(HANDLE, LPDWORD);
extern BOOL CloseHandle(HANDLE);
extern DWORD GetFileAttributesA(LPCSTR);
extern BOOL DeleteFileA(LPCSTR);
extern BOOL CopyFileA(LPCSTR, LPCSTR, BOOL);
extern BOOL MoveFileA(LPCSTR, LPCSTR);
extern BOOL CreateDirectoryA(LPCSTR, LPSECURITY_ATTRIBUTES);
extern DWORD GetCurrentDirectoryA(DWORD, LPSTR);
extern BOOL SetCurrentDirectoryA(LPCSTR);
extern DWORD GetModuleFileNameA(HMODULE, LPSTR, DWORD);
extern HMODULE GetModuleHandleA(LPCSTR);
extern HMODULE LoadLibraryA(LPCSTR);
extern BOOL FreeLibrary(HMODULE);
extern void *GetProcAddress(HMODULE, LPCSTR);
extern HANDLE FindFirstFileA(LPCSTR, LPWIN32_FIND_DATAA);
extern BOOL FindNextFileA(HANDLE, LPWIN32_FIND_DATAA);
extern BOOL FindClose(HANDLE);
extern LPVOID VirtualAlloc(LPVOID, size_t, DWORD, DWORD);
extern BOOL VirtualFree(LPVOID, size_t, DWORD);
extern HGLOBAL GlobalAlloc(UINT, size_t);
extern HGLOBAL GlobalFree(HGLOBAL);
extern LPVOID GlobalLock(HGLOBAL);
extern BOOL GlobalUnlock(HGLOBAL);
extern int MessageBoxA(HWND, LPCSTR, LPCSTR, UINT);
extern int wsprintfA(LPSTR, LPCSTR, ...);
extern int lstrlenA(LPCSTR);
extern LPSTR lstrcpyA(LPSTR, LPCSTR);
extern LPSTR lstrcatA(LPSTR, LPCSTR);
extern int lstrcmpA(LPCSTR, LPCSTR);
extern int lstrcmpiA(LPCSTR, LPCSTR);
extern int _stricmp(const char *, const char *);
extern int _strnicmp(const char *, const char *, size_t);
extern char *_strupr(char *);
extern char *_strlwr(char *);
extern char *_strdup(const char *);
extern int _open(const char *, int, ...);
extern int _close(int);
extern int _read(int, void *, unsigned int);
extern int _write(int, const void *, unsigned int);
extern long _lseek(int, long, int);
extern int _mkdir(const char *);
extern char *_getcwd(char *, int);
extern int _chdir(const char *);
extern int _access(const char *, int);
extern int _unlink(const char *);
extern DWORD timeGetTime(void);
extern MMRESULT timeBeginPeriod(UINT);
extern MMRESULT timeEndPeriod(UINT);
extern void GetLocalTime(LPSYSTEMTIME);
extern void GetSystemTime(LPSYSTEMTIME);
extern BOOL ShowWindow(HWND, int);
extern BOOL UpdateWindow(HWND);
extern BOOL DestroyWindow(HWND);
extern BOOL SetWindowTextA(HWND, LPCSTR);
extern BOOL GetClientRect(HWND, LPRECT);
extern BOOL GetWindowRect(HWND, LPRECT);
extern BOOL AdjustWindowRect(LPRECT, DWORD, BOOL);
extern BOOL MoveWindow(HWND, int, int, int, int, BOOL);
extern LONG GetWindowLongA(HWND, int);
extern LONG SetWindowLongA(HWND, int, LONG);
extern int GetSystemMetrics(int);
extern BOOL PeekMessageA(LPMSG, HWND, UINT, UINT, UINT);
extern BOOL TranslateMessage(const MSG *);
extern LRESULT DispatchMessageA(const MSG *);
extern void PostQuitMessage(int);
extern LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM);
extern HWND CreateWindowExA(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
extern int ShowCursor(BOOL);
extern BOOL SetCursorPos(int, int);
extern BOOL GetCursorPos(LPPOINT);
extern BOOL ScreenToClient(HWND, LPPOINT);
extern BOOL ClientToScreen(HWND, LPPOINT);
extern short GetAsyncKeyState(int);
extern BOOL SetFocus(HWND);
extern HWND GetActiveWindow(void);
extern HWND GetForegroundWindow(void);
extern BOOL SetForegroundWindow(HWND);
extern BOOL IsIconic(HWND);
extern BOOL IsWindow(HWND);
extern BOOL IsWindowVisible(HWND);
extern void OutputDebugStringA(LPCSTR);
extern int WSAStartup(WORD, LPWSADATA);
extern int WSACleanup(void);
extern int WSAGetLastError(void);
extern SOCKET socket(int, int, int);
extern int closesocket(SOCKET);
extern int bind(SOCKET, const SOCKADDR *, int);
extern int connect(SOCKET, const SOCKADDR *, int);
extern int sendto(SOCKET, const char *, int, int, const SOCKADDR *, int);
extern int recvfrom(SOCKET, char *, int, int, SOCKADDR *, int *);
extern int send(SOCKET, const char *, int, int);
extern int recv(SOCKET, char *, int, int);
extern uint16_t htons(uint16_t);
extern uint32_t htonl(uint32_t);
extern uint16_t ntohs(uint16_t);
extern uint32_t ntohl(uint32_t);
extern uint32_t inet_addr(const char *);
extern char *inet_ntoa(IN_ADDR);
extern int ioctlsocket(SOCKET, long, ULONG *);
extern int setsockopt(SOCKET, int, int, const char *, int);
extern HANDLE CreateThread(LPSECURITY_ATTRIBUTES, size_t, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
extern DWORD WaitForSingleObject(HANDLE, DWORD);
extern HANDLE CreateEventA(LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCSTR);
extern BOOL SetEvent(HANDLE);
extern BOOL ResetEvent(HANDLE);
extern int MultiByteToWideChar(UINT, DWORD, LPCSTR, int, LPWSTR, int);
extern int WideCharToMultiByte(UINT, DWORD, LPCWSTR, int, LPSTR, int, LPCSTR, LPBOOL);
extern DWORD GetPrivateProfileStringA(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR);
extern UINT GetPrivateProfileIntA(LPCSTR, LPCSTR, INT, LPCSTR);
extern BOOL WritePrivateProfileStringA(LPCSTR, LPCSTR, LPCSTR, LPCSTR);
extern int GetDeviceCaps(HDC, int);
extern HDC GetDC(HWND);
extern int ReleaseDC(HWND, HDC);
#define GetEnvironmentVariableA(n, b, s) 0
#define ZeroMemory(p, s) memset((p), 0, (s))
#define CopyMemory(d, s, n) memcpy((d), (s), (n))
#define MoveMemory(d, s, n) memmove((d), (s), (n))
#define FillMemory(p, n, v) memset((p), (v), (n))
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define LOWORD(l) ((WORD)(((DWORD_PTR)(l)) & 0xFFFF))
#define HIWORD(l) ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xFFFF))
#define MAKELONG(a, b) ((LONG)(((WORD)(((DWORD_PTR)(a)) & 0xFFFF)) | ((DWORD)((WORD)(((DWORD_PTR)(b)) & 0xFFFF))) << 16))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(((DWORD_PTR)(a)) & 0xFF)) | ((WORD)((BYTE)(((DWORD_PTR)(b)) & 0xFF))) << 8))
#define MAKEFOURCC(ch0, ch1, ch2, ch3) ((DWORD)(BYTE)(ch0) | ((DWORD)(BYTE)(ch1) << 8) | ((DWORD)(BYTE)(ch2) << 16) | ((DWORD)(BYTE)(ch3) << 24))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#define UNREFERENCED_PARAMETER(P) (void)(P)

/* Additional Win32/MMSYSTEM/COM declarations used by Kabus 22 */
typedef void *HMIXER;
typedef void *HMIXEROBJ;
typedef void *HWAVEIN;
typedef void *HRSRC;
typedef void *HGDIOBJ;
typedef void *HPEN;
typedef void *HACCEL;
typedef void *HKEY;
typedef void *HDROP;
typedef void *HHOOK;
typedef void *HIMC;
typedef void *ATOM;
typedef DWORD LCID;
typedef DWORD ACCESS_MASK;
typedef DWORD REGSAM;
typedef void *LPUNKNOWN;
typedef void *IUnknown;
typedef unsigned int UINT_T;
typedef struct K22WinMixerControlDetails {
    DWORD cbStruct; DWORD dwControlID; DWORD cChannels;
    union { HWND hwndOwner; DWORD cMultipleItems; };
    DWORD cbDetails; LPVOID paDetails;
} MIXERCONTROLDETAILS, *LPMIXERCONTROLDETAILS;
typedef struct K22WinMixerControlDetailsUnsigned { DWORD dwValue; } MIXERCONTROLDETAILS_UNSIGNED;
typedef struct K22WinMixerControlDetailsBoolean { LONG fValue; } MIXERCONTROLDETAILS_BOOLEAN;
typedef struct K22WinMixerCapsA { WORD wMid; WORD wPid; UINT vDriverVersion; CHAR szPname[32]; DWORD fdwSupport; DWORD cDestinations; } MIXERCAPSA;
typedef struct K22WinMixerLineA { DWORD cbStruct; DWORD dwDestination; DWORD dwSource; DWORD dwLineID; DWORD fdwLine; DWORD_PTR dwUser; DWORD dwComponentType; DWORD cChannels; DWORD cConnections; DWORD cControls; CHAR szShortName[16]; CHAR szName[64]; DWORD dwType; DWORD dwDeviceID; WORD wMid; WORD wPid; UINT vDriverVersion; CHAR szPname[32]; } MIXERLINEA;
typedef struct K22WinMixerControlA { DWORD cbStruct; DWORD dwControlID; DWORD dwControlType; DWORD fdwControl; DWORD cMultipleItems; CHAR szShortName[16]; CHAR szName[64]; union { struct { LONG lMinimum; LONG lMaximum; }; struct { DWORD dwMinimum; DWORD dwMaximum; }; DWORD dwReserved[6]; } Bounds; union { DWORD cSteps; DWORD cbCustomData; DWORD dwReserved[6]; } Metrics; } MIXERCONTROLA;
typedef struct K22WinMixerLineControlsA { DWORD cbStruct; DWORD dwLineID; union { DWORD dwControlID; DWORD dwControlType; }; DWORD cControls; DWORD cbmxctrl; MIXERCONTROLA *pamxctrl; } MIXERLINECONTROLSA;
typedef struct K22WinMemoryStatus { DWORD dwLength; DWORD dwMemoryLoad; size_t dwTotalPhys; size_t dwAvailPhys; size_t dwTotalPageFile; size_t dwAvailPageFile; size_t dwTotalVirtual; size_t dwAvailVirtual; } MEMORYSTATUS;
typedef struct K22WinGuidStr { char s[64]; } K22WinGuidStr;
typedef struct K22WinTimeCaps { UINT wPeriodMin; UINT wPeriodMax; } TIMECAPS;
struct hostent { char *h_name; char **h_aliases; short h_addrtype; short h_length; char **h_addr_list; };
typedef struct hostent HOSTENT;
typedef struct K22WinTimeVal { long tv_sec; long tv_usec; } TIMEVAL;
typedef struct K22WinJoyInfoEx { DWORD dwSize; DWORD dwFlags; DWORD dwXpos; DWORD dwYpos; DWORD dwZpos; DWORD dwRpos; DWORD dwUpos; DWORD dwVpos; DWORD dwButtons; DWORD dwButtonNumber; DWORD dwPOV; DWORD dwReserved1; DWORD dwReserved2; } JOYINFOEX;
typedef struct K22WinJoyCapsA { WORD wMid; WORD wPid; CHAR szPname[32]; UINT wXmin, wXmax, wYmin, wYmax, wZmin, wZmax, wNumButtons, wPeriodMin, wPeriodMax, wRmin, wRmax, wUmin, wUmax, wVmin, wVmax, wCaps, wMaxAxes, wNumAxes, wMaxButtons; CHAR szRegKey[32]; CHAR szOEMVxD[260]; } JOYCAPSA;
typedef struct K22WinWindowPlacement { UINT length; UINT flags; UINT showCmd; POINT ptMinPosition; POINT ptMaxPosition; RECT rcNormalPosition; } WINDOWPLACEMENT;
typedef struct K22WinPaintStruct { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore; BOOL fIncUpdate; BYTE rgbReserved[32]; } PAINTSTRUCT;
typedef struct K22WinBitmap { LONG bmType; LONG bmWidth; LONG bmHeight; LONG bmWidthBytes; WORD bmPlanes; WORD bmBitsPixel; LPVOID bmBits; } BITMAP;
typedef struct K22WinLogFontA { LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight; BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet, lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily; CHAR lfFaceName[32]; } LOGFONTA;
typedef struct K22WinTextMetricA { LONG tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth, tmMaxCharWidth, tmWeight, tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY; BYTE tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar, tmItalic, tmUnderlined, tmStruckOut, tmPitchAndFamily, tmCharSet; } TEXTMETRICA;
typedef struct K22WinOsVersionInfoA { DWORD dwOSVersionInfoSize; DWORD dwMajorVersion; DWORD dwMinorVersion; DWORD dwBuildNumber; DWORD dwPlatformId; CHAR szCSDVersion[128]; } OSVERSIONINFOA;
typedef struct K22WinProcessInfo { HANDLE hProcess; HANDLE hThread; DWORD dwProcessId; DWORD dwThreadId; } PROCESS_INFORMATION;
typedef struct K22WinStartupInfoA { DWORD cb; LPSTR lpReserved; LPSTR lpDesktop; LPSTR lpTitle; DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags; WORD wShowWindow, cbReserved2; LPBYTE lpReserved2; HANDLE hStdInput, hStdOutput, hStdError; } STARTUPINFOA;
typedef struct K22WinWaveHdr { LPSTR lpData; DWORD dwBufferLength; DWORD dwBytesRecorded; DWORD_PTR dwUser; DWORD dwFlags; DWORD dwLoops; struct K22WinWaveHdr *lpNext; DWORD_PTR reserved; } WAVEHDR;
typedef struct K22WinWaveOutCapsA { WORD wMid, wPid; UINT vDriverVersion; CHAR szPname[32]; DWORD dwFormats; WORD wChannels, wReserved1; DWORD dwSupport; } WAVEOUTCAPSA;
typedef struct K22WinMMTime { UINT wType; union { DWORD ms; DWORD sample; DWORD cb; DWORD ticks; } u; } MMTIME;
typedef struct K22WinWaveInCapsA { WORD wMid, wPid; UINT vDriverVersion; CHAR szPname[32]; DWORD dwFormats; WORD wChannels, wReserved1; } WAVEINCAPSA;
typedef struct K22WinDisplayDeviceA { DWORD cb; CHAR DeviceName[32]; CHAR DeviceString[128]; DWORD StateFlags; CHAR DeviceID[128]; CHAR DeviceKey[128]; } DISPLAY_DEVICEA;
typedef struct K22WinDevModeA { CHAR dmDeviceName[32]; WORD dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra; DWORD dmFields; short dmOrientation, dmPaperSize, dmPaperLength, dmPaperWidth, dmScale, dmCopies, dmDefaultSource, dmPrintQuality, dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate; CHAR dmFormName[32]; WORD dmLogPixels; DWORD dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency; } DEVMODEA;
typedef struct K22WinFindDataW { DWORD dwFileAttributes; DWORD ftCreationTime[2], ftLastAccessTime[2], ftLastWriteTime[2]; DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1; WCHAR cFileName[MAX_PATH], cAlternateFileName[14]; } WIN32_FIND_DATAW;
typedef struct K22WinByHandleFileInfo { DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD dwVolumeSerialNumber, nFileSizeHigh, nFileSizeLow, nNumberOfLinks, nFileIndexHigh, nFileIndexLow; } BY_HANDLE_FILE_INFO;
struct _finddata_t { DWORD attrib; long time_create, time_access, time_write; unsigned long size; char name[260]; };
typedef struct _finddata_t _finddata_t;
typedef struct K22WinSystemInfo { DWORD dwOemId, dwPageSize; LPVOID lpMinimumApplicationAddress, lpMaximumApplicationAddress; DWORD_PTR dwActiveProcessorMask; DWORD dwNumberOfProcessors, dwProcessorType, dwAllocationGranularity; WORD wProcessorLevel, wProcessorRevision; } SYSTEM_INFO;
typedef struct K22WinBrowseInfoA { HWND hwndOwner; void *pidlRoot; LPSTR pszDisplayName; LPCSTR lpszTitle; UINT ulFlags; void *lpfn; LPARAM lParam; int iImage; } BROWSEINFOA;
typedef struct K22WinOpenFileNameA { DWORD lStructSize; HWND hwndOwner; HINSTANCE hInstance; LPCSTR lpstrFilter; LPSTR lpstrCustomFilter; DWORD nMaxCustFilter, nFilterIndex; LPSTR lpstrFile; DWORD nMaxFile; LPSTR lpstrFileTitle; DWORD nMaxFileTitle; LPCSTR lpstrInitialDir, lpstrTitle; DWORD Flags; WORD nFileOffset, nFileExtension; LPCSTR lpstrDefExt; LPARAM lCustData; void *lpfnHook; LPCSTR lpTemplateName; } OPENFILENAMEA;
typedef struct K22WinPixelFormatDesc { WORD nSize, nVersion; DWORD dwFlags; BYTE iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift, cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits, cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved; DWORD dwLayerMask, dwVisibleMask, dwDamageMask; } PIXELFORMATDESCRIPTOR;

extern BOOL ClipCursor(const RECT *);
extern BOOL GetClipCursor(LPRECT);
extern MMRESULT mixerOpen(HMIXER *, UINT, DWORD_PTR, DWORD_PTR, DWORD);
extern MMRESULT mixerClose(HMIXER);
extern MMRESULT mixerGetNumDevs(void);
extern MMRESULT mixerGetDevCapsA(UINT_PTR, MIXERCAPSA *, UINT);
extern MMRESULT mixerGetLineInfoA(HMIXEROBJ, MIXERLINEA *, DWORD);
extern MMRESULT mixerGetLineControlsA(HMIXEROBJ, MIXERLINECONTROLSA *, DWORD);
extern MMRESULT mixerGetControlDetailsA(HMIXEROBJ, LPMIXERCONTROLDETAILS, DWORD);
extern MMRESULT mixerSetControlDetails(HMIXEROBJ, LPMIXERCONTROLDETAILS, DWORD);
extern MMRESULT timeGetDevCaps(TIMECAPS *, UINT);
extern MMRESULT joyGetPosEx(UINT, JOYINFOEX *);
extern MMRESULT joyGetDevCapsA(UINT_PTR, JOYCAPSA *, UINT);
extern UINT joyGetNumDevs(void);
extern void GlobalMemoryStatus(MEMORYSTATUS *);
extern BOOL GetVersionExA(OSVERSIONINFOA *);
extern void GetSystemInfo(SYSTEM_INFO *);
extern HRESULT CoInitialize(LPVOID);
extern HRESULT CoInitializeEx(LPVOID, DWORD);
extern void CoUninitialize(void);
extern HRESULT CoCreateInstance(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
extern HRESULT CoTaskMemFree(LPVOID);
extern int StringFromGUID2(REFGUID, LPWSTR, int);
extern LONG RegOpenKeyExA(HKEY, LPCSTR, DWORD, REGSAM, HKEY *);
extern LONG RegQueryValueExA(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
extern LONG RegSetValueExA(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD);
extern LONG RegCreateKeyExA(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, HKEY *, LPDWORD);
extern LONG RegCloseKey(HKEY);
extern LONG RegDeleteValueA(HKEY, LPCSTR);
extern LONG RegDeleteKeyA(HKEY, LPCSTR);
extern LONG RegEnumKeyExA(HKEY, DWORD, LPSTR, LPDWORD, LPDWORD, LPSTR, LPDWORD, LPFILETIME);
extern LONG RegEnumValueA(HKEY, DWORD, LPSTR, LPDWORD, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
extern BOOL GetFileInformationByHandle(HANDLE, BY_HANDLE_FILE_INFO *);
extern BOOL FlushFileBuffers(HANDLE);
extern BOOL SetEndOfFile(HANDLE);
extern BOOL SetFileAttributesA(LPCSTR, DWORD);
extern BOOL RemoveDirectoryA(LPCSTR);
extern DWORD GetTempPathA(DWORD, LPSTR);
extern UINT GetTempFileNameA(LPCSTR, LPCSTR, UINT, LPSTR);
extern DWORD GetFullPathNameA(LPCSTR, DWORD, LPSTR, LPSTR *);
extern DWORD GetLogicalDrives(void);
extern UINT GetDriveTypeA(LPCSTR);
extern BOOL GetDiskFreeSpaceA(LPCSTR, LPDWORD, LPDWORD, LPDWORD, LPDWORD);
extern BOOL GetDiskFreeSpaceExA(LPCSTR, PULARGE_INTEGER, PULARGE_INTEGER, PULARGE_INTEGER);
extern DWORD GetVolumeInformationA(LPCSTR, LPSTR, DWORD, LPDWORD, LPDWORD, LPDWORD, LPSTR, DWORD);
extern BOOL CreateProcessA(LPCSTR, LPSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCSTR, STARTUPINFOA *, PROCESS_INFORMATION *);
extern BOOL TerminateProcess(HANDLE, UINT);
extern BOOL GetExitCodeProcess(HANDLE, LPDWORD);
extern HANDLE GetCurrentProcess(void);
extern HANDLE GetCurrentThread(void);
extern BOOL SetThreadPriority(HANDLE, int);
extern int GetThreadPriority(HANDLE);
extern BOOL SetPriorityClass(HANDLE, DWORD);
extern BOOL TerminateThread(HANDLE, DWORD);
extern DWORD ResumeThread(HANDLE);
extern DWORD SuspendThread(HANDLE);
extern DWORD WaitForMultipleObjects(DWORD, const HANDLE *, BOOL, DWORD);
extern HANDLE OpenEventA(DWORD, BOOL, LPCSTR);
extern HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
extern BOOL ReleaseMutex(HANDLE);
extern int listen(SOCKET, int);
extern SOCKET accept(SOCKET, SOCKADDR *, int *);
extern int shutdown(SOCKET, int);
extern int getsockname(SOCKET, SOCKADDR *, int *);
extern int getpeername(SOCKET, SOCKADDR *, int *);
extern HOSTENT *gethostbyname(const char *);
extern int __WSAFDIsSet(SOCKET, fd_set *);
extern void *FindResourceA(HMODULE, LPCSTR, LPCSTR);
extern HGLOBAL LoadResource(HMODULE, HRSRC);
extern LPVOID LockResource(HGLOBAL);
extern DWORD SizeofResource(HMODULE, HRSRC);
extern HICON LoadIconA(HINSTANCE, LPCSTR);
extern HCURSOR LoadCursorA(HINSTANCE, LPCSTR);
extern HCURSOR SetCursor(HCURSOR);
extern HBRUSH GetStockObject(int);
extern ATOM RegisterClassA(const WNDCLASSA *);
extern ATOM RegisterClassExA(const WNDCLASSEXA *);
extern BOOL UnregisterClassA(LPCSTR, HINSTANCE);
extern BOOL SetWindowPos(HWND, HWND, int, int, int, int, UINT);
extern BOOL BringWindowToTop(HWND);
extern BOOL EnableWindow(HWND, BOOL);
extern BOOL InvalidateRect(HWND, const RECT *, BOOL);
extern BOOL ValidateRect(HWND, const RECT *);
extern HDC BeginPaint(HWND, PAINTSTRUCT *);
extern BOOL EndPaint(HWND, const PAINTSTRUCT *);
extern BOOL RedrawWindow(HWND, const RECT *, HRGN, UINT);
extern BOOL SetRect(LPRECT, int, int, int, int);
extern BOOL SetRectEmpty(LPRECT);
extern BOOL IsRectEmpty(const RECT *);
extern BOOL CopyRect(LPRECT, const RECT *);
extern BOOL PtInRect(const RECT *, POINT);
extern BOOL OffsetRect(LPRECT, int, int);
extern BOOL InflateRect(LPRECT, int, int);
extern BOOL IntersectRect(LPRECT, const RECT *, const RECT *);
extern BOOL UnionRect(LPRECT, const RECT *, const RECT *);
extern short GetKeyState(int);
extern BOOL GetKeyboardState(BYTE *);
extern UINT MapVirtualKeyA(UINT, UINT);
extern int ToAscii(UINT, UINT, const BYTE *, LPWORD, UINT);
extern BOOL SystemParametersInfoA(UINT, UINT, PVOID, UINT);
extern BOOL EnumDisplaySettingsA(LPCSTR, DWORD, DEVMODEA *);
extern LONG ChangeDisplaySettingsA(DEVMODEA *, DWORD);
extern BOOL EnumDisplayDevicesA(LPCSTR, DWORD, DISPLAY_DEVICEA *, DWORD);
extern BOOL ReleaseCapture(void);
extern HWND SetCapture(HWND);
extern HWND GetCapture(void);
extern UINT_PTR SetTimer(HWND, UINT_PTR, UINT, void *);
extern BOOL KillTimer(HWND, UINT_PTR);
extern BOOL PostMessageA(HWND, UINT, WPARAM, LPARAM);
extern LRESULT SendMessageA(HWND, UINT, WPARAM, LPARAM);
extern BOOL WaitMessage(void);
extern BOOL GetMessageA(LPMSG, HWND, UINT, UINT);
extern LRESULT CallWindowProcA(WNDPROC, HWND, UINT, WPARAM, LPARAM);
extern LONG_PTR GetWindowLongPtrA(HWND, int);
extern LONG_PTR SetWindowLongPtrA(HWND, int, LONG_PTR);
extern BOOL AdjustWindowRectEx(LPRECT, DWORD, BOOL, DWORD);
extern HWND FindWindowA(LPCSTR, LPCSTR);
extern DWORD GetWindowThreadProcessId(HWND, LPDWORD);
extern BOOL OpenClipboard(HWND);
extern BOOL CloseClipboard(void);
extern BOOL EmptyClipboard(void);
extern HANDLE GetClipboardData(UINT);
extern HANDLE SetClipboardData(UINT, HANDLE);
extern intptr_t _findfirst(const char *, _finddata_t *);
extern int _findnext(intptr_t, _finddata_t *);
extern int _findclose(intptr_t);
extern int _filelength(int);
extern long _tell(int);
extern int _eof(int);
extern int _rmdir(const char *);
extern int _chmod(const char *, int);
extern int _stat(const char *, struct stat *);
extern int _fstat(int, struct stat *);
extern char *_fullpath(char *, const char *, size_t);
extern int _snprintf(char *, size_t, const char *, ...);
extern int _vsnprintf(char *, size_t, const char *, va_list);
extern BOOL VirtualProtect(LPVOID, size_t, DWORD, LPDWORD);
extern BOOL IsBadReadPtr(const VOID *, size_t);
extern BOOL IsBadWritePtr(LPVOID, size_t);
extern HANDLE HeapCreate(DWORD, size_t, size_t);
extern BOOL HeapDestroy(HANDLE);
extern LPVOID HeapAlloc(HANDLE, DWORD, size_t);
extern BOOL HeapFree(HANDLE, DWORD, LPVOID);
extern HANDLE GetProcessHeap(void);
extern DWORD GetWindowTextA(HWND, LPSTR, int);
extern int GetWindowTextLengthA(HWND);
extern BOOL IsDialogMessageA(HWND, LPMSG);
extern BOOL GetOpenFileNameA(OPENFILENAMEA *);
extern BOOL GetSaveFileNameA(OPENFILENAMEA *);
extern BOOL DeleteObject(HGDIOBJ);
extern HGDIOBJ SelectObject(HDC, HGDIOBJ);
extern HDC CreateCompatibleDC(HDC);
extern BOOL DeleteDC(HDC);
extern HBITMAP CreateDIBSection(HDC, const BITMAPINFO *, UINT, void **, HANDLE, DWORD);
extern BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
extern BOOL StretchBlt(HDC, int, int, int, int, HDC, int, int, int, int, DWORD);
extern int SetDIBitsToDevice(HDC, int, int, DWORD, DWORD, int, int, UINT, UINT, const VOID *, const BITMAPINFO *, UINT);
extern int StretchDIBits(HDC, int, int, int, int, int, int, int, int, const VOID *, const BITMAPINFO *, UINT, DWORD);
extern int GetObjectA(HGDIOBJ, int, LPVOID);
extern HFONT CreateFontIndirectA(const LOGFONTA *);
extern BOOL GetTextMetricsA(HDC, TEXTMETRICA *);
extern BOOL TextOutA(HDC, int, int, LPCSTR, int);
extern COLORREF SetTextColor(HDC, COLORREF);
extern COLORREF SetBkColor(HDC, COLORREF);
extern int SetBkMode(HDC, int);
extern BOOL GetTextExtentPoint32A(HDC, LPCSTR, int, LPSIZE);
extern BOOL CreateCaret(HWND, HBITMAP, int, int);
extern BOOL ShowCaret(HWND);
extern BOOL HideCaret(HWND);
extern BOOL DestroyCaret(void);
extern BOOL SetCaretPos(int, int);
extern UINT mciSendStringA(LPCSTR, LPSTR, UINT, HWND);
extern DWORD mciGetErrorStringA(DWORD, LPSTR, UINT);
extern MMRESULT waveOutOpen(HWAVEOUT *, UINT, LPWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
extern MMRESULT waveOutClose(HWAVEOUT);
extern MMRESULT waveOutPrepareHeader(HWAVEOUT, WAVEHDR *, UINT);
extern MMRESULT waveOutUnprepareHeader(HWAVEOUT, WAVEHDR *, UINT);
extern MMRESULT waveOutWrite(HWAVEOUT, WAVEHDR *, UINT);
extern MMRESULT waveOutReset(HWAVEOUT);
extern MMRESULT waveOutPause(HWAVEOUT);
extern MMRESULT waveOutRestart(HWAVEOUT);
extern MMRESULT waveOutGetPosition(HWAVEOUT, MMTIME *, UINT);
extern MMRESULT waveOutGetVolume(HWAVEOUT, LPDWORD);
extern MMRESULT waveOutSetVolume(HWAVEOUT, DWORD);
extern UINT waveOutGetNumDevs(void);
extern MMRESULT waveOutGetDevCapsA(UINT_PTR, WAVEOUTCAPSA *, UINT);
extern HMMIO mmioOpenA(LPSTR, MMIOINFO *, DWORD);
extern MMRESULT mmioClose(HMMIO, UINT);
extern LONG mmioRead(HMMIO, char *, LONG);
extern LONG mmioSeek(HMMIO, LONG, int);
extern MMRESULT mmioDescend(HMMIO, MMCKINFO *, const MMCKINFO *, UINT);
extern MMRESULT mmioAscend(HMMIO, MMCKINFO *, UINT);
extern BOOL ShellExecuteA(HWND, LPCSTR, LPCSTR, LPCSTR, LPCSTR, int);
extern int ShowWindowAsync(HWND, int);
extern char *_itoa(int, char *, int);
extern char *_ultoa(unsigned long, char *, int);
extern long _filelengthi64(int);
extern void _splitpath(const char *, char *, char *, char *, char *);
extern void _makepath(char *, const char *, const char *, const char *, const char *);
#ifndef _STDARG_INCLUDED
#include <stdarg.h>
#endif



typedef size_t SIZE_T;
typedef intptr_t (*FARPROC)(void);
typedef UINT MCIDEVICEID;
typedef DWORD MCIERROR;
#define S_OK ((HRESULT)0L)
#define E_FAIL ((HRESULT)0x80004005L)
#define CLSCTX_INPROC_SERVER 1
#define MMSYSERR_NOERROR 0
#define MCI_WAIT 0x00000002L
#define MCI_OPEN 0x0803
#define MCI_CLOSE 0x0804
#define MCI_STOP 0x0808
#define MCI_FORMAT_TMSF 10
#define PM_NOREMOVE 0
#define PS_SOLID 0
#define FW_NORMAL 400
#define WHITE_BRUSH 0
#define TRANSPARENT 1
#define DIB_RGB_COLORS 0
#define COLORONCOLOR 3
#define COLOR_BTNFACE 15
#define COLOR_WINDOWTEXT 8
#define SRCCOPY 0x00CC0020U
#define GWL_ID (-12)
#define HORZRES 8
#define VERTRES 10
#define LOGPIXELSY 90
#define SM_MOUSEPRESENT 19
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define WM_CREATE 0x0001
#define WM_MOVE 0x0003
#define WM_ENABLE 0x000A
#define WM_PAINT 0x000F
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_NCLBUTTONUP 0x00A2
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_COMMAND 0x0111
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
typedef struct K22WinCreateStructA { LPVOID lpCreateParams; HINSTANCE hInstance; HMENU hMenu; HWND hwndParent; int cy, cx, y, x; LONG style; LPCSTR lpszName, lpszClass; DWORD dwExStyle; } CREATESTRUCTA;
typedef struct K22WinWindowInfo { DWORD cbSize; RECT rcWindow, rcClient; DWORD dwStyle, dwExStyle, dwWindowStatus; UINT cxWindowBorders, cyWindowBorders; ATOM atomWindowType; WORD wCreatorVersion; } WINDOWINFO;
typedef struct K22WinMciStatusParms { DWORD_PTR dwCallback; DWORD_PTR dwReturn; DWORD dwItem; DWORD dwTrack; } MCI_STATUS_PARMS;
typedef struct K22WinMciSetParms { DWORD_PTR dwCallback; DWORD dwTimeFormat; DWORD dwAudio; } MCI_SET_PARMS;
extern HDC CreateDCA(LPCSTR, LPCSTR, LPCSTR, const DEVMODEA *);
extern HPEN CreatePen(int, int, COLORREF);
extern HBRUSH CreateSolidBrush(COLORREF);
extern int FillRect(HDC, const RECT *, HBRUSH);
extern int GetMapMode(HDC);
extern HMENU GetMenu(HWND);
extern BOOL SetMenu(HWND, HMENU);
extern HWND GetParent(HWND);
extern DWORD GetSysColor(int);
extern UINT GetSystemDirectoryA(LPSTR, UINT);
extern BOOL GetTextExtentPointA(HDC, LPCSTR, int, LPSIZE);
extern BOOL GetUserNameA(LPSTR, LPDWORD);
extern HDC GetWindowDC(HWND);
extern BOOL GetWindowInfo(HWND, WINDOWINFO *);
extern HGLOBAL GlobalHandle(LPCVOID);
extern BOOL LineTo(HDC, int, int);
extern BOOL MessageBeep(UINT);
extern BOOL MoveToEx(HDC, int, int, LPPOINT);
extern int MulDiv(int, int, int);
extern MCIERROR mciSendCommandA(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR);
extern BOOL SetStretchBltMode(HDC, int);
extern int SetMapMode(HDC, int);
extern BOOL SetViewportOrgEx(HDC, int, int, LPPOINT);
extern BOOL SetWindowOrgEx(HDC, int, int, LPPOINT);
extern BOOL SetBkMode_dummy(void);
extern DWORD GetTempFileNameA_dummy(void);
extern BOOL SetFileTime(HANDLE, const FILETIME *, const FILETIME *, const FILETIME *);
extern BOOL PeekMessageW(LPMSG, HWND, UINT, UINT, UINT);
extern UINT timeKillEvent(UINT);
extern UINT timeSetEvent(UINT, UINT, void *, DWORD_PTR, UINT);
extern DWORD_PTR SetTimer_dummy(void);
extern int DrawTextA(HDC, LPCSTR, int, LPRECT, UINT);
extern BOOL Rectangle(HDC, int, int, int, int);
extern BOOL Ellipse(HDC, int, int, int, int);
extern int GetClipBox(HDC, LPRECT);
extern BOOL SetWindowPlacement(HWND, const WINDOWPLACEMENT *);
extern BOOL GetWindowPlacement(HWND, WINDOWPLACEMENT *);
extern BOOL FlashWindow(HWND, BOOL);
extern BOOL DrawMenuBar(HWND);
extern BOOL EnableMenuItem(HMENU, UINT, UINT);
extern BOOL TrackPopupMenu(HMENU, UINT, int, int, int, HWND, const RECT *);
extern HMENU CreatePopupMenu(void);
extern BOOL DestroyMenu(HMENU);
extern BOOL AppendMenuA(HMENU, UINT, UINT_PTR, LPCSTR);
extern LONG SetClassLongA(HWND, int, LONG);
extern DWORD GetClassLongA(HWND, int);
extern BOOL ValidateRgn(HWND, HRGN);
extern BOOL IsWindowEnabled(HWND);
extern BOOL IsZoomed(HWND);
extern HWND GetDesktopWindow(void);
extern HWND GetFocus(void);
extern int ReleaseCapture_dummy(void);
extern void PostMessageW_dummy(void);


#define E_POINTER ((HRESULT)0x80004003L)
#define E_NOINTERFACE ((HRESULT)0x80004002L)
#define S_FALSE ((HRESULT)1L)
#define MCI_SET 0x080D
#define MIXER_GETLINEINFOF_DESTINATION 0x00000000L
#define MIXER_GETLINEINFOF_SOURCE 0x00000001L
#define MIXERLINE_COMPONENTTYPE_DST_SPEAKERS 4
#define MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER 0x1004
#define MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC 0x1005
#define MIXERLINE_COMPONENTTYPE_SRC_AUXILIARY 0x1009
#define MIXERLINE_COMPONENTTYPE_SRC_WAVEOUT 0x1008
#define MIXERLINE_COMPONENTTYPE_SRC_LINE 0x1002
#define MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE 0x1003
#define MIXERCONTROL_CONTROLTYPE_VOLUME 0x50030001U
#define MIXERCONTROL_CONTROLTYPE_MUTE 0x20010002U
#define MIXER_GETLINECONTROLSF_ONEBYTYPE 2
#define MIXER_GETCONTROLDETAILSF_VALUE 0
#define MIXER_SETCONTROLDETAILSF_VALUE 0
#define MB_ICONHAND 0x10
#define MB_ICONASTERISK 0x40
#define MB_ICONWARNING 0x30
#define MB_ICONINFORMATION 0x40
#define MB_YESNO 0x04
#define IDYES 6
#define IDNO 7
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MOUSEWHEEL 0x020A
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDBLCLK 0x0206
#define WM_MBUTTONDBLCLK 0x0209
#define WM_KEYDOWN_DUMMY 0
#define WM_HOTKEY 0x0312
#define MB_OKCANCEL 0x00000001L
#define MB_ICONEXCLAMATION 0x00000030L
#define MIXER_OBJECTF_HMIXER 0x80000000UL
#define _fileno fileno
typedef HMIXER *LPHMIXER;
typedef MIXERCAPSA *LPMIXERCAPSA;
typedef MIXERLINEA *LPMIXERLINEA;
typedef MIXERCONTROLA *LPMIXERCONTROLA;
typedef MIXERLINECONTROLSA *LPMIXERLINECONTROLSA;
extern MMRESULT mixerGetID(HMIXEROBJ, UINT *, DWORD);
extern void ExitProcess(UINT);
extern BOOL UnrealizeObject(HGDIOBJ);
extern BOOL SetBrushOrgEx(HDC, int, int, LPPOINT);

#endif /* _WIN32 */
#endif /* K22_TYPES_WIN32_COMPAT_H */
