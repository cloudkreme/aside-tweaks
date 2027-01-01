// ==WindhawkMod==
// @id              tweaks-for-aside
// @name            Tweaks for Aside
// @description     Redirect Ctrl+T to the command bar optionally change the native UI font, and hide Aside Vault.
// @version         1.1.0
// @author          cloudkreme
// @include         Aside.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -ldwrite
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Tweaks for Aside
Disable the old Aside Command Bar and Aside UI Font mods before enabling this one.
Assign Ctrl+. to Open command bar at chrome://extensions/shortcuts, or change the target below.
Turn off Redirect Ctrl+T for font-only use. Font changes require a full Aside restart.
Hide Aside Vault removes its row from the Extensions menu without removing or disabling it.
Disable the standalone Hide Aside Vault mod if you use this setting.
Only the main browser process is targeted. Website fonts are not configured here.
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
- fontEnabled: false
  $name: Replace the native UI font
  $description: Fully exit and restart Aside after changing this or the font family.
- family: Inter
  $name: Installed font family
  $description: Use the exact Windows family name (up to 31 characters). Fully restart Aside after saving.
- hideVault: false
  $name: Hide Aside Vault in the Extensions menu
  $description: Vault stays installed. Reopen the menu after saving.
*/
// ==/WindhawkModSettings==
#include <windows.h>
#include <dwrite_3.h>
#include <shellapi.h>
#include <stddef.h>
#include <wchar.h>
#include <string.h>
#include <initializer_list>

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

void Adjust(UINT action, UINT bytes, PVOID data) {
    if (!data || action != SPI_GETNONCLIENTMETRICS) return;
    constexpr size_t needed = offsetof(NONCLIENTMETRICSW, lfMessageFont) + sizeof(LOGFONTW);
    auto* m = static_cast<NONCLIENTMETRICSW*>(data);
    if (bytes < needed || m->cbSize < needed) return;
    bool changed = Replace(m->lfMessageFont);
    changed |= Replace(m->lfMenuFont);
    changed |= Replace(m->lfStatusFont);
    changed |= Replace(m->lfCaptionFont);
    changed |= Replace(m->lfSmCaptionFont);
    if (changed && !InterlockedExchange(&sawMetrics, 1))
        Wh_Log(L"Aside UI Font: replaced native system metrics");
}

BOOL WINAPI OnSpi(UINT action, UINT size, PVOID data, UINT flags) {
    BOOL ok = origSpi(action, size, data, flags);
    DWORD last = GetLastError();
    if (ok) Adjust(action, size, data);
    SetLastError(last);
    return ok;
}
BOOL WINAPI OnDpi(UINT action, UINT size, PVOID data, UINT flags, UINT dpi) {
    BOOL ok = origDpi(action, size, data, flags, dpi);
    DWORD last = GetLastError();
    if (ok) Adjust(action, size, data);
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
    bool dw = SetupDW();
    bool spi = Install(user, "SystemParametersInfoW", OnSpi, &origSpi);
    bool dpi = Install(user, "SystemParametersInfoForDpi", OnDpi, &origDpi);
    bool gdi = Install(GetModuleHandleW(L"gdi32.dll"), "CreateFontIndirectW", OnFont, &origFont);
    Wh_Log(L"Aside UI Font: SPI=%d DPI=%d GDI=%d", int(spi), int(dpi), int(gdi));
    return dw || spi || dpi || gdi;
}

#include <cwchar>
#include <atomic>
namespace {
std::atomic<unsigned> config{0};
constexpr unsigned BYPASS=256, REPEAT_OK=512, TRACE_MATCH=1024;
void ReadSettings(){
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
    BOOL ok=oldPeek(m,h,a,b,flags);DWORD err=GetLastError();if(ok&&(flags&PM_REMOVE))Adjust(m);SetLastError(err);return ok;
}
BOOL WINAPI Get(MSG* m, HWND h, UINT a, UINT b){
    BOOL ok=oldGet(m,h,a,b);DWORD err=GetLastError();if(ok>0)Adjust(m);SetLastError(err);return ok;
}
}

// Hide Aside Vault: Aside's Extensions menu already skips its own agent. Make that check skip Vault too.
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


BYTE* site = nullptr;
BYTE* stubMemory = nullptr;
BYTE original[6];
bool wanted = false;
SRWLOCK lock = SRWLOCK_INIT;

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

// Patches or restores to match the setting. Safe to call repeatedly.
void Apply(bool enable) {
    AcquireSRWLockExclusive(&lock);
    wanted = enable;
    BYTE* base = (BYTE*)GetModuleHandleW(L"Aside.dll");
    if (!enable && site) {
        if (WriteCode(site, original, 6)) site = nullptr;
    } else if (enable && !site && base) {
        BYTE* found = FindSite(base);
        // The stub is kept once made, in case a thread is still inside it.
        if (found && !stubMemory) {
            BYTE* memory = AllocNear(found);
            DWORD old;
            if (memory) {
                BuildStub(memory, found);
                if (VirtualProtect(memory, 0x1000, PAGE_EXECUTE_READ, &old)) stubMemory = memory;
            }
        }
        if (!found) {
            Wh_Log(L"Hide Vault: Menu check not found, doing nothing");
        } else if (stubMemory) {
            BYTE patch[6];
            BuildSitePatch(patch, found, stubMemory);
            memcpy(original, found, 6);
            if (WriteCode(found, patch, 6)) {
                site = found;
                Wh_Log(L"Hide Vault: patched. Reopen the Extensions menu");
            }
        }
    }
    ReleaseSRWLockExclusive(&lock);
}

decltype(&LoadLibraryExW) originalLoad = nullptr;
HMODULE WINAPI OnLoad(LPCWSTR name, HANDLE file, DWORD flags) {
    HMODULE module = originalLoad(name, file, flags);
    DWORD error = GetLastError();
    if (module && wanted && !site && GetModuleHandleW(L"Aside.dll") == module) Apply(true);
    SetLastError(error);
    return module;
}
} // namespace vault

BOOL Wh_ModInit() {
    if (!BrowserOnly()) return FALSE;
    ReadSettings();
    bool fontReady = Wh_GetIntSetting(L"fontEnabled") && InitFont();
    // Keep the message hooks available for live toggling. Disabled routing is a no-op.
    bool p = Wh_SetFunctionHook((void*)PeekMessageW, (void*)Peek, (void**)&oldPeek);
    bool g = Wh_SetFunctionHook((void*)GetMessageW, (void*)Get, (void**)&oldGet);
    if (!p && !g) Wh_Log(L"Tweaks for Aside: keyboard hooks unavailable");
    bool hideVault = Wh_GetIntSetting(L"hideVault");
    if (GetModuleHandleW(L"Aside.dll")) {
        vault::Apply(hideVault);
    } else {
        vault::wanted = hideVault;
        void* load = (void*)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "LoadLibraryExW");
        Wh_SetFunctionHook(load, (void*)vault::OnLoad, (void**)&vault::originalLoad);
    }
    return p || g || fontReady || hideVault;
}

void Wh_ModSettingsChanged() {
    ReadSettings();
    vault::Apply(Wh_GetIntSetting(L"hideVault"));
}

void Wh_ModUninit() { vault::Apply(false); }
