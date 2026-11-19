#ifndef ALUOS_H
#define ALUOS_H

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif

#ifdef __cplusplus
extern "C" {
#endif
    void* memset(void* dest, int c, unsigned long long count);
    void* memcpy(void* dest, const void* src, unsigned long long count);
    extern int _fltused;
#ifdef __cplusplus
}
#endif

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;
typedef u16                CHAR16;
typedef u64                UINTN;
typedef u64                EFI_STATUS;
typedef void* EFI_HANDLE;

#define EFI_SUCCESS 0
#define EFIAPI 

#define SCAN_UP        0x01
#define SCAN_DOWN      0x02
#define SCAN_RIGHT     0x03
#define SCAN_LEFT      0x04
#define SCAN_HOME      0x05
#define SCAN_END       0x06
#define SCAN_DELETE    0x08
#define SCAN_PAGE_UP   0x09
#define SCAN_PAGE_DOWN 0x0A
#define SCAN_F2        0x0C

typedef struct { u32 D1; u16 D2; u16 D3; u8 D4[8]; } EFI_GUID;
typedef struct { u32 Version; u32 HorizontalResolution; u32 VerticalResolution; u32 PixelFormat; u32 PixelInformation[4]; u32 PixelsPerScanLine; } EFI_GOP_MODE_INFO;
typedef struct { u32 MaxMode; u32 Mode; EFI_GOP_MODE_INFO *Info; UINTN SizeOfInfo; u64 FrameBufferBase; UINTN FrameBufferSize; } EFI_GOP_MODE;
typedef struct { EFI_STATUS(EFIAPI *QueryMode)(void*, u32, UINTN*, EFI_GOP_MODE_INFO**); EFI_STATUS(EFIAPI *SetMode)(void*, u32); void* B; EFI_GOP_MODE *Mode; } EFI_GOP;

typedef struct { u16 ScanCode; CHAR16 UnicodeChar; } EFI_INPUT_KEY;
typedef struct { EFI_INPUT_KEY Key; struct { u32 KeyToggleState; u32 KeyShiftState; } KeyState; } EFI_KEY_DATA;
typedef struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL { EFI_STATUS (EFIAPI *Reset)(void*, u8); EFI_STATUS (EFIAPI *ReadKeyStrokeEx)(void*, EFI_KEY_DATA*); void *WaitForKeyEx; EFI_STATUS (EFIAPI *SetState)(void*, u32*); EFI_STATUS (EFIAPI *RegisterKeyNotify)(void*, EFI_KEY_DATA*, EFI_STATUS(EFIAPI*)(EFI_KEY_DATA*), void**); EFI_STATUS (EFIAPI *UnregisterKeyNotify)(void*, void*); } EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL;

typedef struct { int RelativeMovementX; int RelativeMovementY; int RelativeMovementZ; u8 LeftButton; u8 RightButton; } EFI_SIMPLE_POINTER_STATE;
typedef struct { EFI_STATUS(EFIAPI *Reset)(void*, u8); EFI_STATUS(EFIAPI *GetState)(void*, EFI_SIMPLE_POINTER_STATE*); void* WaitForInput; struct { u64 ResolutionX; u64 ResolutionY; u64 ResolutionZ; u8 LeftButton; u8 RightButton; } *Mode; } EFI_SIMPLE_POINTER_PROTOCOL;

typedef struct { u64 AbsoluteMinX; u64 AbsoluteMinY; u64 AbsoluteMinZ; u64 AbsoluteMaxX; u64 AbsoluteMaxY; u64 AbsoluteMaxZ; u32 Attributes; } EFI_ABSOLUTE_POINTER_MODE;
typedef struct { u64 CurrentX; u64 CurrentY; u64 CurrentZ; u32 ActiveButtons; } EFI_ABSOLUTE_POINTER_STATE;
typedef struct EFI_ABSOLUTE_POINTER_PROTOCOL {
    EFI_STATUS(EFIAPI *Reset)(struct EFI_ABSOLUTE_POINTER_PROTOCOL*, u8);
    EFI_STATUS(EFIAPI *GetState)(struct EFI_ABSOLUTE_POINTER_PROTOCOL*, EFI_ABSOLUTE_POINTER_STATE*);
    void* WaitForInput;
    EFI_ABSOLUTE_POINTER_MODE* Mode;
} EFI_ABSOLUTE_POINTER_PROTOCOL;

#define EFI_FILE_MODE_READ   0x0000000000000001ULL
#define EFI_FILE_MODE_WRITE  0x0000000000000002ULL
#define EFI_FILE_MODE_CREATE 0x8000000000000000ULL
#define EFI_FILE_DIRECTORY   0x0000000000000010ULL

typedef struct EFI_FILE_PROTOCOL {
    u64 Revision;
    EFI_STATUS (EFIAPI *Open)(struct EFI_FILE_PROTOCOL*, struct EFI_FILE_PROTOCOL**, CHAR16*, u64, u64);
    EFI_STATUS (EFIAPI *Close)(struct EFI_FILE_PROTOCOL*);
    EFI_STATUS (EFIAPI *Delete)(struct EFI_FILE_PROTOCOL*);
    EFI_STATUS (EFIAPI *Read)(struct EFI_FILE_PROTOCOL*, UINTN*, void*);
    EFI_STATUS (EFIAPI *Write)(struct EFI_FILE_PROTOCOL*, UINTN*, void*);
    EFI_STATUS (EFIAPI *GetPosition)(struct EFI_FILE_PROTOCOL*, u64*);
    EFI_STATUS (EFIAPI *SetPosition)(struct EFI_FILE_PROTOCOL*, u64);
    EFI_STATUS (EFIAPI *GetInfo)(struct EFI_FILE_PROTOCOL*, EFI_GUID*, UINTN*, void*);
    EFI_STATUS (EFIAPI *SetInfo)(struct EFI_FILE_PROTOCOL*, EFI_GUID*, UINTN*, void*);
    EFI_STATUS (EFIAPI *Flush)(struct EFI_FILE_PROTOCOL*);
} EFI_FILE_PROTOCOL;
typedef struct { u64 Revision; EFI_STATUS (EFIAPI *OpenVolume)(void*, EFI_FILE_PROTOCOL**); } EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;

typedef struct { u16 Year; u8 Month; u8 Day; u8 Hour; u8 Minute; u8 Second; u8 Pad1; u32 Nanosecond; u16 TimeZone; u8 Daylight; u8 Pad2; } EFI_TIME;
typedef struct { u64 Size; u64 FileSize; u64 PhysicalSize; EFI_TIME CreateTime; EFI_TIME LastAccessTime; EFI_TIME ModificationTime; u64 Attribute; CHAR16 FileName[1]; } EFI_FILE_INFO;

typedef struct { 
    char _hdr[24]; EFI_STATUS (EFIAPI *GetTime)(EFI_TIME *Time, void *Capabilities);
    void *SetTime, *GetWakeupTime, *SetWakeupTime, *SetVirtualAddressMap, *ConvertPointer, *GetVariable, *GetNextVariableName, *SetVariable, *GetNextHighMonotonicCount;
    void (EFIAPI *ResetSystem)(UINTN ResetType, EFI_STATUS ResetStatus, UINTN DataSize, void *ResetData);
} EFI_RT;

// UEFI 스펙 순서 그대로 (예전 버전은 Stall/SetWatchdogTimer 위치가 2칸씩 밀려 있었음)
typedef struct {
    char _h[24];
    void *RaiseTPL, *RestoreTPL, *AllocatePages, *FreePages;
    EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN*, void*, UINTN*, UINTN*, u32*);
    EFI_STATUS (EFIAPI *AllocatePool)(UINTN PoolType, UINTN Size, void **Buffer);
    EFI_STATUS (EFIAPI *FreePool)(void *Buffer);
    void *CreateEvent, *SetTimer, *WaitForEvent, *SignalEvent, *CloseEvent, *CheckEvent;
    void *InstallProtocolInterface, *ReinstallProtocolInterface, *UninstallProtocolInterface;
    EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE Handle, EFI_GUID* Protocol, void** Interface);
    void *Reserved, *RegisterProtocolNotify, *LocateHandle, *LocateDevicePath, *InstallConfigurationTable;
    void *LoadImage, *StartImage, *Exit, *UnloadImage;
    EFI_STATUS (EFIAPI *ExitBootServices)(EFI_HANDLE, UINTN);
    void *GetNextMonotonicCount;
    EFI_STATUS (EFIAPI *Stall)(UINTN);
    EFI_STATUS (EFIAPI *SetWatchdogTimer)(UINTN Timeout, u64 WatchdogCode, UINTN DataSize, CHAR16 *WatchdogData);
    EFI_STATUS (EFIAPI *ConnectController)(EFI_HANDLE Controller, EFI_HANDLE* DriverImage, void* RemainingDevicePath, u8 Recursive);
    void *DisconnectController, *OpenProtocol, *CloseProtocol, *OpenProtocolInformation, *ProtocolsPerHandle;
    EFI_STATUS (EFIAPI *LocateHandleBuffer)(UINTN SearchType, EFI_GUID* Protocol, void* SearchKey, UINTN* NoHandles, EFI_HANDLE** Buffer);
    EFI_STATUS (EFIAPI *LocateProtocol)(EFI_GUID*, void*, void**);
} EFI_BS;

typedef struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL { EFI_STATUS (EFIAPI *Reset)(void*, u8); EFI_STATUS (EFIAPI *ReadKeyStroke)(void*, EFI_INPUT_KEY*); void* WaitForKey; } EFI_SIMPLE_TEXT_INPUT_PROTOCOL;

typedef struct {
    char _hdr[24]; void* V1; u32 R1, P1; EFI_HANDLE ConsoleInHandle; EFI_SIMPLE_TEXT_INPUT_PROTOCOL *ConIn; void *H2;
    struct { void* R; EFI_STATUS (EFIAPI *OutputString)(void*, CHAR16*); } *ConOut; 
    void *H3, *E1; EFI_RT* RuntimeServices; EFI_BS* BootServices; 
} EFI_ST;

#define COLOR_BLUE       0xFF2196F3
#define COLOR_LIGHT_BLUE 0xFF90CAF9
#define COLOR_PINK       0xFFE91E63
#define COLOR_GREEN      0xFF4CAF50
#define COLOR_WHITE      0xFFFFFFFF
#define COLOR_BLACK      0xFF000000
#define COLOR_GRAY       0xFFE0E0E0
#define COLOR_DARK       0xFF202124
#define COLOR_BG         0xFFF1F3F4

extern u32 AluMouseX, AluMouseY;
extern int AluMouseClick;       // 왼쪽 버튼을 누른 순간 (1프레임)
extern int AluMouseDown;        // 왼쪽 버튼을 누르고 있는 동안
extern int AluMouseRightClick;  // 오른쪽 버튼을 누른 순간 (1프레임)
extern int AluMouseRightDown;   // 오른쪽 버튼을 누르고 있는 동안
extern int AluKeyboardChar;
extern int AluKeyboardScanCode; 
extern int AluMouseScroll;
extern u32 AluScreenWidth, AluScreenHeight;

// 커스텀 창 내용 영역 (Alu_Window() 가 1 을 리턴한 뒤에 사용, 스크롤이 이미 반영된 좌표)
extern int AluWinX, AluWinY, AluWinW, AluWinH;

extern int Alu_FM_Open;
extern int Alu_Notepad_Open;
extern int Alu_ImgViewer_Open;
extern int Alu_CMD_Open;

void Alu_Wait(int ms);
void Alu_GetTime(int* year, int* month, int* day, int* hour, int* minute, int* second);
void Alu_SetOSName(const char* name);
int  Alu_TextButton(int x, int y, const char* text, u32 color, u32 hover_color);
void Alu_TextButtonCb(int x, int y, const char* text, u32 color, u32 hover_color, void (*callback)(void));
int  Alu_ImageButton(int x, int y, int w, int h, const char* path);
void Alu_ImageButtonCb(int x, int y, int w, int h, const char* path, void (*callback)(void));

void Alu_Init(EFI_ST *st, u32 req_width, u32 req_height);
void Alu_Update(void);
void Alu_InputDebug(int x, int y);   // 인식된 마우스/키보드 정보를 화면에 표시 (속도 조절할 때 사용)
void Alu_Begin(u32 color);
void Alu_End(void);
void Alu_ProcessInput(char* buf, int max_len, int* is_korean);
void Alu_DrawPixel(int x, int y, u32 color);
void Alu_DrawRect(int x, int y, int w, int h, u32 color);
void Alu_DrawRoundedRect(int x, int y, int w, int h, int r, u32 color);
void Alu_DrawCircle(int cx, int cy, int r, u32 color);
void Alu_DrawLine(int x0, int y0, int x1, int y1, u32 color);
void Alu_DrawString(int x, int y, const char* s, u32 color, int scale);
int  Alu_GetTextWidth(const char* s, int scale); 
void Alu_DrawCursor(void);

// ── 커스텀 창 ────────────────────────────────────────────
// if (Alu_Window(100, 100, 400, 300, "내 창")) {
//     Alu_DrawString(AluWinX, AluWinY, "Hello", COLOR_DARK, 16);
//     Alu_WindowEnd();
// }
// x,y 는 처음 위치일 뿐이고, 그 다음부터는 창이 직접 위치를 기억합니다 (드래그 이동).
int  Alu_Window(int x, int y, int w, int h, const char* title);
void Alu_WindowEnd(void);
void Alu_WindowOpen(const char* title);
void Alu_WindowClose(const char* title);
int  Alu_WindowIsOpen(const char* title);
int  Alu_WindowFocused(void);   // 지금 그리는 창이 키보드 포커스를 가졌는지

void Alu_PushClip(int x, int y, int w, int h);
void Alu_PopClip(void);

int  Alu_Button(int x, int y, int w, int h, const char* text, u32 color);
void Alu_ButtonCb(int x, int y, int w, int h, const char* text, u32 color, void (*callback)(void));
void Alu_Slider(int x, int y, int w, int* val, int max_val);
void Alu_FileWrite(const char* path, const char* data);
void Alu_FileRead(const char* path, char* out_buf, int max_len);
char* Alu_FileReadAll(const char* path, int* out_len);      /* 파일 전체 읽기 (efi_free 로 해제) */
void Alu_GetClip(int* x0, int* y0, int* x1, int* y1);       /* 현재 그리기 영역 */
int  Alu_WindowHovered(void);                                /* 마우스가 지금 그리는 영역 위에 있는지 */
extern int Alu_HoverOverride;                                /* -1: 기본, 0/1: 강제 (AluDesk 가 사용) */
void Alu_FileDelete(const char* path);
void Alu_FileRename(const char* old_path, const char* new_path);
void Alu_MakeDir(const char* path);
int  Alu_IsDir(const char* path);
void Alu_GetFileList(const char* path, char names[32][64], int is_dir[32], int* count);
void Alu_ChangeFont(const char* path);
void Alu_DrawBMP(int x, int y, const char* path);
void IntToString(int n, char* out);
unsigned long long efi_strlen(const char* str);

void Alu_FileManager(int init_x, int init_y, int w, int h);
void Alu_Notepad(int init_x, int init_y, int w, int h);
void Alu_ImageViewer(int init_x, int init_y, int w, int h);
void Alu_CMD(int init_x, int init_y, int w, int h); 
void Alu_DrawFolderIcon(int x, int y);
void Alu_DrawFileIcon(int x, int y);

#define OS_INIT(w, h) EFI_STATUS EFIAPI EfiMain(EFI_HANDLE ImageHandle, EFI_ST *SystemTable) { Alu_Init(SystemTable, w, h);
#define OS_LOOP() while(1) { Alu_Update();
#define OS_CLEAR(color) Alu_Begin(color);
#define OS_RENDER() Alu_DrawCursor(); Alu_End(); } return 0; }
#define FONT(path) Alu_ChangeFont(path)
#define IMAGE(x, y, path) Alu_DrawBMP(x, y, path)

#ifdef ALUOS_IMPLEMENTATION

#if defined(_MSC_VER)
#ifdef __cplusplus
extern "C" {
#endif
    int _fltused = 0;
#ifdef __cplusplus
}
#endif

#pragma function(memset)
void* memset(void* dest, int c, unsigned long long count) { 
    u64 c64 = (u8)c; c64 |= c64 << 8; c64 |= c64 << 16; c64 |= c64 << 32;
    u64* d64 = (u64*)dest; u64 count64 = count / 8;
    while(count64--) *d64++ = c64;
    u8* d8 = (u8*)d64; u64 count8 = count % 8;
    while(count8--) *d8++ = (u8)c;
    return dest;
}

#pragma function(memcpy)
void* memcpy(void* dest, const void* src, unsigned long long count) { 
    u64* d64 = (u64*)dest; const u64* s64 = (const u64*)src; 
    u64 count64 = count / 8; while(count64--) *d64++ = *s64++; 
    u8* d8 = (u8*)d64; const u8* s8 = (const u8*)s64; 
    u64 count8 = count % 8; while(count8--) *d8++ = *s8++; 
    return dest; 
}
#endif

#ifndef NULL
#define NULL 0
#endif

// 휠 방향이 반대로 느껴지면 #define ALU_SCROLL_INVERT 를 include 전에 추가
#ifndef ALU_SCROLL_STEP
#define ALU_SCROLL_STEP 40
#endif

EFI_BS *g_bs = 0; EFI_RT *g_rt = 0;
u32 AluScreenWidth = 1024, AluScreenHeight = 768;
u32 AluMouseX = 512, AluMouseY = 384;
int AluMouseClick = 0, AluMouseDown = 0, AluMouseRightClick = 0, AluMouseRightDown = 0;
int AluKeyboardChar = 0, AluKeyboardScanCode = 0, AluMouseScroll = 0;
int AluWinX = 0, AluWinY = 0, AluWinW = 0, AluWinH = 0;
static int prev_mouse_down = 0, prev_right_down = 0;
static int g_raw_click = 0;          // 위젯이 소모하지 않는 클릭 (창 이동/닫기용)
static unsigned int g_frame = 0;

static u32 back_buffer[2560 * 1440];
static u32* fb_ptr; static u32 fb_stride;
static u32 g_pixel_format = 1;   // 0 = RGB (R/B 바꿔서 출력), 1 = BGR

/* ───────────── 입력 장치 설정 (include 전에 #define 으로 바꿀 수 있음) ─────────────
   ALU_MOUSE_SPEED      일반 USB/PS2 마우스 속도 (%) . 기본 100 = 1카운트당 1픽셀
   ALU_MOUSE_BIG_DIV    값이 큰 장치(노트북 터치패드 등)의 나눗수. 예전 코드의 10000
   ALU_MOUSE_BIG_DELTA  한 번에 이 값보다 크게 움직이는 장치는 '큰 값 장치'로 판단
   ALU_NO_CONNECT_ALL   정의하면 부팅 시 모든 드라이버 연결(connect -r) 을 생략 */
#ifndef ALU_MOUSE_SPEED
#define ALU_MOUSE_SPEED 100
#endif
#ifndef ALU_MOUSE_BIG_DIV
#define ALU_MOUSE_BIG_DIV 10000
#endif
#ifndef ALU_MOUSE_BIG_DELTA
#define ALU_MOUSE_BIG_DELTA 3000
#endif
#define ALU_MAX_PTR 8

typedef struct { EFI_SIMPLE_POINTER_PROTOCOL* p; int rx, ry, big, l, r, last_dx, last_dy; } AluRelPtr;
typedef struct { EFI_ABSOLUTE_POINTER_PROTOCOL* p; int l, r; } AluAbsPtr;
static AluRelPtr g_rel[ALU_MAX_PTR]; static int g_rel_n = 0;
static AluAbsPtr g_abs[ALU_MAX_PTR]; static int g_abs_n = 0;
static EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *kb_prot = 0;
static EFI_SIMPLE_POINTER_PROTOCOL *mouse_prot = 0; static EFI_ABSOLUTE_POINTER_PROTOCOL *abs_mouse_prot = 0;
static EFI_SIMPLE_TEXT_INPUT_PROTOCOL *kb_simple = 0;

static EFI_GUID g_mouse_guid     = {0x31878c87, 0x0b75, 0x11d5, {0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}};
static EFI_GUID g_abs_mouse_guid = {0x8D59D32B, 0xC655, 0x4AE9, {0x9B, 0x15, 0xF2, 0x59, 0x04, 0x99, 0x2A, 0x43}};
static EFI_GUID g_input_ex_guid  = {0xdd9e7534, 0x7762, 0x4698, {0x8c, 0x14, 0xf5, 0x85, 0x17, 0xa6, 0x25, 0xaa}};

void* efi_malloc(unsigned long long size) { void* ptr = 0; if (g_bs && g_bs->AllocatePool(2, size, &ptr) == 0) return ptr; return 0; }
void efi_free(void* ptr) { if (g_bs && ptr) g_bs->FreePool(ptr); }
unsigned long long efi_strlen(const char* str) { unsigned long long len=0; if(!str) return 0; while(str[len]) len++; return len; }

int StrStartsWith(const char* str, const char* prefix) {
    while (*prefix) {
        if (*prefix != *str) return 0;
        prefix++; str++;
    }
    return 1;
}

float efi_fabs(float x) { return x < 0.0f ? -x : x; }
int efi_ifloor(float x) { int i = (int)x; return (x < 0.0f && x != (float)i) ? i - 1 : i; }
int efi_iceil(float x) { int i = (int)x; return (x > 0.0f && x != (float)i) ? i + 1 : i; }
float efi_sqrt(float x) { if (x <= 0.0f) return 0.0f; float z = x; for (int i = 0; i < 20; i++) { if (z == 0.0f) break; z = 0.5f * (z + x / z); } return z; }
float efi_fmod(float x, float y) { return x - (float)((int)(x / y)) * y; }

#define STBTT_malloc(x,u)  ((void)(u), efi_malloc((unsigned long long)(x)))
#define STBTT_free(x,u)    ((void)(u), efi_free(x))
#define STBTT_assert(x)    ((void)(0))
#define STBTT_ifloor(x)    efi_ifloor(x)
#define STBTT_iceil(x)     efi_iceil(x)
#define STBTT_sqrt(x)      efi_sqrt(x)
#define STBTT_pow(x,y)     (x)
#define STBTT_fmod(x,y)    efi_fmod(x,y)
#define STBTT_cos(x)       (0.0f)
#define STBTT_acos(x)      (0.0f)
#define STBTT_fabs(x)      efi_fabs(x)
#define STBTT_memcpy       memcpy
#define STBTT_memset       memset
#define STBTT_strlen       efi_strlen

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma warning(disable: 4244 4389 4146 4242 4189)
#include "stb_truetype.h"

stbtt_fontinfo global_font; int font_loaded = 0;

/* ───────────────────────── 문자열 유틸 ───────────────────────── */
static int Alu__StrEq(const char* a, const char* b) { if(!a||!b) return 0; while(*a && *a == *b) { a++; b++; } return *a == *b; }
static void Alu__StrCpy(char* d, const char* s, int max) { int i = 0; while(s && s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void Alu__StrCat(char* d, const char* s, int max) { int l = (int)efi_strlen(d); while(s && *s && l < max - 1) d[l++] = *s++; d[l] = 0; }
static void Alu__MemMove(char* dst, const char* src, int n) {
    volatile char* d = dst; const volatile char* s = src;
    if (d < s) { for (int i = 0; i < n; i++) d[i] = s[i]; }
    else if (d > s) { for (int i = n - 1; i >= 0; i--) d[i] = s[i]; }
}
static void Alu__JoinPath(char* out, int max, const char* base, const char* name) {
    int l = 0; while(base[l] && l < max - 1) { out[l] = base[l]; l++; }
    if ((l == 0 || out[l-1] != '\\') && l < max - 1) out[l++] = '\\';
    int i = 0; while(name[i] && l < max - 1) out[l++] = name[i++];
    out[l] = 0;
}
static void Alu__PathParent(char* p) {
    int l = (int)efi_strlen(p);
    if (l <= 1) { p[0] = '\\'; p[1] = 0; return; }
    if (p[l-1] == '\\') p[--l] = 0;
    while (l > 0 && p[l-1] != '\\') p[--l] = 0;
    if (l > 1 && p[l-1] == '\\') p[--l] = 0;
    if (l == 0) { p[0] = '\\'; p[1] = 0; }
}

/* ───────────────────────── 클리핑 ───────────────────────── */
static int g_cx0 = 0, g_cy0 = 0, g_cx1 = 1024, g_cy1 = 768;
static int g_clip_stack[16][4]; static int g_clip_n = 0;
static int g_track = 0, g_track_max = 0;   // 창 내용 높이 자동 측정용

static void Alu__ResetClip(void) { g_clip_n = 0; g_cx0 = 0; g_cy0 = 0; g_cx1 = (int)AluScreenWidth; g_cy1 = (int)AluScreenHeight; }
void Alu_PushClip(int x, int y, int w, int h) {
    if (g_clip_n < 16) { g_clip_stack[g_clip_n][0] = g_cx0; g_clip_stack[g_clip_n][1] = g_cy0; g_clip_stack[g_clip_n][2] = g_cx1; g_clip_stack[g_clip_n][3] = g_cy1; }
    g_clip_n++;
    if (x > g_cx0) g_cx0 = x; if (y > g_cy0) g_cy0 = y;
    if (x + w < g_cx1) g_cx1 = x + w; if (y + h < g_cy1) g_cy1 = y + h;
}
void Alu_PopClip(void) {
    if (g_clip_n <= 0) return;
    g_clip_n--;
    if (g_clip_n < 16) { g_cx0 = g_clip_stack[g_clip_n][0]; g_cy0 = g_clip_stack[g_clip_n][1]; g_cx1 = g_clip_stack[g_clip_n][2]; g_cy1 = g_clip_stack[g_clip_n][3]; }
}

/* ───────────────────────── 글리프 캐시 (매 프레임 래스터라이즈 방지) ───────────────────────── */
#define ALU_GLYPH_CACHE 512
typedef struct { int used; u32 cp; int scale; u8* bmp; int w, h, xo, yo, adv; } AluGlyph;
static AluGlyph g_glyphs[ALU_GLYPH_CACHE];

static void Alu__ClearGlyphCache(void) {
    for (int i = 0; i < ALU_GLYPH_CACHE; i++) { if (g_glyphs[i].used && g_glyphs[i].bmp) efi_free(g_glyphs[i].bmp); g_glyphs[i].used = 0; g_glyphs[i].bmp = 0; }
}
static AluGlyph* Alu__GetGlyph(u32 cp, int scale) {
    u32 hsh = ((cp * 2654435761U) ^ ((u32)scale * 97U)) % ALU_GLYPH_CACHE;
    AluGlyph* g = &g_glyphs[hsh];
    if (g->used && g->cp == cp && g->scale == scale) return g;
    if (g->used && g->bmp) efi_free(g->bmp);
    float fs = stbtt_ScaleForPixelHeight(&global_font, (float)scale);
    int adv = 0, lsb = 0; stbtt_GetCodepointHMetrics(&global_font, (int)cp, &adv, &lsb);
    g->w = g->h = g->xo = g->yo = 0;
    g->bmp = stbtt_GetCodepointBitmap(&global_font, fs, fs, (int)cp, &g->w, &g->h, &g->xo, &g->yo);
    g->adv = (int)(adv * fs); g->cp = cp; g->scale = scale; g->used = 1;
    return g;
}
static int Alu__Ascent(int scale) {
    int a, d, gp; stbtt_GetFontVMetrics(&global_font, &a, &d, &gp);
    return (int)(a * stbtt_ScaleForPixelHeight(&global_font, (float)scale));
}
static int Alu__GlyphAdv(u32 c, int scale) {
    if (c == 32U) return (int)(scale * 0.4f);
    if (!font_loaded) return 0;
    return Alu__GetGlyph(c, scale)->adv;
}
static int Alu__DrawGlyph(int x, int base, u32 c, u32 color, int scale) {
    if (c == 32U) return (int)(scale * 0.4f);
    if (!font_loaded) return 0;
    AluGlyph* g = Alu__GetGlyph(c, scale);
    if (g->bmp) {
        int ox = x + g->xo, oy = base + g->yo;
        if (g_track || !(oy >= g_cy1 || oy + g->h <= g_cy0 || ox >= g_cx1 || ox + g->w <= g_cx0)) {
            for (int by = 0; by < g->h; by++) for (int bx = 0; bx < g->w; bx++) {
                u8 a = g->bmp[by * g->w + bx];
                if (a) Alu_DrawPixel(ox + bx, oy + by, ((u32)a << 24) | (color & 0xFFFFFF));
            }
        }
    }
    return g->adv;
}

/* ───────────────────────── 기타 ───────────────────────── */
char Alu_OS_Name[64] = "AluOS";
void Alu_SetOSName(const char* name) { Alu__StrCpy(Alu_OS_Name, name, 64); }

void Alu_Wait(int ms) { if (g_bs) g_bs->Stall(ms * 1000); }

void Alu_GetTime(int* year, int* month, int* day, int* hour, int* minute, int* second) {
    EFI_TIME t;
    if (g_rt && g_rt->GetTime(&t, NULL) == EFI_SUCCESS) {
        if(year) *year = t.Year;
        if(month) *month = t.Month;
        if(day) *day = t.Day;
        if(hour) *hour = t.Hour;
        if(minute) *minute = t.Minute;
        if(second) *second = t.Second;
        return;
    }
    if(year) *year = 0;
    if(month) *month = 0;
    if(day) *day = 0;
    if(hour) *hour = 0;
    if(minute) *minute = 0;
    if(second) *second = 0;
}

void IntToString(int n, char* out) { if(n == 0) { out[0] = '0'; out[1] = 0; return; } int i = 0, sign = (n < 0); if(sign) n = -n; while(n > 0) { out[i++] = (char)((n % 10) + '0'); n /= 10; } if(sign) out[i++] = '-'; out[i] = 0; for(int j = 0; j < i / 2; j++) { char t = out[j]; out[j] = out[i - 1 - j]; out[i - 1 - j] = t; } }

u32 DecodeUTF8(const char **s) {
    u8 c = (u8)**s; if (c == 0) return 0;
    if (c < 0x80) { (*s)++; return c; }
    if ((c & 0xE0) == 0xC0) { u32 u = (u32)(((c & 0x1F) << 6) | (((u8)*(*s+1)) & 0x3F)); (*s) += 2; return u; }
    if ((c & 0xF0) == 0xE0) { u32 u = (u32)(((c & 0x0F) << 12) | ((((u8)*(*s+1)) & 0x3F) << 6) | (((u8)*(*s+2)) & 0x3F)); (*s) += 3; return u; }
    (*s)++; return c; 
}

/* ───────────────────────── 한글 입력 ───────────────────────── */
static int g_ime_compose = 0;   // 직전 글자와 조합해도 되는지 (커서 이동/클릭하면 0)

int GetChoIndex(char c) { switch(c) { case 'r': return 0; case 'R': return 1; case 's': return 2; case 'e': return 3; case 'E': return 4; case 'f': return 5; case 'a': return 6; case 'q': return 7; case 'Q': return 8; case 't': return 9; case 'T': return 10; case 'd': return 11; case 'w': return 12; case 'W': return 13; case 'c': return 14; case 'z': return 15; case 'x': return 16; case 'v': return 17; case 'g': return 18; } return -1; }
int GetJungIndex(char c) { switch(c) { case 'k': return 0; case 'o': return 1; case 'i': return 2; case 'O': return 3; case 'j': return 4; case 'p': return 5; case 'u': return 6; case 'P': return 7; case 'h': return 8; case 'y': return 12; case 'n': return 13; case 'b': return 17; case 'm': return 18; case 'l': return 20; } return -1; }
int MergeJung(int jung1, char c2) { if(jung1 == 8 && c2 == 'k') return 9; if(jung1 == 8 && c2 == 'o') return 10; if(jung1 == 8 && c2 == 'l') return 11; if(jung1 == 13 && c2 == 'j') return 14; if(jung1 == 13 && c2 == 'p') return 15; if(jung1 == 13 && c2 == 'l') return 16; if(jung1 == 18 && c2 == 'l') return 19; return -1; }
int GetJongIndex(char c) { switch(c) { case 'r': return 1; case 'R': return 2; case 's': return 4; case 'e': return 7; case 'f': return 8; case 'a': return 16; case 'q': return 17; case 't': return 19; case 'T': return 20; case 'd': return 21; case 'w': return 22; case 'c': return 23; case 'z': return 24; case 'x': return 25; case 'v': return 26; case 'g': return 27; } return -1; }
int MergeJong(int jong1, char c2) { if(jong1 == 1 && c2 == 't') return 3; if(jong1 == 4 && c2 == 'w') return 5; if(jong1 == 4 && c2 == 'g') return 6; if(jong1 == 8 && c2 == 'r') return 9; if(jong1 == 8 && c2 == 'a') return 10; if(jong1 == 8 && c2 == 'q') return 11; if(jong1 == 8 && c2 == 't') return 12; if(jong1 == 8 && c2 == 'x') return 13; if(jong1 == 8 && c2 == 'v') return 14; if(jong1 == 8 && c2 == 'g') return 15; if(jong1 == 17 && c2 == 't') return 18; return -1; }
u32 PopLastUTF8(char* buf, int* len) { if (*len <= 0) return 0; int start = *len - 1; while(start > 0 && (buf[start] & 0xC0) == 0x80) start--; const char* ptr = &buf[start]; u32 c = DecodeUTF8(&ptr); *len = start; buf[*len] = 0; return c; }
void AppendRawUTF8(char* buf, int* len, int max, u32 u) { if (u < 0x80) { if (*len < max - 1) { buf[(*len)++] = (char)(u & 0xFF); buf[*len] = 0; } } else if (u < 0x800) { if (*len < max - 2) { buf[(*len)++] = (char)(0xC0 | ((u >> 6) & 0x1F)); buf[(*len)++] = (char)(0x80 | (u & 0x3F)); buf[*len] = 0; } } else { if (*len < max - 3) { buf[(*len)++] = (char)(0xE0 | ((u >> 12) & 0x0F)); buf[(*len)++] = (char)(0x80 | ((u >> 6) & 0x3F)); buf[(*len)++] = (char)(0x80 | (u & 0x3F)); buf[*len] = 0; } } }

void Alu_ProcessInput(char* buf, int max_len, int* is_korean) {
    if (AluKeyboardScanCode == SCAN_F2) { *is_korean = !(*is_korean); g_ime_compose = 0; return; }
    if (AluKeyboardChar == 0) return;
    
    int len = (int)efi_strlen(buf);
    if (AluKeyboardChar == 0x08) { PopLastUTF8(buf, &len); g_ime_compose = 0; return; } 
    if (AluKeyboardChar == '\r' || AluKeyboardChar == '\n') { AppendRawUTF8(buf, &len, max_len, '\n'); g_ime_compose = 0; return; }
    if (AluKeyboardChar < 32) return;

    char key = (char)AluKeyboardChar;
    if (!(*is_korean) || key < 'A' || key > 'z') { g_ime_compose = 0; AppendRawUTF8(buf, &len, max_len, (u32)key); return; } 
    
    int new_cho = GetChoIndex(key), new_jung = GetJungIndex(key), new_jong = GetJongIndex(key);
    int can_merge = g_ime_compose;
    g_ime_compose = (new_cho != -1 || new_jung != -1);

    u32 last_c = can_merge ? PopLastUTF8(buf, &len) : 0;
    int cho = -1, jung = -1, jong = -1, is_hangul = 0;
    if (last_c >= 0xAC00U && last_c <= 0xD7A3U) {
        is_hangul = 1; int code = (int)(last_c - 0xAC00U); jong = code % 28; jung = ((code - jong) / 28) % 21; cho = ((code - jong) / 28) / 21;
    }
    if (is_hangul) {
        if (jong == 0 && new_jung != -1) { int merged = MergeJung(jung, key); if (merged != -1) { AppendRawUTF8(buf, &len, max_len, 0xAC00U + (u32)(cho * 21 * 28) + (u32)(merged * 28)); return; } }
        if (jong == 0 && new_jong != -1) { AppendRawUTF8(buf, &len, max_len, 0xAC00U + (u32)(cho * 21 * 28) + (u32)(jung * 28) + (u32)new_jong); return; }
        if (jong != 0 && new_jung != -1) { int merged = MergeJong(jong, key); if (merged != -1) { AppendRawUTF8(buf, &len, max_len, 0xAC00U + (u32)(cho * 21 * 28) + (u32)(jung * 28) + (u32)merged); return; } }
        if (jong != 0 && new_jung != -1) {
            int move_cho = -1, keep_jong = 0;
            if(jong==3){keep_jong=1; move_cho=9;} else if(jong==5){keep_jong=4; move_cho=12;} else if(jong==6){keep_jong=4; move_cho=18;}
            else if(jong==9){keep_jong=8; move_cho=0;} else if(jong==10){keep_jong=8; move_cho=6;} else if(jong==11){keep_jong=8; move_cho=7;}
            else if(jong==12){keep_jong=8; move_cho=9;} else if(jong==13){keep_jong=8; move_cho=16;} else if(jong==14){keep_jong=8; move_cho=17;}
            else if(jong==15){keep_jong=8; move_cho=18;} else if(jong==18){keep_jong=17; move_cho=9;} else {
                int jong_to_cho[] = {-1, 0, 1, -1, 2, -1, -1, 3, 5, -1, -1, -1, -1, -1, -1, -1, 6, 7, -1, 9, 10, 11, 12, 14, 15, 16, 17, 18};
                move_cho = jong_to_cho[jong]; keep_jong = 0;
            }
            if (move_cho != -1) { AppendRawUTF8(buf, &len, max_len, 0xAC00U + (u32)(cho * 21 * 28) + (u32)(jung * 28) + (u32)keep_jong); AppendRawUTF8(buf, &len, max_len, 0xAC00U + (u32)(move_cho * 21 * 28) + (u32)(new_jung * 28)); return; }
        }
    }
    if (last_c != 0) AppendRawUTF8(buf, &len, max_len, last_c);
    if (new_cho != -1) { int c2j[] = {0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141, 0x3142, 0x3143, 0x3145, 0x3146, 0x3147, 0x3148, 0x3149, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E}; AppendRawUTF8(buf, &len, max_len, (u32)c2j[new_cho]); return; }
    if (new_jung != -1) {
        int j2j[] = {0x314F, 0x3150, 0x3151, 0x3152, 0x3153, 0x3154, 0x3155, 0x3156, 0x3157, 0x3158, 0x3159, 0x315A, 0x315B, 0x315C, 0x315D, 0x315E, 0x315F, 0x3160, 0x3161, 0x3162, 0x3163};
        if (last_c >= 0x3131U && last_c <= 0x314EU) {
            int prev_cho = -1; int c2j[] = {0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141, 0x3142, 0x3143, 0x3145, 0x3146, 0x3147, 0x3148, 0x3149, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E};
            for(int i=0; i<19; i++) if(c2j[i] == (int)last_c) { prev_cho = i; break; }
            if (prev_cho != -1) { PopLastUTF8(buf, &len); AppendRawUTF8(buf, &len, max_len, 0xAC00U + (u32)(prev_cho * 21 * 28) + (u32)(new_jung * 28)); return; }
        }
        AppendRawUTF8(buf, &len, max_len, (u32)j2j[new_jung]); return;
    }
    AppendRawUTF8(buf, &len, max_len, (u32)key);
}

// 커서 위치(바이트 인덱스)에 입력을 넣는다. 뒤쪽 글자는 잠시 빼뒀다가 다시 붙임.
static char g_edit_tail[4096];
static void Alu__EditInput(char* buf, int max, int* cur, int* korean) {
    if (AluKeyboardChar == 0 && AluKeyboardScanCode != SCAN_F2) return;
    int len = (int)efi_strlen(buf);
    if (*cur > len) *cur = len; if (*cur < 0) *cur = 0;
    int tl = len - *cur; if (tl > (int)sizeof(g_edit_tail) - 1) tl = (int)sizeof(g_edit_tail) - 1;
    memcpy(g_edit_tail, buf + *cur, (unsigned long long)tl); g_edit_tail[tl] = 0;
    buf[*cur] = 0;
    Alu_ProcessInput(buf, max - tl, korean);
    int nl = (int)efi_strlen(buf); *cur = nl;
    memcpy(buf + nl, g_edit_tail, (unsigned long long)tl); buf[nl + tl] = 0;
}
static int Alu__PrevChar(const char* b, int i) { if (i <= 0) return 0; i--; while (i > 0 && (b[i] & 0xC0) == 0x80) i--; return i; }
static int Alu__NextChar(const char* b, int i) { if (!b[i]) return i; i++; while (b[i] && (b[i] & 0xC0) == 0x80) i++; return i; }

/* ───────────────────────── 창 시스템 ───────────────────────── */
#define ALU_MAX_WINS 32
#define ALU_TITLE_H  40
#define ALU_SB_W     12

typedef struct {
    int used; char key[64];
    int x, y, w, h;
    int open; int* open_ptr; int prev_open;
    int drag, dx, dy;
    int scroll, content_h, sb_drag, sb_grab;
} AluWinState;

static AluWinState g_wins[ALU_MAX_WINS];
static int g_order_prev[ALU_MAX_WINS], g_order_prev_n = 0;
static int g_order_cur[ALU_MAX_WINS],  g_order_cur_n = 0;
static int g_hover = -1;    // 마우스 아래 가장 위에 있는 창 (-1 = 바탕화면)
static int g_focus = -1;    // 키보드 입력을 받는 창
static int g_ctx = -1;      // 지금 그리고 있는 창
static int g_ctx_custom = 0;
static int g_capture = -1;  // 드래그 중인 창 (마우스 뗄 때까지 유지)

static int Alu__MouseIn(int x, int y, int w, int h) { int mx = (int)AluMouseX, my = (int)AluMouseY; return mx >= x && mx < x + w && my >= y && my < y + h; }

// 위젯용 히트 테스트: 마우스가 영역 안 + 현재 클립 안 + 이 창이 맨 위
static int Alu__Hit(int x, int y, int w, int h) {
    if (g_hover != g_ctx) return 0;
    if (!Alu__MouseIn(x, y, w, h)) return 0;
    int mx = (int)AluMouseX, my = (int)AluMouseY;
    return mx >= g_cx0 && mx < g_cx1 && my >= g_cy0 && my < g_cy1;
}

static int Alu__WinFind(const char* key) {
    for (int i = 0; i < ALU_MAX_WINS; i++) if (g_wins[i].used && Alu__StrEq(g_wins[i].key, key)) return i;
    return -1;
}
static int Alu__WinGet(const char* key, int x, int y, int w, int h) {
    int i = Alu__WinFind(key); if (i >= 0) return i;
    for (i = 0; i < ALU_MAX_WINS; i++) if (!g_wins[i].used) {
        AluWinState* s = &g_wins[i]; memset(s, 0, sizeof(*s));
        s->used = 1; Alu__StrCpy(s->key, key, 64);
        s->x = x; s->y = y; s->w = w; s->h = h; s->open = 1;
        return i;
    }
    return -1;
}

static void Alu__WinUpdate(void) {
    for (int i = 0; i < g_order_cur_n; i++) g_order_prev[i] = g_order_cur[i];
    g_order_prev_n = g_order_cur_n; g_order_cur_n = 0;

    if (g_capture >= 0 && !AluMouseDown) g_capture = -1;
    g_hover = -1;
    if (g_capture >= 0) g_hover = g_capture;
    else {
        for (int k = g_order_prev_n - 1; k >= 0; k--) {
            AluWinState* s = &g_wins[g_order_prev[k]];
            if (s->open_ptr && *s->open_ptr && Alu__MouseIn(s->x, s->y, s->w, s->h)) { g_hover = g_order_prev[k]; break; }
        }
    }
    if (g_raw_click && g_focus != g_hover) { g_focus = g_hover; g_ime_compose = 0; }
}

static void Alu__WinEndInternal(void) { Alu_PopClip(); g_ctx = -1; g_ctx_custom = 0; }
static void Alu__EndActive(void) { if (g_ctx >= 0) { if (g_ctx_custom) Alu_WindowEnd(); else Alu__WinEndInternal(); } }

static void Alu__WheelScroll(int idx, int* scroll, int step) {
    if (g_hover != idx || AluMouseScroll == 0) return;
#ifdef ALU_SCROLL_INVERT
    *scroll += (AluMouseScroll > 0) ? step : -step;
#else
    *scroll += (AluMouseScroll > 0) ? -step : step;
#endif
}

// 세로 스크롤바 (휠이 없는 환경에서도 끌어서 스크롤 가능)
static void Alu__Scrollbar(int x, int y, int h, int view_h, int content_h, int* scroll, int* drag, int* grab, int idx) {
    int maxs = content_h - view_h; if (maxs < 0) maxs = 0;
    if (*scroll > maxs) *scroll = maxs; if (*scroll < 0) *scroll = 0;
    if (maxs <= 0 || h <= 0) { *drag = 0; return; }
    int th = (int)((long long)h * view_h / content_h); if (th < 24) th = 24; if (th > h) th = h;
    int ty = y + (int)((long long)(h - th) * (*scroll) / maxs);
    int my = (int)AluMouseY;
    if (g_hover == idx && g_raw_click && Alu__MouseIn(x - 2, y, ALU_SB_W + 4, h)) {
        if (my >= ty && my < ty + th) { *drag = 1; *grab = my - ty; }
        else { *scroll += (my < ty) ? -view_h : view_h; }
        g_capture = idx; AluMouseClick = 0; g_raw_click = 0;
    }
    if (*drag) {
        if (!AluMouseDown) *drag = 0;
        else if (h - th > 0) *scroll = (int)((long long)(my - *grab - y) * maxs / (h - th));
    }
    if (*scroll > maxs) *scroll = maxs; if (*scroll < 0) *scroll = 0;
    ty = y + (int)((long long)(h - th) * (*scroll) / maxs);
    Alu_DrawRoundedRect(x, y, ALU_SB_W, h, 6, 0x28808080);
    Alu_DrawRoundedRect(x + 2, ty, ALU_SB_W - 4, th, 4, *drag ? 0xFFB0B0B0 : 0xB0909090);
}

// 창 틀: 그림자/본체/제목줄/X 버튼 + 이동 처리. 열려 있으면 1 (창 영역 클립이 걸린 상태)
static int Alu__WinFrame(int idx, const char* title, int* open, int reserve_right, u32 body, u32 bar, int light) {
    Alu__EndActive();
    AluWinState* s = &g_wins[idx];
    s->open_ptr = open;
    if (!*open) { s->prev_open = 0; s->drag = 0; s->sb_drag = 0; return 0; }
    if (!s->prev_open) { s->prev_open = 1; g_focus = idx; g_ime_compose = 0; }

    int mx = (int)AluMouseX, my = (int)AluMouseY;
    int can = (g_hover == idx);
    int bx = s->x + s->w - 40, by = s->y + 5;
    int on_x = can && Alu__MouseIn(bx, by, 30, 30);

    // X 버튼: 다른 위젯보다 먼저, 소모되지 않는 클릭으로 처리 → 항상 동작
    if (on_x && g_raw_click) {
        *open = 0; s->prev_open = 0; s->drag = 0; s->sb_drag = 0;
        AluMouseClick = 0; g_raw_click = 0;
        if (g_focus == idx) g_focus = -1;
        return 0;
    }
    if (g_order_cur_n < ALU_MAX_WINS) g_order_cur[g_order_cur_n++] = idx;
    g_ctx = idx; g_ctx_custom = 0;

    // 제목줄 드래그
    if (can && g_raw_click && !on_x && Alu__MouseIn(s->x, s->y, s->w - reserve_right, ALU_TITLE_H)) {
        s->drag = 1; s->dx = mx - s->x; s->dy = my - s->y; g_capture = idx;
        AluMouseClick = 0; g_raw_click = 0;
    }
    if (s->drag) { if (!AluMouseDown) s->drag = 0; else { s->x = mx - s->dx; s->y = my - s->dy; } }

    // 화면 밖으로 사라져서 못 잡는 일 없게 제목줄 일부는 항상 화면 안에
    if (s->x < 60 - s->w) s->x = 60 - s->w;
    if (s->x > (int)AluScreenWidth - 60) s->x = (int)AluScreenWidth - 60;
    if (s->y < 0) s->y = 0;
    if (s->y > (int)AluScreenHeight - ALU_TITLE_H) s->y = (int)AluScreenHeight - ALU_TITLE_H;

    int x = s->x, y = s->y, w = s->w, h = s->h;
    int focused = (g_focus == idx);
    bx = x + w - 40; by = y + 5;
    on_x = can && Alu__MouseIn(bx, by, 30, 30);

    Alu_DrawRoundedRect(x - 4, y - 4, w + 8, h + 8, 12, 0x22000000);
    Alu_DrawRoundedRect(x, y, w, h, 10, body);
    Alu_DrawRoundedRect(x, y, w, ALU_TITLE_H, 10, bar);
    Alu_DrawRect(x, y + ALU_TITLE_H - 10, w, 10, bar);
    if (title) {
        u32 tc = light ? (focused ? COLOR_DARK : 0xFF888888) : (focused ? COLOR_WHITE : 0xFF9E9E9E);
        Alu_PushClip(x + 15, y, w - reserve_right - 25, ALU_TITLE_H);
        Alu_DrawString(x + 15, y + 12, title, tc, 16);
        Alu_PopClip();
    }
    Alu_DrawRoundedRect(bx, by, 30, 30, 6, on_x ? 0xFFF06292 : COLOR_PINK);
    int tw = Alu_GetTextWidth("X", 16);
    Alu_DrawString(bx + 15 - tw / 2, by + 7, "X", COLOR_WHITE, 16);

    Alu_PushClip(x, y, w, h);
    return 1;
}

int Alu_Window(int x, int y, int w, int h, const char* title) {
    if (!title) title = "Window";
    int idx = Alu__WinGet(title, x, y, w, h); if (idx < 0) return 0;
    AluWinState* s = &g_wins[idx];
    if (!Alu__WinFrame(idx, title, &s->open, 50, COLOR_WHITE, 0xFFE8EAED, 1)) return 0;
    g_ctx_custom = 1;

    int vx = s->x, vy = s->y + ALU_TITLE_H, vw = s->w - ALU_SB_W - 6, vh = s->h - ALU_TITLE_H;
    Alu__WheelScroll(idx, &s->scroll, ALU_SCROLL_STEP);
    int maxs = s->content_h - vh; if (maxs < 0) maxs = 0;
    if (s->scroll > maxs) s->scroll = maxs; if (s->scroll < 0) s->scroll = 0;

    AluWinX = vx + 10; AluWinY = vy + 10 - s->scroll; AluWinW = vw - 20; AluWinH = vh - 20;
    Alu_PushClip(vx, vy, vw, vh);
    g_track = 1; g_track_max = vy - s->scroll;
    return 1;
}

void Alu_WindowEnd(void) {
    if (g_ctx < 0 || !g_ctx_custom) return;
    AluWinState* s = &g_wins[g_ctx];
    g_track = 0;
    int vy = s->y + ALU_TITLE_H, vh = s->h - ALU_TITLE_H;
    s->content_h = g_track_max - (vy - s->scroll) + 10;
    Alu_PopClip();
    Alu__Scrollbar(s->x + s->w - ALU_SB_W - 4, vy + 4, vh - 12, vh, s->content_h, &s->scroll, &s->sb_drag, &s->sb_grab, g_ctx);
    Alu__WinEndInternal();
}

void Alu_WindowOpen(const char* title)  { int i = Alu__WinFind(title); if (i >= 0) g_wins[i].open = 1; }
void Alu_WindowClose(const char* title) { int i = Alu__WinFind(title); if (i >= 0) g_wins[i].open = 0; }
int  Alu_WindowIsOpen(const char* title) { int i = Alu__WinFind(title); return i < 0 ? 1 : g_wins[i].open; }
int  Alu_WindowFocused(void) { return g_ctx >= 0 && g_focus == g_ctx; }

/* ───────────────────────── 초기화 / 입력 ───────────────────────── */
void Alu_Init(EFI_ST *st, u32 req_width, u32 req_height) {
    g_bs = st->BootServices; g_rt = st->RuntimeServices;
    g_bs->SetWatchdogTimer(0, 0, 0, NULL); 
    
    EFI_GUID gop_guid = {0x9042a9de, 0x23dc, 0x4a38, {0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a}};
    EFI_GUID mouse_guid = {0x31878c87, 0x0b75, 0x11d5, {0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}};
    EFI_GUID abs_mouse_guid = {0x8D59D32B, 0xC655, 0x4AE9, {0x9B, 0x15, 0xF2, 0x59, 0x04, 0x99, 0x2A, 0x43}};
    EFI_GUID input_ex_guid = {0xdd9e7534, 0x7762, 0x4698, {0x8c, 0x14, 0xf5, 0x85, 0x17, 0xa6, 0x25, 0xaa}};
    
    EFI_GOP *gop = 0; g_bs->LocateProtocol(&gop_guid, 0, (void**)&gop);
    g_bs->LocateProtocol(&mouse_guid, 0, (void**)&mouse_prot); if(mouse_prot) mouse_prot->Reset(mouse_prot, 1);
    g_bs->LocateProtocol(&abs_mouse_guid, 0, (void**)&abs_mouse_prot); if(abs_mouse_prot) abs_mouse_prot->Reset(abs_mouse_prot, 1);
    g_bs->LocateProtocol(&input_ex_guid, 0, (void**)&kb_prot);
    
    if (gop) {
        u32 target_mode = 0, found = 0, max_pixels = 0, best_mode = 0;
        for (u32 i = 0; i < gop->Mode->MaxMode; i++) {
            UINTN sz; EFI_GOP_MODE_INFO *info;
            if (gop->QueryMode(gop, i, &sz, &info) == EFI_SUCCESS) {
                if (info->HorizontalResolution <= 2560 && info->VerticalResolution <= 1440) {
                    if (info->HorizontalResolution == req_width && info->VerticalResolution == req_height) { target_mode = i; found = 1; break; }
                    u32 px = info->HorizontalResolution * info->VerticalResolution;
                    if (px > max_pixels) { max_pixels = px; best_mode = i; }
                }
            }
        }
        gop->SetMode(gop, found ? target_mode : best_mode);
        fb_ptr = (u32*)gop->Mode->FrameBufferBase; fb_stride = gop->Mode->Info->PixelsPerScanLine;
        AluScreenWidth = gop->Mode->Info->HorizontalResolution; AluScreenHeight = gop->Mode->Info->VerticalResolution;
        AluMouseX = AluScreenWidth/2; AluMouseY = AluScreenHeight/2;
    }
    Alu__ResetClip();
}

void Alu_Update(void) {
    // 버튼 상태는 "이벤트가 왔을 때만" 갱신 → 가만히 누르고 있어도 드래그가 끊기지 않음
    static int rem_x = 0, rem_y = 0, rel_l = 0, rel_r = 0, abs_l = 0, abs_r = 0;
    prev_mouse_down = AluMouseDown; prev_right_down = AluMouseRightDown;
    AluKeyboardChar = 0; AluKeyboardScanCode = 0; AluMouseScroll = 0;

    if (mouse_prot) {
        EFI_SIMPLE_POINTER_STATE st; int limit = 10; 
        while (limit-- > 0 && mouse_prot->GetState(mouse_prot, &st) == EFI_SUCCESS) {
            rem_x += st.RelativeMovementX; rem_y += st.RelativeMovementY;
            int divider = 10000;
            int dx = rem_x / divider, dy = rem_y / divider;
            rem_x %= divider; rem_y %= divider;
            int mx = (int)AluMouseX + dx, my = (int)AluMouseY + dy;
            if (mx < 0) mx = 0; if (mx >= (int)AluScreenWidth) mx = (int)AluScreenWidth - 1;
            if (my < 0) my = 0; if (my >= (int)AluScreenHeight) my = (int)AluScreenHeight - 1;
            AluMouseX = (u32)mx; AluMouseY = (u32)my;
            AluMouseScroll += st.RelativeMovementZ;
            rel_l = st.LeftButton ? 1 : 0; rel_r = st.RightButton ? 1 : 0;
        }
    }
    
    if (abs_mouse_prot && abs_mouse_prot->Mode) {
        EFI_ABSOLUTE_POINTER_STATE ast; int limit = 10;
        while (limit-- > 0 && abs_mouse_prot->GetState(abs_mouse_prot, &ast) == EFI_SUCCESS) {
            u64 minX = abs_mouse_prot->Mode->AbsoluteMinX, maxX = abs_mouse_prot->Mode->AbsoluteMaxX;
            u64 minY = abs_mouse_prot->Mode->AbsoluteMinY, maxY = abs_mouse_prot->Mode->AbsoluteMaxY;
            if (maxX > minX && maxY > minY) {
                u64 cx = ast.CurrentX < minX ? minX : ast.CurrentX;
                u64 cy = ast.CurrentY < minY ? minY : ast.CurrentY;
                u64 px = (cx - minX) * AluScreenWidth / (maxX - minX);
                u64 py = (cy - minY) * AluScreenHeight / (maxY - minY);
                if (px >= AluScreenWidth) px = AluScreenWidth - 1;
                if (py >= AluScreenHeight) py = AluScreenHeight - 1;
                AluMouseX = (u32)px; AluMouseY = (u32)py;
            }
            abs_l = (ast.ActiveButtons & 1) ? 1 : 0; abs_r = (ast.ActiveButtons & 2) ? 1 : 0;
        }
    }

    if (kb_prot) {
        EFI_KEY_DATA kd; 
        if (kb_prot->ReadKeyStrokeEx(kb_prot, &kd) == EFI_SUCCESS) {
            AluKeyboardChar = (int)kd.Key.UnicodeChar;
            AluKeyboardScanCode = (int)kd.Key.ScanCode;
        }
    }

    AluMouseDown = (rel_l || abs_l); AluMouseRightDown = (rel_r || abs_r);
    AluMouseClick = (AluMouseDown && !prev_mouse_down);
    AluMouseRightClick = (AluMouseRightDown && !prev_right_down);
    g_raw_click = AluMouseClick;
    g_frame++;
    Alu__WinUpdate();
}

/* ───────────────────────── 그리기 ───────────────────────── */
void Alu_Begin(u32 color) { 
    Alu__ResetClip(); g_ctx = -1; g_ctx_custom = 0; g_track = 0;
    u64 color64 = ((u64)color << 32) | color; u64 total_pixels = (u64)fb_stride * AluScreenHeight; u64* buf64 = (u64*)back_buffer;
    for (u64 i = 0; i < total_pixels / 2; i++) buf64[i] = color64;
    if (total_pixels % 2) back_buffer[total_pixels - 1] = color;
}
void Alu_End(void) { 
    for (u32 y = 0; y < AluScreenHeight; y++) memcpy(&fb_ptr[y * fb_stride], &back_buffer[y * fb_stride], AluScreenWidth * 4);
    if(g_bs) g_bs->Stall(1000); 
}

void Alu_DrawPixel(int x, int y, u32 c) {
    if (g_track && y + 1 > g_track_max) g_track_max = y + 1;
    if (x < g_cx0 || x >= g_cx1 || y < g_cy0 || y >= g_cy1) return;
    u8 a = (u8)((c >> 24) & 0xFF); if (a == 0) return;
    if (a == 255) { back_buffer[(u64)y * fb_stride + x] = c; return; }
    u32 bg = back_buffer[(u64)y * fb_stride + x];
    u8 r1 = (u8)((c >> 16) & 0xFF), g1 = (u8)((c >> 8) & 0xFF), b1 = (u8)(c & 0xFF);
    u8 r2 = (u8)((bg >> 16) & 0xFF), g2 = (u8)((bg >> 8) & 0xFF), b2 = (u8)(bg & 0xFF);
    back_buffer[(u64)y * fb_stride + x] = (0xFF << 24) | (((r1*a + r2*(255-a))/255)<<16) | (((g1*a + g2*(255-a))/255)<<8) | ((b1*a + b2*(255-a))/255);
}
void Alu_DrawRect(int x, int y, int w, int h, u32 c) {
    if (w <= 0 || h <= 0) return;
    if (g_track && y + h > g_track_max) g_track_max = y + h;
    int x0 = x, y0 = y, x1 = x + w, y1 = y + h;
    if (x0 < g_cx0) x0 = g_cx0; if (y0 < g_cy0) y0 = g_cy0;
    if (x1 > g_cx1) x1 = g_cx1; if (y1 > g_cy1) y1 = g_cy1;
    if (x0 >= x1 || y0 >= y1) return;
    u8 a = (u8)((c >> 24) & 0xFF); if (a == 0) return;
    if (a == 255) { for (int yy = y0; yy < y1; yy++) { u32* row = &back_buffer[(u64)yy * fb_stride]; for (int xx = x0; xx < x1; xx++) row[xx] = c; } return; }
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) Alu_DrawPixel(xx, yy, c);
}
void Alu_DrawRoundedRect(int x, int y, int w, int h, int r, u32 c) {
    for(int i=0; i<h; i++) for(int j=0; j<w; j++) {
        if((i<r && j<r && (r-i)*(r-i)+(r-j)*(r-j)>r*r) || (i<r && j>w-r && (r-i)*(r-i)+(j-(w-r))*(j-(w-r))>r*r) || (i>h-r && j<r && (i-(h-r))*(i-(h-r))+(r-j)*(r-j)>r*r) || (i>h-r && j>w-r && (i-(h-r))*(i-(h-r))+(j-(w-r))*(j-(w-r))>r*r)) continue;
        Alu_DrawPixel(x+j, y+i, c);
    }
}
void Alu_DrawCircle(int cx, int cy, int r, u32 c) { for(int y=-r; y<=r; y++) for(int x=-r; x<=r; x++) if(x*x+y*y <= r*r) Alu_DrawPixel(cx+x, cy+y, c); }
void Alu_DrawLine(int x0, int y0, int x1, int y1, u32 color) { 
    int dx = (int)efi_fabs((float)(x1 - x0)), dy = (int)efi_fabs((float)(y1 - y0)); int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1; int err = (dx > dy ? dx : -dy) / 2, e2; 
    for(;;) { Alu_DrawPixel(x0, y0, color); if (x0 == x1 && y0 == y1) break; e2 = err; if (e2 > -dx) { err -= dy; x0 += sx; } if (e2 < dy) { err += dx; y0 += sy; } } 
}

void Alu_ChangeFont(const char* path) {
    CHAR16 w_path[256]; memset(w_path, 0, 256 * 2);
    for(int i=0; i<255; i++) { w_path[i] = (u8)path[i]; if(!path[i]) break; }
    EFI_GUID sfsp_guid = {0x964e5b22, 0x6459, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *FS; EFI_FILE_PROTOCOL *Root, *File;
    if (g_bs->LocateProtocol(&sfsp_guid, 0, (void**)&FS) == EFI_SUCCESS) {
        if (FS->OpenVolume(FS, &Root) == EFI_SUCCESS) {
            if (Root->Open(Root, &File, w_path, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) {
                u8 info_buf[512]; UINTN info_sz = 512; EFI_GUID InfoGuid = { 0x09576e92, 0x6d3f, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b} };
                if (File->GetInfo(File, &InfoGuid, &info_sz, info_buf) == EFI_SUCCESS) {
                    u32 size = (u32)((EFI_FILE_INFO*)info_buf)->FileSize; u8* buffer = (u8*)efi_malloc(size);
                    if (buffer) {
                        UINTN rsz = size; File->Read(File, &rsz, buffer);
                        Alu__ClearGlyphCache();
                        stbtt_InitFont(&global_font, buffer, stbtt_GetFontOffsetForIndex(buffer,0)); font_loaded = 1;
                    }
                } File->Close(File);
            } Root->Close(Root);
        }
    }
}

void Alu_DrawString(int x, int y, const char* s, u32 color, int scale) {
    if (!font_loaded || !s) return;
    int start_x = x, asc = Alu__Ascent(scale);
    while (*s) {
        if (*s == '\n') { y += (int)(scale * 1.2f); x = start_x; s++; continue; }
        if (*s == '\r') { s++; continue; }
        u32 c = DecodeUTF8(&s); if (c == 0U) break;
        x += Alu__DrawGlyph(x, y + asc, c, color, scale);
    }
}

int Alu_GetTextWidth(const char* s, int scale) {
    if (!font_loaded || !s) return 0;
    int w = 0;
    while (*s) {
        if (*s == '\n') break;
        u32 c = DecodeUTF8(&s); if (c == 0U) break;
        w += Alu__GlyphAdv(c, scale);
    }
    return w;
}

// 자동 줄바꿈 텍스트 배치. 그리기 / 커서 좌표 계산 / 클릭 위치→커서 를 한 함수로.
// 리턴값 = 전체 텍스트 높이
static int Alu__TextFlow(const char* s, int ox, int oy, int wrap_w, int scale, u32 color, int draw,
                         int caret, int* cx, int* cy, int hx, int hy, int* hit) {
    int lh = (int)(scale * 1.2f);
    int asc = (draw && font_loaded) ? Alu__Ascent(scale) : 0;
    int x = 0, y = 0, i = 0, found = 0;
    if (hy < 0) hy = 0;
    if (hit) *hit = -1;
    if (cx) { *cx = 0; *cy = 0; }
    for (;;) {
        u32 c = 0; int next = i;
        if (s[i]) { const char* p = s + i; c = DecodeUTF8(&p); next = (int)(p - s); if (next <= i) next = i + 1; }
        int adv = 0;
        if (c && c != '\n' && c != '\r') {
            adv = Alu__GlyphAdv(c, scale);
            if (wrap_w > 0 && x > 0 && x + adv > wrap_w) {
                if (hit && !found && hy >= y && hy < y + lh) { *hit = i; found = 1; }
                y += lh; x = 0;
            }
        }
        if (i == caret && cx) { *cx = x; *cy = y; }
        if (!c) { if (hit && !found) *hit = i; break; }
        if (c == '\n') {
            if (hit && !found && hy >= y && hy < y + lh) { *hit = i; found = 1; }
            y += lh; x = 0; i = next; continue;
        }
        if (c == '\r') { i = next; continue; }
        if (hit && !found && hy >= y && hy < y + lh && hx < x + adv / 2) { *hit = i; found = 1; }
        if (draw && oy + y + lh > g_cy0 && oy + y < g_cy1) Alu__DrawGlyph(ox + x, oy + y + asc, c, color, scale);
        x += adv; i = next;
    }
    return y + lh;
}

/* ───────────────────────── 위젯 ───────────────────────── */
int Alu_Button(int x, int y, int w, int h, const char* text, u32 color) {
    int hov = Alu__Hit(x, y, w, h);
    Alu_DrawRoundedRect(x, y, w, h, 6, hov ? 0xFF42A5F5 : color); 
    int t_w = Alu_GetTextWidth(text, 16); 
    Alu_DrawString(x + (w/2) - (t_w/2), y + (h/2) - (16/2), text, COLOR_WHITE, 16);
    if (hov && AluMouseClick) { AluMouseClick = 0; g_raw_click = 0; return 1; }
    return 0;
}
void Alu_ButtonCb(int x, int y, int w, int h, const char* text, u32 color, void (*callback)(void)) {
    if (Alu_Button(x, y, w, h, text, color)) { if (callback) callback(); }
}

int Alu_TextButton(int x, int y, const char* text, u32 color, u32 hover_color) {
    int w = Alu_GetTextWidth(text, 16);
    int hov = Alu__Hit(x, y, w, 21);
    Alu_DrawString(x, y, text, hov ? hover_color : color, 16);
    if (hov && AluMouseClick) { AluMouseClick = 0; g_raw_click = 0; return 1; }
    return 0;
}
void Alu_TextButtonCb(int x, int y, const char* text, u32 color, u32 hover_color, void (*callback)(void)) {
    if (Alu_TextButton(x, y, text, color, hover_color)) { if (callback) callback(); }
}

int Alu_ImageButton(int x, int y, int w, int h, const char* path) {
    int hov = Alu__Hit(x, y, w, h);
    Alu_DrawBMP(x, y, path); 
    if (hov) {
        Alu_DrawRect(x, y, w, h, 0x44FFFFFF); 
        if (AluMouseClick) { AluMouseClick = 0; g_raw_click = 0; return 1; }
    }
    return 0;
}
void Alu_ImageButtonCb(int x, int y, int w, int h, const char* path, void (*callback)(void)) {
    if (Alu_ImageButton(x, y, w, h, path)) { if (callback) callback(); }
}

static int* g_slider_active = 0;
void Alu_Slider(int x, int y, int w, int* val, int max_val) {
    if (!val || max_val <= 0 || w <= 0) return;
    int hov = Alu__Hit(x - 8, y - 8, w + 16, 22);
    if (hov && g_raw_click) { g_slider_active = val; if (g_ctx >= 0) g_capture = g_ctx; AluMouseClick = 0; g_raw_click = 0; }
    if (g_slider_active == val) {
        if (!AluMouseDown) g_slider_active = 0;
        else *val = (int)((long long)((int)AluMouseX - x) * max_val / w);
    }
    if (*val < 0) *val = 0; if (*val > max_val) *val = max_val;
    int kx = x + (int)((long long)(*val) * w / max_val);
    Alu_DrawRoundedRect(x, y, w, 6, 3, 0xFFBDBDBD);
    if (kx - x > 6) Alu_DrawRoundedRect(x, y, kx - x, 6, 3, COLOR_BLUE);
    Alu_DrawCircle(kx, y + 3, 9, (hov || g_slider_active == val) ? 0xFF1976D2 : COLOR_BLUE);
}

/* ───────────────────────── 파일 ───────────────────────── */
static EFI_GUID g_file_info_guid = { 0x09576e92, 0x6d3f, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b} };
static void Alu__ToW(CHAR16* wp, const char* path) { memset(wp, 0, 512); for (int i = 0; i < 255 && path[i]; i++) wp[i] = (u8)path[i]; }

EFI_FILE_PROTOCOL* Alu_GetRootDir() {
    EFI_GUID sfsp_guid = {0x964e5b22, 0x6459, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *FS; EFI_FILE_PROTOCOL *Root = 0;
    if (g_bs && g_bs->LocateProtocol(&sfsp_guid, 0, (void**)&FS) == EFI_SUCCESS) { FS->OpenVolume(FS, &Root); } return Root;
}

void Alu_FileWrite(const char* path, const char* data) {
    if (!path || !path[0]) return;
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *File;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE, 0) == EFI_SUCCESS) File->Delete(File);
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE|EFI_FILE_MODE_CREATE, 0) == EFI_SUCCESS) {
        UINTN sz = (UINTN)efi_strlen(data); File->Write(File, &sz, (void*)data); File->Close(File);
    } Root->Close(Root);
}

void Alu_FileRead(const char* path, char* buf, int max_len) {
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *File;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) {
        UINTN sz = (UINTN)(max_len - 1); File->Read(File, &sz, buf); buf[sz] = 0; File->Close(File);
    } Root->Close(Root);
}

char* Alu_FileReadAll(const char* path, int* out_len) {
    if (out_len) *out_len = 0;
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if (!Root) return 0;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *File; char* buf = 0;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) {
        u8 ib[1024]; UINTN isz = sizeof(ib);
        if (File->GetInfo(File, &g_file_info_guid, &isz, ib) == EFI_SUCCESS) {
            UINTN sz = (UINTN)((EFI_FILE_INFO*)ib)->FileSize;
            buf = (char*)efi_malloc((u64)sz + 1);
            if (buf) { File->Read(File, &sz, buf); buf[sz] = 0; if (out_len) *out_len = (int)sz; }
        }
        File->Close(File);
    }
    Root->Close(Root);
    return buf;
}
void Alu_GetClip(int* x0, int* y0, int* x1, int* y1) { *x0 = g_cx0; *y0 = g_cy0; *x1 = g_cx1; *y1 = g_cy1; }
int Alu_HoverOverride = -1;
int Alu_WindowHovered(void) { return Alu_HoverOverride >= 0 ? Alu_HoverOverride : 1; }

void Alu_FileDelete(const char* path) {
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *File;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE, 0) == EFI_SUCCESS) File->Delete(File);
    Root->Close(Root);
}

void Alu_FileRename(const char* old_path, const char* new_path) {
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    CHAR16 wp[256]; Alu__ToW(wp, old_path);
    EFI_FILE_PROTOCOL *File;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE, 0) == EFI_SUCCESS) {
        u8 ib[1024]; UINTN isz = sizeof(ib);
        if (File->GetInfo(File, &g_file_info_guid, &isz, ib) == EFI_SUCCESS) {
            EFI_FILE_INFO* info = (EFI_FILE_INFO*)ib;
            CHAR16* fn = info->FileName; int n = 0;
            while (new_path[n] && n < 200) { fn[n] = (u8)new_path[n]; n++; } fn[n] = 0;
            info->Size = (u64)((u8*)&fn[n + 1] - ib);
            UINTN sz = (UINTN)info->Size; File->SetInfo(File, &g_file_info_guid, &sz, ib);
        }
        File->Close(File);
    } Root->Close(Root);
}

void Alu_MakeDir(const char* path) {
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *File;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE|EFI_FILE_MODE_CREATE, EFI_FILE_DIRECTORY) == EFI_SUCCESS) File->Close(File);
    Root->Close(Root);
}

int Alu_IsDir(const char* path) {
    if (!path || !path[0]) return 0;
    if (path[0] == '\\' && path[1] == 0) return 1;
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return 0;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *File; int r = 0;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) {
        u8 ib[512]; UINTN isz = sizeof(ib);
        if (File->GetInfo(File, &g_file_info_guid, &isz, ib) == EFI_SUCCESS) r = (((EFI_FILE_INFO*)ib)->Attribute & EFI_FILE_DIRECTORY) ? 1 : 0;
        File->Close(File);
    }
    Root->Close(Root);
    return r;
}

void Alu_GetFileList(const char* path, char names[32][64], int is_dir[32], int* count) {
    *count = 0; EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *Dir;
    if (Root->Open(Root, &Dir, wp, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) {
        u8 buffer[512];
        while (*count < 32) {
            UINTN rsz = sizeof(buffer); if (Dir->Read(Dir, &rsz, buffer) != EFI_SUCCESS || rsz == 0) break;
            EFI_FILE_INFO *info = (EFI_FILE_INFO*)buffer;
            if (info->FileName[0] == '.') continue; 
            int i=0; while(info->FileName[i] && i<63) { names[*count][i] = (char)info->FileName[i]; i++; } names[*count][i] = 0;
            is_dir[*count] = (info->Attribute & EFI_FILE_DIRECTORY) ? 1 : 0;
            (*count)++;
        } Dir->Close(Dir);
    } Root->Close(Root);
}

void Alu_DrawBMP(int x, int y, const char* path) {
    CHAR16 wp[256]; Alu__ToW(wp, path);
    EFI_FILE_PROTOCOL *Root = Alu_GetRootDir(); if(!Root) return;
    EFI_FILE_PROTOCOL *File;
    if (Root->Open(Root, &File, wp, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) {
        u8 info_buf[512]; UINTN info_sz = 512;
        if (File->GetInfo(File, &g_file_info_guid, &info_sz, info_buf) == EFI_SUCCESS) {
            u32 sz = (u32)((EFI_FILE_INFO*)info_buf)->FileSize; u8* bmp = (u8*)efi_malloc(sz);
            if (bmp) {
                UINTN rsz = sz; File->Read(File, &rsz, bmp);
                if (bmp[0] == 'B' && bmp[1] == 'M') {
                    u32 off = bmp[10]|(bmp[11]<<8)|(bmp[12]<<16)|(bmp[13]<<24);
                    int w = bmp[18]|(bmp[19]<<8)|(bmp[20]<<16)|(bmp[21]<<24);
                    int h = bmp[22]|(bmp[23]<<8)|(bmp[24]<<16)|(bmp[25]<<24);
                    int bpp = bmp[28]|(bmp[29]<<8); int top_down = (h < 0); if(h < 0) h = -h;
                    if (bpp == 24 || bpp == 32) {
                        int r_sz = ((w * (bpp / 8)) + 3) & ~3;
                        for (int cy = 0; cy < h; cy++) {
                            int sy = top_down ? cy : (h - 1 - cy);
                            u8* row = &bmp[off + sy * r_sz];
                            for (int cx = 0; cx < w; cx++) {
                                u32 col = 0xFF000000 | (row[cx*(bpp/8)+2]<<16) | (row[cx*(bpp/8)+1]<<8) | row[cx*(bpp/8)];
                                Alu_DrawPixel(x + cx, y + cy, col);
                            }
                        }
                    }
                } efi_free(bmp);
            }
        } File->Close(File);
    } Root->Close(Root);
}

/* ───────────────────────── 기본 앱 ───────────────────────── */
int Alu_FM_Open = 0; 
int Alu_Notepad_Open = 0;
int Alu_ImgViewer_Open = 0;
int Alu_CMD_Open = 0;

static char notepad_path[256] = {0};
static char notepad_buffer[4096] = {0}; 
static int is_korean_mode = 0; 
static int np_cur = 0, np_scroll = 0, np_sb_drag = 0, np_sb_grab = 0, np_focus_req = 0;
static unsigned int np_blink = 0;

static char imgviewer_path[256] = {0};
static int img_scroll = 0, img_sb_drag = 0, img_sb_grab = 0, img_content_h = 0;

static int fm_needs_refresh = 1;

static char cmd_path[256] = "\\";
#define CMD_MAX_LINES 200
static char cmd_history[CMD_MAX_LINES][128];
static int cmd_line_count = 0;
static char cmd_input[128] = {0};
static int cmd_scroll = 0, cmd_sb_drag = 0, cmd_sb_grab = 0, cmd_stick = 1, cmd_korean = 0, cmd_focus_req = 0;

static void Alu__OpenNotepad(const char* path) {
    Alu__StrCpy(notepad_path, path, 256);
    memset(notepad_buffer, 0, sizeof(notepad_buffer));
    Alu_FileRead(notepad_path, notepad_buffer, sizeof(notepad_buffer));
    np_cur = 0; np_scroll = 0; Alu_Notepad_Open = 1; np_focus_req = 1; g_ime_compose = 0;
}
static int Alu__IsBMP(const char* n) {
    int l = (int)efi_strlen(n); if (l < 4) return 0;
    char a = n[l-3], b = n[l-2], c = n[l-1];
    return n[l-4] == '.' && (a == 'b' || a == 'B') && (b == 'm' || b == 'M') && (c == 'p' || c == 'P');
}

static void CMD_Print(const char* str) {
    if (cmd_line_count >= CMD_MAX_LINES) {
        for (int i = 0; i < CMD_MAX_LINES - 1; i++) memcpy(cmd_history[i], cmd_history[i + 1], 128);
        cmd_line_count = CMD_MAX_LINES - 1;
    }
    Alu__StrCpy(cmd_history[cmd_line_count], str, 128);
    cmd_line_count++; cmd_stick = 1;
}

void Alu_DrawFolderIcon(int x, int y) {
    u32 fc = 0xFF64B5F6; Alu_DrawRoundedRect(x, y, 18, 12, 3, fc); Alu_DrawRoundedRect(x, y + 8, 48, 32, 4, fc);
}
void Alu_DrawFileIcon(int x, int y) {
    Alu_DrawRect(x + 8, y, 32, 40, 0xFFE0E0E0); Alu_DrawRect(x + 8, y, 12, 12, 0xFFBDBDBD); 
}

static void CMD_Execute(void) {
    char line[256]; line[0] = 0;
    Alu__StrCat(line, cmd_path, 256); Alu__StrCat(line, "> ", 256); Alu__StrCat(line, cmd_input, 256);
    CMD_Print(line);

    const char* in = cmd_input; while (*in == ' ') in++;
    if (!in[0]) return;
    char up[128]; int ul = 0;
    while (in[ul] && ul < 127) { up[ul] = (in[ul] >= 'a' && in[ul] <= 'z') ? (char)(in[ul] - 32) : in[ul]; ul++; }
    up[ul] = 0;
    char tmp[256];

    if (StrStartsWith(up, "HELP")) {
        CMD_Print("VER, DIR/LS, CLS, CD <dir|..|\\>, MD <dir>, NEW <file>");
        CMD_Print("EDIT <file>, DEL <file>, HELP   (PgUp/PgDn: scroll)");
    }
    else if (StrStartsWith(up, "VER")) {
        tmp[0] = 0; Alu__StrCat(tmp, "OS: ", 256); Alu__StrCat(tmp, Alu_OS_Name, 256); Alu__StrCat(tmp, " (Kernel: AluOS.h)", 256);
        CMD_Print(tmp);
    }
    else if (StrStartsWith(up, "DIR") || StrStartsWith(up, "LS")) {
        static char fnames[32][64]; static int dirs[32]; int count = 0;
        Alu_GetFileList(cmd_path, fnames, dirs, &count);
        for (int i = 0; i < count; i++) {
            tmp[0] = 0; if (dirs[i]) Alu__StrCat(tmp, "[DIR] ", 256);
            Alu__StrCat(tmp, fnames[i], 256); CMD_Print(tmp);
        }
        if (count == 0) CMD_Print("(empty)");
    }
    else if (StrStartsWith(up, "CLS")) { cmd_line_count = 0; cmd_scroll = 0; }
    else if (Alu__StrEq(up, "CD")) CMD_Print(cmd_path);
    else if (StrStartsWith(up, "CD ")) {
        const char* arg = in + 3; while (*arg == ' ') arg++;
        if (arg[0] == '.' && arg[1] == '.') { Alu__PathParent(cmd_path); }
        else if (arg[0] == '\\' && arg[1] == 0) { cmd_path[0] = '\\'; cmd_path[1] = 0; }
        else {
            if (arg[0] == '\\') Alu__StrCpy(tmp, arg, 256); else Alu__JoinPath(tmp, 256, cmd_path, arg);
            if (Alu_IsDir(tmp)) Alu__StrCpy(cmd_path, tmp, 256);
            else CMD_Print("The system cannot find the path specified.");
        }
    }
    else if (StrStartsWith(up, "MD ") || StrStartsWith(up, "MKDIR ")) {
        const char* arg = in + (StrStartsWith(up, "MD ") ? 3 : 6); while (*arg == ' ') arg++;
        Alu__JoinPath(tmp, 256, cmd_path, arg); Alu_MakeDir(tmp); fm_needs_refresh = 1;
        CMD_Print("Directory created.");
    }
    else if (StrStartsWith(up, "NEW ") || StrStartsWith(up, "TOUCH ")) {
        const char* arg = in + (StrStartsWith(up, "NEW ") ? 4 : 6); while (*arg == ' ') arg++;
        Alu__JoinPath(tmp, 256, cmd_path, arg); Alu_FileWrite(tmp, ""); fm_needs_refresh = 1;
        CMD_Print("File created.");
    }
    else if (StrStartsWith(up, "EDIT ") || StrStartsWith(up, "READ ")) {
        const char* arg = in + 5; while (*arg == ' ') arg++;
        Alu__JoinPath(tmp, 256, cmd_path, arg); Alu__OpenNotepad(tmp);
        CMD_Print("Opened in Notepad.");
    }
    else if (StrStartsWith(up, "DEL ") || StrStartsWith(up, "RM ")) {
        const char* arg = in + (StrStartsWith(up, "DEL ") ? 4 : 3); while (*arg == ' ') arg++;
        Alu__JoinPath(tmp, 256, cmd_path, arg); Alu_FileDelete(tmp); fm_needs_refresh = 1;
        CMD_Print("Deleted.");
    }
    else CMD_Print("Bad command or file name. (HELP)");
}

void Alu_CMD(int init_x, int init_y, int w, int h) {
    int idx = Alu__WinGet("##cmd", init_x, init_y, w, h); if (idx < 0) return;
    AluWinState* s = &g_wins[idx];
    if (cmd_focus_req && Alu_CMD_Open) { g_focus = idx; cmd_focus_req = 0; }
    if (!Alu__WinFrame(idx, cmd_korean ? "Terminal [KO]" : "Terminal", &Alu_CMD_Open, 50, 0xFF000000, 0xFF333333, 0)) return;
    int x = s->x, y = s->y; w = s->w; h = s->h;
    int focused = (g_focus == idx);

    int vx = x + 10, vy = y + ALU_TITLE_H + 6, vw = w - 20 - ALU_SB_W - 4, vh = h - ALU_TITLE_H - 12;

    if (focused) {
        if (AluKeyboardScanCode == SCAN_PAGE_UP) { cmd_stick = 0; cmd_scroll -= vh - 20; }
        else if (AluKeyboardScanCode == SCAN_PAGE_DOWN) { cmd_scroll += vh - 20; }
        else if (AluKeyboardChar || AluKeyboardScanCode == SCAN_F2) { Alu_ProcessInput(cmd_input, 128, &cmd_korean); cmd_stick = 1; }
        int il = (int)efi_strlen(cmd_input);
        if (il > 0 && cmd_input[il - 1] == '\n') { cmd_input[il - 1] = 0; CMD_Execute(); cmd_input[0] = 0; }
    }

    int content_h = (cmd_line_count + 1) * 20 + 10;
    int maxs = content_h - vh; if (maxs < 0) maxs = 0;
    if (cmd_stick) cmd_scroll = maxs;
    Alu__WheelScroll(idx, &cmd_scroll, ALU_SCROLL_STEP);
    Alu__Scrollbar(x + w - ALU_SB_W - 4, vy, vh, vh, content_h, &cmd_scroll, &cmd_sb_drag, &cmd_sb_grab, idx);
    cmd_stick = (cmd_scroll >= maxs);

    Alu_PushClip(vx, vy, vw, vh);
    for (int i = 0; i < cmd_line_count; i++) {
        int ly = vy + 4 + i * 20 - cmd_scroll;
        if (ly + 20 < vy || ly > vy + vh) continue;
        Alu_DrawString(vx, ly, cmd_history[i], COLOR_GRAY, 16);
    }
    char prompt[400]; prompt[0] = 0;
    Alu__StrCat(prompt, cmd_path, 400); Alu__StrCat(prompt, "> ", 400); Alu__StrCat(prompt, cmd_input, 400);
    if (focused && ((g_frame / 30) % 2 == 0)) Alu__StrCat(prompt, "_", 400);
    Alu_DrawString(vx, vy + 4 + cmd_line_count * 20 - cmd_scroll, prompt, COLOR_WHITE, 16);
    Alu_PopClip();

    Alu__WinEndInternal();
}

void Alu_FileManager(int init_x, int init_y, int w, int h) {
    int idx = Alu__WinGet("##fm", init_x, init_y, w, h); if (idx < 0) return;
    AluWinState* s = &g_wins[idx];

    static char current_path[256] = "\\";
    static char files[32][64]; static int is_dir[32]; static int file_count = 0;
    static int selected_idx = -1;
    static int fm_scroll = 0, fm_sb_drag = 0, fm_sb_grab = 0;
    static char title[300];

    if (Alu_FM_Open && fm_needs_refresh) { Alu_GetFileList(current_path, files, is_dir, &file_count); selected_idx = -1; fm_needs_refresh = 0; }

    title[0] = 0; Alu__StrCat(title, "Path: ", 300); Alu__StrCat(title, current_path, 300);
    if (!Alu__WinFrame(idx, title, &Alu_FM_Open, 390, 0xFF323232, 0xFF252525, 0)) return;
    int x = s->x, y = s->y; w = s->w; h = s->h;
    char tmp[256];

    if (Alu_Button(x + w - 380, y + 5, 70, 30, "CMD", 0xFF000000)) {
        Alu__StrCpy(cmd_path, current_path, 256); Alu_CMD_Open = 1; cmd_focus_req = 1;
    }
    if (Alu_Button(x + w - 300, y + 5, 70, 30, "+ Dir", 0xFF4CAF50)) {
        Alu__JoinPath(tmp, 256, current_path, "NewFolder"); Alu_MakeDir(tmp); fm_needs_refresh = 1;
    }
    if (Alu_Button(x + w - 220, y + 5, 70, 30, "+ File", 0xFF2196F3)) {
        Alu__JoinPath(tmp, 256, current_path, "NewText.txt"); Alu_FileWrite(tmp, "Hello Custom OS!"); fm_needs_refresh = 1;
    }
    if (Alu_Button(x + w - 140, y + 5, 80, 30, "Delete", COLOR_PINK)) {
        if (selected_idx >= 0 && selected_idx < file_count) {
            Alu__JoinPath(tmp, 256, current_path, files[selected_idx]); Alu_FileDelete(tmp); fm_needs_refresh = 1;
        }
    }

    Alu_DrawRect(x, y + ALU_TITLE_H, 150, h - ALU_TITLE_H - 8, 0xFF282828);
    if (Alu_Button(x + 10, y + 50, 130, 30, "Home (Root)", 0xFF424242)) { current_path[0] = '\\'; current_path[1] = 0; fm_needs_refresh = 1; fm_scroll = 0; }
    if (Alu_Button(x + 10, y + 90, 130, 30, "Up (..)", 0xFF424242)) { Alu__PathParent(current_path); fm_needs_refresh = 1; fm_scroll = 0; }

    int gx = x + 150, gy = y + ALU_TITLE_H, gw = w - 150 - ALU_SB_W - 6, gh = h - ALU_TITLE_H - 6;
    int col_count = (gw - 20) / 100; if (col_count < 1) col_count = 1;
    int rows = (file_count + col_count - 1) / col_count;
    int content_h = rows * 100 + 30;

    Alu__WheelScroll(idx, &fm_scroll, ALU_SCROLL_STEP);
    Alu__Scrollbar(x + w - ALU_SB_W - 4, gy + 4, gh - 8, gh, content_h, &fm_scroll, &fm_sb_drag, &fm_sb_grab, idx);

    int clicked = -1;
    Alu_PushClip(gx, gy, gw, gh);
    for (int i = 0; i < file_count; i++) {
        int row = i / col_count, col = i % col_count;
        int item_x = gx + 20 + col * 100, item_y = gy + 20 + row * 100 - fm_scroll;
        if (item_y + 90 < gy || item_y - 10 > gy + gh) continue;

        if (is_dir[i]) Alu_DrawFolderIcon(item_x + 25, item_y); else Alu_DrawFileIcon(item_x + 25, item_y);

        int is_hover = Alu__Hit(item_x, item_y - 5, 90, 80);
        if (selected_idx == i) Alu_DrawRoundedRect(item_x, item_y - 5, 90, 80, 5, 0x44FFFFFF);
        else if (is_hover) Alu_DrawRoundedRect(item_x, item_y - 5, 90, 80, 5, 0x22FFFFFF);

        Alu_PushClip(item_x, item_y - 5, 90, 80);
        Alu_DrawString(item_x + 6, item_y + 50, files[i], COLOR_WHITE, 14);
        Alu_PopClip();

        if (is_hover && AluMouseClick) { AluMouseClick = 0; g_raw_click = 0; clicked = i; }
    }
    Alu_PopClip();

    if (clicked >= 0) {
        selected_idx = clicked;
        Alu__JoinPath(tmp, 256, current_path, files[clicked]);
        if (is_dir[clicked]) { Alu__StrCpy(current_path, tmp, 256); fm_needs_refresh = 1; fm_scroll = 0; }
        else if (Alu__IsBMP(files[clicked])) { Alu__StrCpy(imgviewer_path, tmp, 256); img_scroll = 0; Alu_ImgViewer_Open = 1; }
        else Alu__OpenNotepad(tmp);
    }

    Alu__WinEndInternal();
}

void Alu_Notepad(int init_x, int init_y, int w, int h) {
    int idx = Alu__WinGet("##notepad", init_x, init_y, w, h); if (idx < 0) return;
    AluWinState* s = &g_wins[idx];
    if (np_focus_req && Alu_Notepad_Open) { g_focus = idx; np_focus_req = 0; }
    if (!Alu__WinFrame(idx, notepad_path[0] ? notepad_path : "Untitled", &Alu_Notepad_Open, 260, 0xFF2D2D2D, 0xFF1E1E1E, 0)) return;
    int x = s->x, y = s->y; w = s->w; h = s->h;
    const int scale = 16; int lh = (int)(scale * 1.2f);
    int focused = (g_focus == idx);
    char* buf = notepad_buffer;

    if (Alu_Button(x + w - 250, y + 5, 50, 30, is_korean_mode ? "KO" : "EN", is_korean_mode ? 0xFF7E57C2 : 0xFF616161)) { is_korean_mode = !is_korean_mode; g_ime_compose = 0; }
    if (Alu_Button(x + w - 190, y + 5, 60, 30, "Save", 0xFF4CAF50)) { if (notepad_path[0]) { Alu_FileWrite(notepad_path, buf); fm_needs_refresh = 1; } }
    if (Alu_Button(x + w - 120, y + 5, 60, 30, "Clear", 0xFFFF9800)) { memset(buf, 0, sizeof(notepad_buffer)); np_cur = 0; np_scroll = 0; g_ime_compose = 0; }

    int ax = x + 10, ay = y + 50, aw = w - 20 - ALU_SB_W - 6, ah = h - 60;
    int tx = ax + 6, wrap = aw - 12;
    int len = (int)efi_strlen(buf);
    if (np_cur > len) np_cur = len; if (np_cur < 0) np_cur = 0;
    int moved = 0;

    // ── 키보드: 방향키 / Home / End / Delete / PgUp / PgDn / 입력
    if (focused) {
        int sc = AluKeyboardScanCode;
        if (sc == SCAN_LEFT)       { np_cur = Alu__PrevChar(buf, np_cur); moved = 1; g_ime_compose = 0; }
        else if (sc == SCAN_RIGHT) { np_cur = Alu__NextChar(buf, np_cur); moved = 1; g_ime_compose = 0; }
        else if (sc == SCAN_UP || sc == SCAN_DOWN || sc == SCAN_HOME || sc == SCAN_END) {
            int cx = 0, cy = 0, hit = -1;
            Alu__TextFlow(buf, 0, 0, wrap, scale, 0, 0, np_cur, &cx, &cy, 0, 0, 0);
            int hx = cx, hy = cy + lh / 2;
            if (sc == SCAN_UP) hy -= lh;
            if (sc == SCAN_DOWN) hy += lh;
            if (sc == SCAN_HOME) hx = -1;
            if (sc == SCAN_END) hx = 1 << 29;
            Alu__TextFlow(buf, 0, 0, wrap, scale, 0, 0, -1, 0, 0, hx, hy, &hit);
            if (hit >= 0) np_cur = hit;
            moved = 1; g_ime_compose = 0;
        }
        else if (sc == SCAN_DELETE) {
            if (buf[np_cur]) { int n = Alu__NextChar(buf, np_cur); Alu__MemMove(buf + np_cur, buf + n, len - n + 1); }
            moved = 1; g_ime_compose = 0;
        }
        else if (sc == SCAN_PAGE_UP)   np_scroll -= ah - lh;
        else if (sc == SCAN_PAGE_DOWN) np_scroll += ah - lh;
        else if (AluKeyboardChar || sc == SCAN_F2) {
            Alu__EditInput(buf, (int)sizeof(notepad_buffer), &np_cur, &is_korean_mode);
            if (AluKeyboardChar) moved = 1;
        }
    }

    // ── 마우스 클릭으로 커서 이동
    if (g_raw_click && Alu__Hit(ax, ay, aw, ah)) {
        int hit = -1;
        Alu__TextFlow(buf, 0, 0, wrap, scale, 0, 0, -1, 0, 0, (int)AluMouseX - tx, (int)AluMouseY - (ay + 6 - np_scroll), &hit);
        if (hit >= 0) np_cur = hit;
        g_ime_compose = 0; moved = 1; g_raw_click = 0;
    }

    Alu__WheelScroll(idx, &np_scroll, lh * 3);

    int cx = 0, cy = 0;
    int content_h = Alu__TextFlow(buf, 0, 0, wrap, scale, 0, 0, np_cur, &cx, &cy, 0, 0, 0) + 12;
    if (moved) {   // 커서가 화면 밖이면 따라가기
        np_blink = g_frame;
        if (cy < np_scroll) np_scroll = cy;
        if (cy + lh + 12 > np_scroll + ah) np_scroll = cy + lh + 12 - ah;
    }

    Alu_DrawRect(ax, ay, aw, ah, COLOR_WHITE);
    Alu__Scrollbar(ax + aw + 4, ay, ah, ah, content_h, &np_scroll, &np_sb_drag, &np_sb_grab, idx);

    Alu_PushClip(ax, ay, aw, ah);
    int oy = ay + 6 - np_scroll;
    Alu__TextFlow(buf, tx, oy, wrap, scale, COLOR_BLACK, 1, -1, 0, 0, 0, 0, 0);
    if (focused && (((g_frame - np_blink) / 30) % 2 == 0)) Alu_DrawRect(tx + cx, oy + cy + 1, 2, lh - 2, 0xFF1976D2);
    Alu_PopClip();

    Alu__WinEndInternal();
}

void Alu_ImageViewer(int init_x, int init_y, int w, int h) {
    int idx = Alu__WinGet("##img", init_x, init_y, w, h); if (idx < 0) return;
    AluWinState* s = &g_wins[idx];
    if (!Alu__WinFrame(idx, imgviewer_path, &Alu_ImgViewer_Open, 50, 0xFF121212, 0xFF000000, 0)) return;
    int x = s->x, y = s->y; w = s->w; h = s->h;

    int vx = x + 10, vy = y + 45, vw = w - 20 - ALU_SB_W - 4, vh = h - 55;
    Alu__WheelScroll(idx, &img_scroll, ALU_SCROLL_STEP);
    Alu__Scrollbar(x + w - ALU_SB_W - 4, vy, vh, vh, img_content_h, &img_scroll, &img_sb_drag, &img_sb_grab, idx);

    Alu_PushClip(vx, vy, vw, vh);
    g_track = 1; g_track_max = vy - img_scroll;
    Alu_DrawBMP(vx, vy - img_scroll, imgviewer_path);
    g_track = 0; img_content_h = g_track_max - (vy - img_scroll);
    Alu_PopClip();

    Alu__WinEndInternal();
}

void Alu_DrawCursor() {
    Alu__EndActive();
    g_track = 0; Alu__ResetClip();
    static const u8 cur[18][13] = {
        {1,1,0,0,0,0,0,0,0,0,0,0,0}, {1,2,1,0,0,0,0,0,0,0,0,0,0}, {1,2,2,1,0,0,0,0,0,0,0,0,0}, {1,2,2,2,1,0,0,0,0,0,0,0,0},
        {1,2,2,2,2,1,0,0,0,0,0,0,0}, {1,2,2,2,2,2,1,0,0,0,0,0,0}, {1,2,2,2,2,2,2,1,0,0,0,0,0}, {1,2,2,2,2,2,2,2,1,0,0,0,0},
        {1,2,2,2,2,2,2,2,2,1,0,0,0}, {1,2,2,2,2,2,2,2,2,2,1,0,0}, {1,2,2,2,2,2,2,2,2,2,2,1,0}, {1,2,2,2,2,2,2,1,1,1,1,1,1},
        {1,2,2,2,1,2,2,1,0,0,0,0,0}, {1,2,2,1,0,1,2,2,1,0,0,0,0}, {1,2,1,0,0,1,2,2,1,0,0,0,0}, {1,1,0,0,0,0,1,2,2,1,0,0,0},
        {0,0,0,0,0,0,1,2,2,1,0,0,0}, {0,0,0,0,0,0,0,1,1,0,0,0,0}
    };
    for (int i=0; i<18; i++) for (int j=0; j<13; j++) if (cur[i][j]) Alu_DrawPixel(AluMouseX+j+2, AluMouseY+i+2, 0x44000000);
    for (int i=0; i<18; i++) for (int j=0; j<13; j++) { if (cur[i][j] == 1) Alu_DrawPixel(AluMouseX+j, AluMouseY+i, COLOR_BLACK); else if (cur[i][j] == 2) Alu_DrawPixel(AluMouseX+j, AluMouseY+i, COLOR_WHITE); }
}

#endif // ALUOS_IMPLEMENTATION
#endif // ALUOS_H
