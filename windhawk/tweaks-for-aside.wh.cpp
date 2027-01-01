// ==WindhawkMod==
// @id              tweaks-for-aside
// @name            Tweaks for Aside
// @description     Redirect Ctrl+T to the command bar and optionally change the native UI font.
// @version         1.0.0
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
*/
// ==/WindhawkModSettings==
#include <windows.h>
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

BOOL Wh_ModInit() {
    if (!BrowserOnly()) return FALSE;
    ReadSettings();
    bool fontReady = Wh_GetIntSetting(L"fontEnabled") && InitFont();
    // Keep the message hooks available for live toggling. Disabled routing is a no-op.
    bool p = Wh_SetFunctionHook((void*)PeekMessageW, (void*)Peek, (void**)&oldPeek);
    bool g = Wh_SetFunctionHook((void*)GetMessageW, (void*)Get, (void**)&oldGet);
    if (!p && !g) Wh_Log(L"Tweaks for Aside: keyboard hooks unavailable");
    return p || g || fontReady;
}

void Wh_ModSettingsChanged() { ReadSettings(); }
