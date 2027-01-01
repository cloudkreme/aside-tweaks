// ==WindhawkMod==
// @id              aside-palette
// @name            Aside Command Bar
// @description     Route Ctrl+T to the shortcut assigned to Open command bar in Tweaks for Aside.
// @version         0.1.1
// @author          cloudkreme
// @include         Aside.exe
// @architecture    x86-64
// @compilerOptions -luser32 -lshell32
// ==/WindhawkMod==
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
*/
// ==/WindhawkModSettings==
#include <windows.h>
#include <shellapi.h>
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
BOOL Wh_ModInit(){
    int n=0;auto args=CommandLineToArgvW(GetCommandLineW(),&n);if(!args)return FALSE;
    bool mainProc=true;
    for(int i=1;i<n;i++)if(!_wcsnicmp(args[i],L"--type=",7)||!_wcsicmp(args[i],L"--type"))mainProc=false;
    LocalFree(args);if(!mainProc)return FALSE;
    ReadSettings();
    bool p=Wh_SetFunctionHook((void*)PeekMessageW,(void*)Peek,(void**)&oldPeek);
    bool g=Wh_SetFunctionHook((void*)GetMessageW,(void*)Get,(void**)&oldGet);
    return p||g;
}
void Wh_ModSettingsChanged(){ReadSettings();}
