// ViceUnbound - removes the altitude ceiling for aircraft and the map limit in GTA VI 1.0.2.1 (build 1794606036).
// Five patches; each verifies the original bytes first, so nothing is written on other builds.
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "main.h"
#include "natives.h"

namespace {

#define VERSION "1.0.0"
const unsigned kGame1021 = 1794606036u;
const ULONGLONG kToastAfter = 20000, kToastFor = 7000, kFade = 400;  // ms

// Air density table: heights (0, 800, 2000 m) and densities (1, 1, 0) that scale every aerodynamic force, so there is
// no lift above 2,000 m. The last density is set to 1.
const uint32_t kAirRva = 0x0651C2A0;
const uint32_t kAirTop = kAirRva + 5 * sizeof(float);
// The engine-power drain above the ceiling asks this getter how far above it the aircraft is. Its "is it a vehicle" je
// becomes a jmp to "return 0".
const uint32_t kExcessRva = 0x0018F650;
const uint8_t kJe = 0x74, kJmp = 0xEB;
// The game's own ceiling override, read by the engine cut and by the minimap altimeter (red line and warning).
const uint32_t kCeilPtrRva = 0x074FC260, kCeilFlagOff = 0x452, kCeilValueOff = 0x45C;
const float kNoCeiling = 100000.f;

// The entity update removes anything at or above 5,400 m (or below -3,400 m) from the world, so aircraft vanished at
// that height. Only this test reads the 5,400 constant, so it is raised; the floor is unchanged.
const uint32_t kTopRva = 0x06161B44;
const uint32_t kTopLoadRva = 0x0037523D;  // the instruction that reads it

// Far from the map the game takes aircraft away from their pilots and applies other out-of-bounds penalties. All of
// them depend on one "out of bounds" state, written in a single place; the value it is given is replaced with 0
// (mov edi, ecx becomes xor edi, edi).
const uint32_t kBoundsRva = 0x05BB0566;
const uint16_t kTake = 0xCF89, kZero = 0xFF31;

uint8_t* g_image = nullptr;
uint8_t* g_ceil = nullptr;  // the override object we wrote (null: none yet)
bool g_ceilWasSet = false;  // the game already had its own override
float g_ceilWas = 0.f;

void log(const char* f, ...) {
    char line[256] = "[ViceUnbound] ";
    va_list args;
    va_start(args, f);
    std::vsnprintf(line + 14, sizeof line - 14, f, args);
    va_end(args);
    logLine(line);
}

template <class T> bool peek(const void* p, T& out) {
    SIZE_T n = 0;
    return ReadProcessMemory(GetCurrentProcess(), p, &out, sizeof(T), &n) && n == sizeof(T);
}

// Game code is read-only: the protection is lifted for the write, then restored.
template <class T> void patch(uint32_t rva, const T& want) {
    void* at = g_image + rva;
    DWORD old = 0, tmp = 0;
    if (!VirtualProtect(at, sizeof(T), PAGE_EXECUTE_READWRITE, &old)) return log("can't write at +0x%X", rva);
    std::memcpy(at, &want, sizeof(T));
    VirtualProtect(at, sizeof(T), old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), at, sizeof(T));
}

// Checks the bytes each patch relies on. Bytes already patched by us (after a reload) are accepted.
bool supported() {
    const uint8_t load[7] = {0x4C, 0x8B, 0x35, 0x27, 0x79, 0x97, 0x06};                  // the ceiling check's load of the global
    const uint8_t test[8] = {0x41, 0xF6, 0x86, 0x52, 0x04, 0x00, 0x00, 0x02};            // and its test of the override flag
    const uint8_t excess[15] = {0x48, 0x85, 0xC9, kJe, 0x0A, 0x80, 0x79, 0x30, 0x02, 0x0F, 0x84, 0x11, 0x00, 0x00, 0x00};
    const float air[5] = {0.f, 800.f, 2000.f, 1.f, 1.f};                                 // last value: 0, or 1 once patched
    const uint8_t topLoad[8] = {0xC5, 0xFA, 0x10, 0x15, 0xFF, 0xC8, 0xDE, 0x05};
    uint8_t a[7] = {}, b[8] = {}, c[15] = {}, e[8] = {};
    float top = 0.f;
    float d[6] = {};
    const uint8_t bounds[14] = {0x48, 0x85, 0xF6, 0x74, 0x2E, 0x48, 0x83, 0xC6, 0x08, 0x89, 0xCF, 0x48, 0x89, 0xF1};
    uint8_t q[14] = {};
    if (getGameVersion() != kGame1021 || !peek(g_image + 0x00B84932, a) || !peek(g_image + 0x00B84B38, b) ||
        !peek(g_image + kExcessRva, c) || !peek(g_image + kAirRva, d) || !peek(g_image + kTopLoadRva, e) ||
        !peek(g_image + kTopRva, top) || !peek(g_image + kBoundsRva - 9, q))
        return false;
    if (!std::memcmp(q + 9, &kZero, sizeof kZero)) std::memcpy(q + 9, &kTake, sizeof kTake);
    if (c[3] == kJmp) c[3] = kJe;
    return !std::memcmp(a, load, sizeof load) && !std::memcmp(b, test, sizeof test) &&
           !std::memcmp(c, excess, sizeof excess) && !std::memcmp(d, air, sizeof air) && (d[5] == 0.f || d[5] == 1.f) &&
           !std::memcmp(e, topLoad, sizeof topLoad) && (top == 5400.f || top == kNoCeiling) &&
           !std::memcmp(q, bounds, sizeof bounds);
}

// Re-acquires the override object when it changes and restores our value if a script overwrites it.
void holdCeiling() {
    uint8_t* at = nullptr;
    uint8_t flags = 0;
    float value = 0.f;
    if (!peek(g_image + kCeilPtrRva, at) || !at || !peek(at + kCeilFlagOff, flags) || !peek(at + kCeilValueOff, value))
        return;
    if (at != g_ceil) {
        const bool ours = value == kNoCeiling;  // left by a previous load
        g_ceil = at;
        g_ceilWasSet = !ours && (flags & 2);
        g_ceilWas = ours ? 0.f : value;
        log("ceiling override acquired");
    }
    if (value != kNoCeiling) *reinterpret_cast<float*>(at + kCeilValueOff) = kNoCeiling;
    if (!(flags & 2)) at[kCeilFlagOff] = uint8_t(flags | 2);
}

void release() {
    if (!g_image || !supported()) return;
    patch(kExcessRva + 3, kJe);
    patch(kAirTop, 0.f);
    patch(kTopRva, 5400.f);
    patch(kBoundsRva, kTake);
    uint8_t flags = 0;
    if (g_ceil && peek(g_ceil + kCeilFlagOff, flags)) {
        *reinterpret_cast<float*>(g_ceil + kCeilValueOff) = g_ceilWas;
        g_ceil[kCeilFlagOff] = uint8_t(g_ceilWasSet ? flags | 2 : flags & ~2);
    }
}

// Banner at the top of the screen: fades in, stays, fades out. t is the time since it appeared (ms).
void toast(ULONGLONG t) {
    const ULONGLONG edge = t < kFade ? t : kToastFor - t < kFade ? kToastFor - t : kFade;
    const float k = float(edge) / float(kFade);
    const auto tint = [k](uint32_t rgb, uint32_t alpha) { return rgb << 8 | uint32_t(alpha * k); };
    const float w = 0.205f, h = 0.058f, x = 0.5f - w / 2, y = 0.03f + 0.012f * k;  // slides down as it appears
    drawRect(x, y, w, h, tint(0x12101C, 232));
    drawRect(x, y, w, 0.003f, tint(0xFF4FA3, 255));
    drawText("ViceUnbound " VERSION " loaded", 0.5f, y + 0.012f, 0.018f, tint(0xFFFFFF, 255), 1);
    drawText("Support me on https://ko-fi.com/phkisnice", 0.5f, y + 0.035f, 0.0135f, tint(0x8FE3FF, 255), 1);
}

void scriptMain() {
    g_image = static_cast<uint8_t*>(getGameBase());
    if (!g_image || !supported()) {
        log("unsupported game build %u (requires 1.0.2.1); disabled", getGameVersion());
        g_image = nullptr;
        for (;;) WAIT(1000);
    }
    patch(kExcessRva + 3, kJmp);
    patch(kAirTop, 1.f);
    patch(kTopRva, kNoCeiling);
    patch(kBoundsRva, kZero);
    log("ready " VERSION ": no altitude limit, no map limit");
    const ULONGLONG start = GetTickCount64();
    ULONGLONG held = 0;
    for (;;) {
        const ULONGLONG now = GetTickCount64();
        if (now - held >= 500) {
            held = now;
            holdCeiling();
        }
        const ULONGLONG up = now - start - kToastAfter;  // unsigned: wraps to a huge value until the delay has passed
        const bool showing = up < kToastFor;
        if (showing) toast(up);
        WAIT(showing ? 0 : 500);  // every frame while the banner is drawn
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        release();
        scriptUnregister(module);
    }
    return TRUE;
}
