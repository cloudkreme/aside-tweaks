// ==WindhawkMod==
// @id              tweaks-for-aside
// @name            Tweaks for Aside
// @description     Ctrl+T to the command bar, Alt-click Peek, interface size, UI font, hide Vault from the Extensions menu.
// @version         2.6.0
// @author          cloudkreme
// @include         Aside.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -ldwrite -ladvapi32 -lcomctl32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Tweaks for Aside
Made for Aside 2.0.2653.51 on Windows x64. Not maintained.
One mod for all native tweaks. Disable the separate "Hide Aside Vault menu entry" mod before using it.
Fully quit Aside (chrome://quit) and reopen it after changing settings.
Assign Ctrl+. to Open command bar at chrome://extensions/shortcuts for the Ctrl+T redirect.
Interface size shrinks or enlarges all of Aside, web pages included. To keep pages the same size,
change Page zoom in chrome://settings/appearance (110% goes with an interface size of 90).
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- enabled: true
  $name: Redirect Ctrl+T
- target: period
  $name: Target shortcut (assign it to Open command bar in chrome://extensions/shortcuts first)
  $options:
  - period: Ctrl+.
  - K: Ctrl+K
  - J: Ctrl+J
  - F8: Ctrl+F8
  - F9: Ctrl+F9
- bypass: true
  $name: Right Ctrl+T keeps the normal New Tab action
- repeat: false
  $name: Repeat while holding T
- logMatch: false
  $name: Log successful redirects for troubleshooting
- altPeek: true
  $name: Alt-click opens Peek
  $description: Alt-click behaves like Shift-click. This replaces the Alt-click download shortcut.
- uiScale: 100
  $name: Interface size (percent)
  $description: 100 is Aside's normal size. Allowed 70 to 150.
- hoverFix: true
  $name: Fix left-edge tab bar hover when the interface is below 100%
- buttonX: 24
  $name: Sidebar button position from the left (at 100%)
- buttonY: 27
  $name: Sidebar button position from the top (at 100%)
- quitOnClose: false
  $name: Closing the last window quits Aside completely
  $description: Off keeps Aside running in the background as usual. Quitting also stops running agent tasks and downloads.
- animationTime: 40
  $name: Animation length (percent of normal)
  $description: Lower is faster. 100 is normal speed, 10 is the fastest. Quit and reopen Aside after changing.
- noTaskbarGap: true
  $name: Remove the gap at the bottom with an auto-hide taskbar
- hideVault: false
  $name: Hide Aside Vault in the Extensions menu
- fontEnabled: true
  $name: Replace the native UI font
  $description: Fully exit and restart Aside after changing this or the font family.
- family: Inter
  $name: Installed font family
  $description: Use the exact Windows family name (up to 31 characters). Fully restart Aside after saving.
*/
// ==/WindhawkModSettings==
#include <initializer_list>
#include <windows.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <atomic>
#include <dwrite_3.h>
#include <shellapi.h>
#include <stddef.h>
#include <wchar.h>

namespace {
wchar_t familyName[LF_FACESIZE] = L"Inter";
using Spi = BOOL (WINAPI*)(UINT, UINT, PVOID, UINT);
using SpiDpi = BOOL (WINAPI*)(UINT, UINT, PVOID, UINT, UINT);
using MakeFont = HFONT (WINAPI*)(const LOGFONTW*);
Spi origSpi = nullptr;
SpiDpi origDpi = nullptr;
MakeFont origFont = nullptr;
volatile LONG sawMetrics = 0, sawFont = 0;

bool BrowserOnly() {
    wchar_t file[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, file, MAX_PATH);
    if (!n || n >= MAX_PATH) return false;
    const wchar_t* slash = wcsrchr(file, L'\\');
    if (_wcsicmp(slash ? slash + 1 : file, L"Aside.exe")) return false;
    int count = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args) return false;
    bool mainProcess = true;
    for (int i = 1; i < count; ++i) {
        if (!_wcsnicmp(args[i], L"--type=", 7) || !_wcsicmp(args[i], L"--type")) {
            mainProcess = false;
            break;
        }
    }
    LocalFree(args);
    return mainProcess;
}

struct Rule { const wchar_t* face; LONG weight; };
constexpr Rule rules[] = {
    {L"Segoe UI", 0}, {L"Segoe UI Variable", 0},
    {L"Segoe UI Variable Text", 0}, {L"Segoe UI Variable Small", 0},
    {L"Segoe UI Variable Display", 0}, {L"Segoe UI Light", 300},
    {L"Segoe UI Semilight", 350}, {L"Segoe UI Semibold", 600},
    {L"Segoe UI Bold", 700}, {L"Segoe UI Black", 900},
    {L"Segoe UI Variable Text Semibold", 600},
    {L"Segoe UI Variable Small Semibold", 600},
    {L"Segoe UI Variable Display Semibold", 600}
};

bool Replace(LOGFONTW& f) {
    for (const auto& rule : rules) {
        if (_wcsnicmp(f.lfFaceName, rule.face, LF_FACESIZE)) continue;
        if (rule.weight && (f.lfWeight == 0 || f.lfWeight == FW_NORMAL))
            f.lfWeight = rule.weight;
        ZeroMemory(f.lfFaceName, sizeof(f.lfFaceName));
        CopyMemory(f.lfFaceName, familyName, sizeof(familyName));
        return true;
    }
    return false;
}


// DirectWrite: match the two family lookup paths used by Skia on Windows.
using Find = HRESULT (STDMETHODCALLTYPE*)(IDWriteFontCollection*, const WCHAR*, UINT32*, BOOL*);
using Match = HRESULT (STDMETHODCALLTYPE*)(IDWriteFontSet4*, const WCHAR*, const DWRITE_FONT_AXIS_VALUE*, UINT32, DWRITE_FONT_SIMULATIONS, IDWriteFontSet4**);
Find originalFind = nullptr;
Match originalMatch = nullptr;
volatile LONG foundFamily = 0, matchedAxes = 0;
bool Eligible(const WCHAR* family) {
    if (!family || (*family != L'S' && *family != L's')) return false;
    for (const auto& r : rules) if (!_wcsicmp(family,r.face)) return true;
    return false;
}
HRESULT STDMETHODCALLTYPE FindUI(IDWriteFontCollection* c, const WCHAR* name, UINT32* index, BOOL* exists) {
    if (index && exists && Eligible(name)) {
        HRESULT hr = originalFind(c,familyName,index,exists);
        if (SUCCEEDED(hr) && *exists) {
            if (!InterlockedExchange(&foundFamily,1)) Wh_Log(L"Aside UI Font: FindFamilyName %s -> %s",name, familyName);
            return hr;
        }
    }
    return originalFind(c,name,index,exists);
}
HRESULT STDMETHODCALLTYPE MatchUI(IDWriteFontSet4* s, const WCHAR* name, const DWRITE_FONT_AXIS_VALUE* axes, UINT32 count, DWRITE_FONT_SIMULATIONS sim, IDWriteFontSet4** out) {
    if (out && Eligible(name)) {
        IDWriteFontSet4* result = nullptr;
        HRESULT hr = originalMatch(s,familyName,axes,count,sim,&result);
        if (SUCCEEDED(hr) && result && result->GetFontCount()) {
            *out = result;
            if (!InterlockedExchange(&matchedAxes,1)) Wh_Log(L"Aside UI Font: GetMatchingFonts %s -> %s", name, familyName);
            return hr;
        }
        if (result) result->Release();
    }
    return originalMatch(s,name,axes,count,sim,out);
}
// Published COM ABI: IDWriteFontCollection::FindFamilyName = slot 5;
// IDWriteFontSet4::GetMatchingFonts = slot 31 (including IUnknown).
template<class I, class F>
bool Bind(I* obj, unsigned slot, F fn, F* orig) {
    void* address = (*reinterpret_cast<void***>(obj))[slot];
#ifdef ASIDE_FONT_TEST
    (void)fn;
    *orig = reinterpret_cast<F>(address);
    return true;
#else
    return Wh_SetFunctionHook(address,reinterpret_cast<void*>(fn),reinterpret_cast<void**>(orig));
#endif
}
bool SetupDW() {
    IDWriteFactory* f = nullptr;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(&f)))) return false;
    IDWriteFontCollection* c = nullptr;
    bool family = false, variable = false;
    if (SUCCEEDED(f->GetSystemFontCollection(&c,FALSE))) {
        UINT32 i = 0; BOOL present = FALSE;
        if (SUCCEEDED(c->FindFamilyName(familyName,&i,&present)) && present) {
            family = Bind(c,5,FindUI,&originalFind);
            IDWriteFactory3* f3 = nullptr;
            if (SUCCEEDED(f->QueryInterface(IID_PPV_ARGS(&f3)))) {
                IDWriteFontSet* set = nullptr;
                if (SUCCEEDED(f3->GetSystemFontSet(&set))) {
                    IDWriteFontSet4* modern = nullptr;
                    if (SUCCEEDED(set->QueryInterface(IID_PPV_ARGS(&modern)))) {
                        variable = Bind(modern,31,MatchUI,&originalMatch);
                        modern->Release();
                    }
                    set->Release();
                }
                f3->Release();
            }
        }
        c->Release();
    }
    f->Release();
    Wh_Log(L"Aside UI Font: DirectWrite family=%d axes=%d",int(family),int(variable));
    return family || variable;
}

// Chromium derives menu text from these fonts and undoes the forced scale, so scale them here too.
int textPercent = 100;
bool swapFamily = false;
thread_local int metricsDepth = 0;

void Adjust(UINT action, UINT bytes, PVOID data) {
    if (!data || action != SPI_GETNONCLIENTMETRICS) return;
    constexpr size_t needed = offsetof(NONCLIENTMETRICSW, lfMessageFont) + sizeof(LOGFONTW);
    auto* m = static_cast<NONCLIENTMETRICSW*>(data);
    if (bytes < needed || m->cbSize < needed) return;
    bool changed = false;
    for (LOGFONTW* f : {&m->lfMessageFont, &m->lfMenuFont, &m->lfStatusFont, &m->lfCaptionFont, &m->lfSmCaptionFont}) {
        if (swapFamily) changed |= Replace(*f);
        if (textPercent != 100) f->lfHeight = MulDiv(f->lfHeight, textPercent, 100);
    }
    if (changed && !InterlockedExchange(&sawMetrics, 1))
        Wh_Log(L"Aside UI Font: replaced native system metrics");
}

BOOL WINAPI OnSpi(UINT action, UINT size, PVOID data, UINT flags) {
    ++metricsDepth;
    BOOL ok = origSpi(action, size, data, flags);
    DWORD last = GetLastError();
    // Only the outermost call adjusts, so nothing is scaled twice.
    if (!--metricsDepth && ok) Adjust(action, size, data);
    SetLastError(last);
    return ok;
}
BOOL WINAPI OnDpi(UINT action, UINT size, PVOID data, UINT flags, UINT dpi) {
    ++metricsDepth;
    BOOL ok = origDpi(action, size, data, flags, dpi);
    DWORD last = GetLastError();
    // Only the outermost call adjusts, so nothing is scaled twice.
    if (!--metricsDepth && ok) Adjust(action, size, data);
    SetLastError(last);
    return ok;
}
HFONT WINAPI OnFont(const LOGFONTW* input) {
    if (!input) return origFont(input);
    LOGFONTW local = *input;
    if (!Replace(local)) return origFont(input);
    if (!InterlockedExchange(&sawFont, 1)) Wh_Log(L"Aside UI Font: matched GDI font request");
    HFONT font = origFont(&local);
    return font ? font : origFont(input);
}

template<class T>
bool Install(HMODULE module, const char* entry, T hook, T* original) {
    FARPROC address = module ? GetProcAddress(module, entry) : nullptr;
    return address && Wh_SetFunctionHook(reinterpret_cast<void*>(address),
        reinterpret_cast<void*>(hook), reinterpret_cast<void**>(original));
}
} // namespace

static BOOL InitFont() {
    PCWSTR value = Wh_GetStringSetting(L"family");
    if (value) {
        bool valid = *value && wcslen(value) < LF_FACESIZE && *value != L'@';
        if (valid) lstrcpynW(familyName, value, LF_FACESIZE);
        Wh_FreeStringSetting(value);
        if (!valid) return FALSE;
    }
    if (Eligible(familyName)) return FALSE;
    LOGFONTW probe{};
    probe.lfHeight = -16;
    lstrcpyW(probe.lfFaceName, familyName);
    HFONT font = CreateFontIndirectW(&probe);
    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ prev = dc && font ? SelectObject(dc, font) : nullptr;
    wchar_t face[LF_FACESIZE]{};
    bool found = prev && prev != HGDI_ERROR && GetTextFaceW(dc, LF_FACESIZE, face) > 0
                 && !_wcsicmp(face, familyName);
    if (prev && prev != HGDI_ERROR) SelectObject(dc, prev);
    if (dc) DeleteDC(dc);
    if (font) DeleteObject(font);
    if (!found) {
        Wh_Log(L"Aside UI Font: Windows could not resolve the selected font; not enabling");
        return FALSE;
    }
    HMODULE user = GetModuleHandleW(L"user32.dll");
    swapFamily = true;
    bool dw = SetupDW();
    bool spi = Install(user, "SystemParametersInfoW", OnSpi, &origSpi);
    bool dpi = Install(user, "SystemParametersInfoForDpi", OnDpi, &origDpi);
    bool gdi = Install(GetModuleHandleW(L"gdi32.dll"), "CreateFontIndirectW", OnFont, &origFont);
    Wh_Log(L"Aside UI Font: SPI=%d DPI=%d GDI=%d", int(spi), int(dpi), int(gdi));
    return dw || spi || dpi || gdi;
}

#include <cwchar>
#include <atomic>
#include <string.h>
#include <initializer_list>
// ---- Hide Aside Vault from the Extensions menu ----
namespace vault {
// CORE-BEGIN
static const char kVaultId[] = "clcdgiameigmljcbkkcbjiljinmfkncl";
static const char kAgentId[] = "fjdhphbdlfjogobdofoaagnlnkoibdge";  // Aside already hides this one.

// The menu's loop over extension IDs, at its "is this a hidden ID?" check:
//   cmp r8, 20h; jne keep; movdqu xmm0, [agentId]; movdqu xmm1, [rdx]
// r8 = ID length, rdx = ID text.
static const BYTE kSite[] = {0x49, 0x83, 0xF8, 0x20, 0x75, 0x31, 0xF3, 0x0F, 0x6F, 0x05};
static const BYTE kSiteTail[] = {0xF3, 0x0F, 0x6F, 0x0A};  // follows the 4-byte address
constexpr int kSkipJumpFromSite = 0x35;  // Aside's own "je skip" for the agent

constexpr int kKeepFromSite = 0x37;

// Where Aside's own check goes to skip a row, read from its jump. Null if it isn't there.
static const BYTE* SkipTarget(const BYTE* site) {
    const BYTE* jump = site + kSkipJumpFromSite;
    if (jump[0] != 0x74) return nullptr;  // je rel8
    return jump + 2 + (signed char)jump[1];
}

static BYTE* Emit(BYTE* p, const void* bytes, size_t n) {
    memcpy(p, bytes, n);
    return p + n;
}

static BYTE* EmitJump(BYTE* p, BYTE condition, const BYTE* to) {  // 0 = jmp, 0x85 = jne
    if (condition) {
        *p++ = 0x0F;
        *p++ = condition;
    } else {
        *p++ = 0xE9;
    }
    INT32 rel = (INT32)(to - (p + 4));
    return Emit(p, &rel, 4);
}

// Adds "skip if the ID is Vault's" in front of Aside's own check. Only r10 and flags change.
static void BuildStub(BYTE* stub, const BYTE* site) {
    static const BYTE cmpLen[] = {0x49, 0x83, 0xF8, 0x20};
    BYTE* p = Emit(stub, cmpLen, 4);
    p = EmitJump(p, 0x85, site + kKeepFromSite);
    BYTE* notVault[4];
    for (int i = 0; i < 4; i++) {
        static const BYTE mov[] = {0x49, 0xBA};  // mov r10, imm64
        p = Emit(p, mov, 2);
        p = Emit(p, kVaultId + 8 * i, 8);
        const BYTE cmp[] = {0x4C, 0x39, 0x52, (BYTE)(8 * i)};  // cmp [rdx+8i], r10
        p = Emit(p, cmp, 4);
        *p++ = 0x75;  // jne notVault
        notVault[i] = p++;
    }
    p = EmitJump(p, 0, SkipTarget(site));
    for (BYTE* fix : notVault) *fix = (BYTE)(p - (fix + 1));
    EmitJump(p, 0, site + 6);  // on to Aside's own check
}

static void BuildSitePatch(BYTE (&patch)[6], const BYTE* site, const BYTE* stub) {
    EmitJump(patch, 0, site);  // placeholder opcode
    INT32 rel = (INT32)(stub - (site + 5));
    memcpy(patch + 1, &rel, 4);
    patch[5] = 0x90;
}
// CORE-END

static BYTE* g_site;
static BYTE g_original[6];
static LONG g_tried;

// The one place in Aside.dll that matches the check, or null.
static BYTE* FindSite(BYTE* base) {
    auto nt = (IMAGE_NT_HEADERS64*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    BYTE* found = nullptr;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, s++) {
        if (strncmp((const char*)s->Name, ".text", 8)) continue;
        BYTE* p = base + s->VirtualAddress;
        BYTE* end = p + s->Misc.VirtualSize - 64;
        for (; p < end && (p = (BYTE*)memchr(p, kSite[0], end - p)); p++) {
            if (memcmp(p, kSite, sizeof kSite) || memcmp(p + 14, kSiteTail, sizeof kSiteTail)) continue;
            // The address in the movdqu must point at the agent's ID.
            const BYTE* id = p + 14 + *(const INT32*)(p + 10);
            if (id < base || id + 16 > base + nt->OptionalHeader.SizeOfImage || memcmp(id, kAgentId, 16)) continue;
            if (!SkipTarget(p) || SkipTarget(p) >= p) continue;  // skipping goes back up the loop
            if (found) return nullptr;
            found = p;
        }
    }
    return found;
}

static BYTE* AllocNear(const BYTE* site) {
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    ULONG_PTR step = info.dwAllocationGranularity;
    ULONG_PTR at = (ULONG_PTR)site & ~(step - 1);
    for (ULONG_PTR distance = step; distance < 0x70000000; distance += step) {
        for (ULONG_PTR address : {at - distance, at + distance}) {
            void* p = VirtualAlloc((void*)address, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (p) return (BYTE*)p;
        }
    }
    return nullptr;
}

static bool WriteCode(BYTE* to, const BYTE* from, size_t n) {
    DWORD old;
    if (!VirtualProtect(to, n, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(to, from, n);
    VirtualProtect(to, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), to, n);
    return true;
}

static void TryPatch() {
    BYTE* base = (BYTE*)GetModuleHandleW(L"Aside.dll");
    if (!base || InterlockedCompareExchange(&g_tried, 1, 0)) return;
    BYTE* site = FindSite(base);
    if (!site) {
        Wh_Log(L"Menu check not found, doing nothing");
        return;
    }
    BYTE* stub = AllocNear(site);
    DWORD old;
    if (!stub) {
        Wh_Log(L"No memory near Aside.dll, doing nothing");
        return;
    }
    BuildStub(stub, site);
    if (!VirtualProtect(stub, 0x1000, PAGE_EXECUTE_READ, &old)) return;
    BYTE patch[6];
    BuildSitePatch(patch, site, stub);
    memcpy(g_original, site, 6);
    if (WriteCode(site, patch, 6)) {
        g_site = site;
        Wh_Log(L"Patched at Aside.dll+0x%X. Reopen the Extensions menu", (unsigned)(site - base));
    } else {
        Wh_Log(L"Could not patch");
    }
}

using LoadLibraryExW_t = decltype(&LoadLibraryExW);
static LoadLibraryExW_t LoadLibraryExW_Original;

static HMODULE WINAPI LoadLibraryExW_Hook(LPCWSTR name, HANDLE file, DWORD flags) {
    HMODULE module = LoadLibraryExW_Original(name, file, flags);
    DWORD error = GetLastError();
    if (module && !g_tried) TryPatch();
    SetLastError(error);
    return module;
}

bool Init() {
    if (GetModuleHandleW(L"Aside.dll")) { TryPatch(); return true; }
    void* load = (void*)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "LoadLibraryExW");
    return Wh_SetFunctionHook(load, (void*)LoadLibraryExW_Hook, (void**)&LoadLibraryExW_Original);
}
void Uninit() { if (g_site) WriteCode(g_site, g_original, 6); }
}
// ---- Left edge hover ----
// Below 100% only the sidebar button still opens the floating tab bar. When the pointer touches the
// left edge, report it as being over that button for a moment.
namespace edge {
bool on=false; int buttonX=0, buttonY=0;
decltype(&GetCursorPos) oldCursor=nullptr;
thread_local ULONGLONG until=0;
thread_local bool armed=true;
thread_local POINT fake{};
BOOL WINAPI Cursor(LPPOINT p){
    if(p&&until&&GetTickCount64()<until){*p=fake;return TRUE;}
    return oldCursor(p);
}
void Apply(MSG* m){
    if(!on||!m||(m->message!=WM_MOUSEMOVE&&m->message!=WM_NCMOUSEMOVE))return;
    HWND root=GetAncestor(m->hwnd,GA_ROOT);
    wchar_t cls[40]{};POINT real{},origin{};RECT client{};
    // Only the main browser window: it has a sizing frame, menus and floating panels do not.
    if(!root||!(GetWindowLongW(root,GWL_STYLE)&WS_THICKFRAME)||
       !GetClassNameW(root,cls,40)||wcscmp(cls,L"Chrome_WidgetWin_1")||
       !oldCursor(&real)||!ClientToScreen(root,&origin)||!GetClientRect(root,&client))return;
    int x=real.x-origin.x,y=real.y-origin.y;
    ULONGLONG now=GetTickCount64();
    if(now>=until){
        if(x>40){armed=true;return;}
        if(!armed||x>3||y<2*buttonY||y>client.bottom)return;
        // The window need not be focused, but it must be what the pointer is really on.
        if(GetAncestor(WindowFromPoint(real),GA_ROOT)!=root)return;
        armed=false;
        until=now+350;
        fake={origin.x+buttonX,origin.y+buttonY};
    }
    m->hwnd=root;
    m->message=WM_MOUSEMOVE;
    m->wParam=0;
    m->lParam=MAKELPARAM(buttonX,buttonY);
}
void Init(){
    int percent=Wh_GetIntSetting(L"uiScale");
    if(!Wh_GetIntSetting(L"hoverFix")||percent<70||percent>=100)return;
    buttonX=MulDiv(Wh_GetIntSetting(L"buttonX"),percent,100);
    buttonY=MulDiv(Wh_GetIntSetting(L"buttonY"),percent,100);
    on=Wh_SetFunctionHook((void*)GetCursorPos,(void*)Cursor,(void**)&oldCursor);

}
}

// ---- Closing the last window quits Aside completely ----
namespace quit {
std::atomic<bool> on{false};
HANDLE stop=nullptr, worker=nullptr;
constexpr wchar_t askTitle[]=L"Quit Aside?";
struct Scan { bool browser=false; HWND any=nullptr; };
BOOL CALLBACK Window(HWND h,LPARAM p){
    DWORD pid=0;GetWindowThreadProcessId(h,&pid);
    wchar_t cls[40]{};
    if(pid!=GetCurrentProcessId()||!GetClassNameW(h,cls,40)||wcsncmp(cls,L"Chrome_WidgetWin_",17))return TRUE;
    auto* s=(Scan*)p;
    s->any=h;
    // Browser windows have a sizing frame; menus, tooltips and hidden helpers do not. Minimized ones still count.
    if(IsWindowVisible(h)&&(GetWindowLongW(h,GWL_STYLE)&WS_THICKFRAME))s->browser=true;
    return TRUE;
}
// The agent engine is a separate process that would otherwise stay behind.
void EndHelpers(){
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(snap==INVALID_HANDLE_VALUE)return;
    DWORD family[64]{GetCurrentProcessId()};int count=1;
    for(int pass=0;pass<3;++pass){
        PROCESSENTRY32W e{sizeof(e)};
        for(BOOL more=Process32FirstW(snap,&e);more;more=Process32NextW(snap,&e)){
            bool child=false,known=false;
            for(int i=0;i<count;++i){child|=family[i]==e.th32ParentProcessID;known|=family[i]==e.th32ProcessID;}
            if(!child||known||count>=64)continue;
            family[count++]=e.th32ProcessID;
            if(_wcsicmp(e.szExeFile,L"aside-daemon.exe")&&_wcsicmp(e.szExeFile,L"aside-memory-engine.exe"))continue;
            if(HANDLE h=OpenProcess(PROCESS_TERMINATE,FALSE,e.th32ProcessID)){TerminateProcess(h,0);CloseHandle(h);}
        }
    }
    CloseHandle(snap);
}
DWORD WINAPI Watch(LPVOID){
    bool seen=false;int empty=0;
    while(WaitForSingleObject(stop,500)==WAIT_TIMEOUT){
        Scan s;EnumWindows(Window,(LPARAM)&s);
        if(s.browser){seen=true;empty=0;continue;}
        if(!on||!seen||++empty<2)continue;
        // Ask once; another window has to open before this can appear again.
        seen=false;empty=0;
        int answer=MessageBoxW(nullptr,L"Quit Aside completely?\n\nRunning agent tasks and downloads will stop.\nNo keeps Aside running in the background.",askTitle,MB_YESNO|MB_ICONQUESTION|MB_TOPMOST|MB_SETFOREGROUND);
        s=Scan{};EnumWindows(Window,(LPARAM)&s);
        if(answer!=IDYES||s.browser||WaitForSingleObject(stop,0)!=WAIT_TIMEOUT)continue;
        Wh_Log(L"Quit: last window closed, ending Aside");
        EndHelpers();
        // The same message Windows sends at sign-out, so Aside saves its session first.
        if(s.any){DWORD_PTR r;SendMessageTimeoutW(s.any,WM_ENDSESSION,TRUE,0,SMTO_ABORTIFHUNG,5000,&r);}
        if(WaitForSingleObject(stop,5000)==WAIT_TIMEOUT){
            Scan again;EnumWindows(Window,(LPARAM)&again);
            if(!again.browser)TerminateProcess(GetCurrentProcess(),0);
        }
        empty=0;
    }
    return 0;
}
void Start(){stop=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(stop)worker=CreateThread(nullptr,0,Watch,nullptr,0,nullptr);}
void Stop(){if(worker){SetEvent(stop);
    // Close a question that is still open so the thread can finish.
    if(HWND box=FindWindowW(L"#32770",askTitle))PostMessageW(box,WM_COMMAND,IDNO,0);WaitForSingleObject(worker,15000);CloseHandle(worker);CloseHandle(stop);}}
}

// ---- No gap at the bottom with an auto-hide taskbar ----
// Aside trims 2 pixels off a maximized window itself; give them back after it has measured.
namespace taskbar {
std::atomic<bool> on{false};
constexpr wchar_t prop[]=L"TFA.Gap";
const UINT detach=RegisterWindowMessageW(L"TFA.Gap.Detach");
LRESULT CALLBACK Proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(m==detach){RemovePropW(h,prop);RemoveWindowSubclass(h,Proc,id);return 0;}
    if(m==WM_NCDESTROY){RemovePropW(h,prop);RemoveWindowSubclass(h,Proc,id);}
    LRESULT result=DefSubclassProc(h,m,w,l);
    if(m==WM_NCCALCSIZE&&on&&IsZoomed(h)){
        RECT* client=w?&reinterpret_cast<NCCALCSIZE_PARAMS*>(l)->rgrc[0]:reinterpret_cast<RECT*>(l);
        MONITORINFO info{sizeof(info)};
        if(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&info)){
            LONG missing=info.rcWork.bottom-client->bottom;
            if(missing>0&&missing<=2)client->bottom=info.rcWork.bottom;
        }
    }
    return result;
}
// Runs on the window's own thread, once per browser window.
void Attach(const MSG* msg){
    if(!on||!msg||!msg->hwnd)return;
    HWND h=GetAncestor(msg->hwnd,GA_ROOT);
    wchar_t cls[40]{};
    if(!h||GetPropW(h,prop)||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId()||
       !(GetWindowLongW(h,GWL_STYLE)&WS_THICKFRAME)||!GetClassNameW(h,cls,40)||wcscmp(cls,L"Chrome_WidgetWin_1"))return;
    if(!SetPropW(h,prop,(HANDLE)1)||!SetWindowSubclass(h,Proc,1,0))return;
    SetWindowPos(h,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
}
}

namespace {
std::atomic<unsigned> config{0};
std::atomic<bool> altPeek{false};
// Set while an Alt-click is being handled: Aside then sees Shift held instead of Alt.
thread_local bool asShift=false;
decltype(&GetKeyState) oldKey=nullptr;
SHORT WINAPI KeyState(int k){
    if(asShift){
        if(k==VK_SHIFT||k==VK_LSHIFT)return (SHORT)0x8000;
        if(k==VK_MENU||k==VK_LMENU||k==VK_RMENU)return 0;
    }
    return oldKey(k);
}
void Remap(MSG* msg){
    if(!altPeek||!msg||(msg->message!=WM_LBUTTONDOWN&&msg->message!=WM_LBUTTONUP))return;
    auto held=[](int k){return (oldKey(k)&0x8000)!=0;};
    if(!held(VK_MENU)||held(VK_SHIFT)||held(VK_CONTROL))return;
    wchar_t cls[40]{};
    if(!GetClassNameW(msg->hwnd,cls,40)||wcsncmp(cls,L"Chrome_",7))return;
    asShift=true;
    msg->wParam|=MK_SHIFT;
}
constexpr unsigned BYPASS=256, REPEAT_OK=512, TRACE_MATCH=1024;
void ReadSettings(){
    quit::on = Wh_GetIntSetting(L"quitOnClose") != 0;
    altPeek = Wh_GetIntSetting(L"altPeek") != 0;
    auto text=Wh_GetStringSetting(L"target");
    unsigned key=0;
    if(text){
        if(!_wcsicmp(text,L"period"))key=VK_OEM_PERIOD;
        if(!_wcsicmp(text,L"K"))key='K';
        if(!_wcsicmp(text,L"J"))key='J';
        if(!_wcsicmp(text,L"F8"))key=VK_F8;
        if(!_wcsicmp(text,L"F9"))key=VK_F9;
        Wh_FreeStringSetting(text);
    }
    config.store(Wh_GetIntSetting(L"enabled") ? key | (Wh_GetIntSetting(L"bypass")?BYPASS:0) | (Wh_GetIntSetting(L"repeat")?REPEAT_OK:0) | (Wh_GetIntSetting(L"logMatch")?TRACE_MATCH:0) : 0);
}
unsigned Route(unsigned cfg,bool ctrl,bool right,bool other){
    return ctrl&&!other&&!(right&&(cfg&BYPASS)) ? cfg&255 : 0;
}
bool Down(int k){return (GetKeyState(k)&0x8000)!=0;}
bool MainWindow(HWND h){
    if(!h)return false;
    HWND root=GetAncestor(h,GA_ROOT);
    if(!root||root!=GetForegroundWindow())return false;
    wchar_t name[80]{};
    return GetClassNameW(root,name,80)&&!wcscmp(name,L"Chrome_WidgetWin_1");
}
thread_local unsigned held=0;
void Adjust(MSG* msg){
    if(!msg||msg->wParam!='T'||(msg->message!=WM_KEYDOWN&&msg->message!=WM_KEYUP))return;
    unsigned cfg=config.load();
    bool up=msg->message==WM_KEYUP,again=(msg->lParam&(1LL<<30))!=0;
    if(!up&&!again){
        held=Route(cfg,Down(VK_CONTROL),Down(VK_RCONTROL),Down(VK_SHIFT)||Down(VK_MENU)||Down(VK_LWIN)||Down(VK_RWIN));
        if(held&&!MainWindow(msg->hwnd))held=0;
        if(held&&(cfg&TRACE_MATCH))Wh_Log(L"Aside Palette: redirected Ctrl+T");
    }
    unsigned key=held;
    if(up)held=0;
    if(!key)return;
    if(!up&&again&&!(cfg&REPEAT_OK)){msg->message=WM_NULL;msg->wParam=0;msg->lParam=0;return;}
    msg->wParam=key;
    UINT scan=MapVirtualKeyW(key,MAPVK_VK_TO_VSC);
    msg->lParam=(msg->lParam&~(LPARAM(255)<<16))|(LPARAM(scan&255)<<16);
}
decltype(&PeekMessageW) oldPeek=nullptr;
decltype(&GetMessageW) oldGet=nullptr;
BOOL WINAPI Peek(MSG* m, HWND h, UINT a, UINT b, UINT flags){
    asShift=false;BOOL ok=oldPeek(m,h,a,b,flags);DWORD err=GetLastError();if(ok&&(flags&PM_REMOVE)){taskbar::Attach(m);edge::Apply(m);Adjust(m);Remap(m);}SetLastError(err);return ok;
}
BOOL WINAPI Get(MSG* m, HWND h, UINT a, UINT b){
    asShift=false;BOOL ok=oldGet(m,h,a,b);DWORD err=GetLastError();if(ok>0){taskbar::Attach(m);edge::Apply(m);Adjust(m);Remap(m);}SetLastError(err);return ok;
}
}

// ---- Interface size ----
// Report a lower screen DPI, so Aside's drawing and mouse maths agree (a forced scale broke tab bar autohide).
namespace {
int dpiPercent=100;
using MonitorDpi=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
using WindowDpi=UINT(WINAPI*)(HWND);
using SystemDpi=UINT(WINAPI*)();
MonitorDpi oldMonitorDpi=nullptr; WindowDpi oldWindowDpi=nullptr; SystemDpi oldSystemDpi=nullptr;
HRESULT WINAPI MonitorDpiHook(HMONITOR m,int type,UINT* x,UINT* y){
    HRESULT hr=oldMonitorDpi(m,type,x,y);
    if(SUCCEEDED(hr)&&x&&y){*x=MulDiv(*x,dpiPercent,100);*y=MulDiv(*y,dpiPercent,100);}
    return hr;
}
UINT WINAPI WindowDpiHook(HWND h){return MulDiv(oldWindowDpi(h),dpiPercent,100);}
UINT WINAPI SystemDpiHook(){return MulDiv(oldSystemDpi(),dpiPercent,100);}
void InitScale(){
    int percent=Wh_GetIntSetting(L"uiScale");
    if(percent<70||percent>150||percent==100)return;
    dpiPercent=textPercent=percent;
    HMODULE shcore=LoadLibraryW(L"shcore.dll"),user=GetModuleHandleW(L"user32.dll");
    bool a=Install(shcore,"GetDpiForMonitor",MonitorDpiHook,&oldMonitorDpi);
    bool b=Install(user,"GetDpiForWindow",WindowDpiHook,&oldWindowDpi);
    bool c=Install(user,"GetDpiForSystem",SystemDpiHook,&oldSystemDpi);
    Wh_Log(L"Interface size %d%%: monitor=%d window=%d system=%d",percent,(int)a,(int)b,(int)c);
}
}

// ---- Animation speed: Chromium's own switch, added to the browser's command line ----
namespace {
decltype(&GetCommandLineW) oldCommandLine=nullptr;
wchar_t* fasterLine=nullptr;
LPWSTR WINAPI CommandLine(){return fasterLine?fasterLine:oldCommandLine();}
void InitSpeed(){
    int percent=Wh_GetIntSetting(L"animationTime");
    if(percent<10)percent=10;
    if(percent>=100)return;
    const wchar_t* line=GetCommandLineW();
    if(wcsstr(line,L"--animation-duration-scale"))return;
    size_t length=wcslen(line)+64;
    fasterLine=(wchar_t*)HeapAlloc(GetProcessHeap(),0,length*sizeof(wchar_t));
    if(!fasterLine)return;
    // Before any "--" so Chromium still reads it as a switch.
    const wchar_t* end=wcsstr(line,L" -- ");
    int head=end?(int)(end-line):(int)wcslen(line);
    swprintf(fasterLine,length,L"%.*ls --animation-duration-scale=%d.%02d%ls",head,line,percent/100,percent%100,end?end:L"");
    Wh_SetFunctionHook((void*)GetCommandLineW,(void*)CommandLine,(void**)&oldCommandLine);
}
}

BOOL Wh_ModInit() {
    if (!BrowserOnly()) return FALSE;
    ReadSettings();
    InitScale();
    edge::Init();
    taskbar::on = Wh_GetIntSetting(L"noTaskbarGap") != 0;
    InitSpeed();
    quit::Start();
    if (Wh_GetIntSetting(L"hideVault")) vault::Init();
    if (Wh_GetIntSetting(L"fontEnabled")) InitFont();
    // With the font swap off, the size option still need these hooks.
    if (textPercent != 100 && !origSpi) {
        HMODULE user = GetModuleHandleW(L"user32.dll");
        Install(user, "SystemParametersInfoW", OnSpi, &origSpi);
        Install(user, "SystemParametersInfoForDpi", OnDpi, &origDpi);
    }
    Wh_SetFunctionHook((void*)GetKeyState,(void*)KeyState,(void**)&oldKey);
    bool p = Wh_SetFunctionHook((void*)PeekMessageW, (void*)Peek, (void**)&oldPeek);
    bool g = Wh_SetFunctionHook((void*)GetMessageW, (void*)Get, (void**)&oldGet);
    if (!p && !g) Wh_Log(L"Tweaks for Aside: keyboard and mouse hooks unavailable");
    return TRUE;
}

void Wh_ModSettingsChanged() { ReadSettings(); }

BOOL CALLBACK DetachGap(HWND h,LPARAM){
    DWORD pid=0;GetWindowThreadProcessId(h,&pid);
    if(pid==GetCurrentProcessId()&&GetPropW(h,taskbar::prop)){
        // The subclass removes itself on the window's thread.
        SendMessageTimeoutW(h,taskbar::detach,0,0,SMTO_ABORTIFHUNG,2000,nullptr);
    }
    return TRUE;
}
void Wh_ModUninit() { taskbar::on=false; EnumWindows(DetachGap,0); quit::Stop(); altPeek=false; vault::Uninit(); }
