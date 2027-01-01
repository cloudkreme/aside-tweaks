// ==WindhawkMod==
// @id              hide-aside-vault-menu-entry
// @name            Hide Aside Vault menu entry
// @description     Leaves Aside Vault out of the Extensions menu
// @version         1.0.0
// @author          cloudkreme
// @include         Aside.exe
// @architecture    x86-64
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
Aside's Extensions menu already leaves out one extension (the Ask Aside agent).
This mod makes the same check leave out Aside Vault too. Vault gets no row at all,
so there is no gap. The extension, its data and Aside's files are not changed.

If an Aside update changes that code, the mod does nothing.
Reopen the Extensions menu after enabling or disabling.
*/
// ==/WindhawkModReadme==

#include <windows.h>
#include <string.h>
#include <initializer_list>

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

BOOL Wh_ModInit() {
    // Only the main browser process draws the menu.
    if (wcsstr(GetCommandLineW(), L"--type=")) return FALSE;
    if (GetModuleHandleW(L"Aside.dll")) {
        TryPatch();
    } else {
        void* load = (void*)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "LoadLibraryExW");
        Wh_SetFunctionHook(load, (void*)LoadLibraryExW_Hook, (void**)&LoadLibraryExW_Original);
    }
    return TRUE;
}

void Wh_ModUninit() {
    // The stub stays allocated in case a thread is still inside it.
    if (g_site) WriteCode(g_site, g_original, 6);
}
