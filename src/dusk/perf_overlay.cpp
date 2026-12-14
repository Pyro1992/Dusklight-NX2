// (switch2) The performance overlay's text: display mode, refresh rate, resolutions, clocks, temperatures,
// battery and memory. Every system query is guarded: a service the console refuses shows "n/a" and is not
// asked again. The values are gathered at most once a second (a few IPC calls); the text is rebuilt then.
#include "dusk/perf_overlay.hpp"

#include "dusk/session_log.hpp"

#include <aurora/aurora.h>
#include <aurora/gfx.h>
#include <dolphin/gx/GXAurora.h>
#include <fmt/format.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

#include <chrono>

namespace dusk::perf_overlay {
namespace {

struct Stats {
    bool docked = false;
    unsigned hz = 0;          // 0: unknown
    bool vrr = false;
    bool hzKnown = false;
    unsigned outW = 0, outH = 0;
    unsigned cpu = 0, gpu = 0, emc = 0;
    bool clocks = false;
    float socC = 0.f, pcbC = 0.f;
    bool soc = false, pcb = false;
    unsigned battery = 0;
    bool batteryKnown = false;
    bool charging = false;
    float fan = 0.f;
    bool fanKnown = false;
    unsigned long long memUsedMiB = 0, memTotalMiB = 0;
};

Stats g_stats;
std::chrono::steady_clock::time_point g_next{};

#ifdef __SWITCH__
bool g_tsOk = true, g_tsInit = false;
bool g_psmOk = true, g_psmInit = false;
bool g_fanOk = true, g_fanInit = false;
FanController g_fanCtl{};
bool g_hzOk = true;

void read_temps(Stats& s) {
    if (!g_tsOk) return;
    if (!g_tsInit) {
        g_tsOk = R_SUCCEEDED(tsInitialize());
        g_tsInit = true;
        if (!g_tsOk) return;
    }
    // 10.0.0+: sessions with float values; older: whole degrees
    const struct { u32 code; TsLocation loc; float* out; bool* ok; } q[] = {
        {TsDeviceCode_LocationExternal, TsLocation_External, &s.socC, &s.soc},
        {TsDeviceCode_LocationInternal, TsLocation_Internal, &s.pcbC, &s.pcb},
    };
    for (const auto& e : q) {
        TsSession ses{};
        if (R_SUCCEEDED(tsOpenSession(&ses, e.code))) {
            float t = 0.f;
            if (R_SUCCEEDED(tsSessionGetTemperature(&ses, &t))) {
                *e.out = t;
                *e.ok = true;
            }
            tsSessionClose(&ses);
        }
        if (!*e.ok) {
            s32 t = 0;
            if (R_SUCCEEDED(tsGetTemperature(e.loc, &t))) {
                *e.out = float(t);
                *e.ok = true;
            }
        }
    }
    if (!s.soc && !s.pcb) g_tsOk = false;
}

void read_battery(Stats& s) {
    if (!g_psmOk) return;
    if (!g_psmInit) {
        g_psmOk = R_SUCCEEDED(psmInitialize());
        g_psmInit = true;
        if (!g_psmOk) return;
    }
    u32 pct = 0;
    if (R_SUCCEEDED(psmGetBatteryChargePercentage(&pct))) {
        s.battery = pct;
        s.batteryKnown = true;
    } else {
        g_psmOk = false;
        return;
    }
    PsmChargerType ct{};
    if (R_SUCCEEDED(psmGetChargerType(&ct))) s.charging = ct != PsmChargerType_Unconnected;
}

void read_fan(Stats& s) {
    if (!g_fanOk) return;
    if (!g_fanInit) {
        g_fanInit = true;
        g_fanOk = R_SUCCEEDED(fanInitialize()) && R_SUCCEEDED(fanOpenController(&g_fanCtl, 0x3D000001));
        if (!g_fanOk) return;
    }
    float lvl = 0.f;
    if (R_SUCCEEDED(fanControllerGetRotationSpeedLevel(&g_fanCtl, &lvl))) {
        s.fan = lvl;
        s.fanKnown = true;
    } else {
        g_fanOk = false;
    }
}

void read_display(Stats& s) {
    s.docked = appletGetOperationMode() == AppletOperationMode_Console;
    u32 w = 0, h = 0;
    nwindowGetDimensions(nwindowGetDefault(), &w, &h);
    s.outW = w;
    s.outH = h;
#ifdef __SWITCH2__
    if (!g_hzOk) return;
    Vi2Display* d = nullptr;
    u32 hz = 0;
    bool vrr = false;
    Result rc = nwindowGetVi2Display(nwindowGetDefault(), &d);
    if (R_SUCCEEDED(rc)) rc = vi2QueryDisplayRefreshRate(d, &hz, &vrr);
    if (R_SUCCEEDED(rc)) {
        s.hz = hz;
        s.vrr = vrr;
        s.hzKnown = true;
    } else {
        g_hzOk = false;
    }
#endif
}

void read_memory(Stats& s) {
    u64 used = 0, total = 0;
    if (R_SUCCEEDED(svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0)) &&
        R_SUCCEEDED(svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0)))
    {
        s.memUsedMiB = used >> 20;
        s.memTotalMiB = total >> 20;
    }
}
#endif

void refresh(int level) {
    Stats s;
#ifdef __SWITCH__
    read_display(s);
    if (level >= kFull) {
        s.clocks = session_log::readClocksMHz(s.cpu, s.gpu, s.emc);
        read_temps(s);
        read_battery(s);
        read_fan(s);
        read_memory(s);
    }
#else
    (void)level;
#endif
    g_stats = s;
}

}  // namespace

std::string text(int level, bool withFps) {
    const auto now = std::chrono::steady_clock::now();
    if (now >= g_next) {
        g_next = now + std::chrono::seconds(1);
        refresh(level);
    }
    const Stats& s = g_stats;
    std::string out;
    const float fps = aurora_get_fps();
    if (withFps) {
        out += fps > 0.5f ? fmt::format("{:.0f} FPS  {:.1f} ms\n", fps, 1000.f / fps) : std::string("-- FPS\n");
    }
    // the display: mode, refresh rate, VRR
    out += s.docked ? "TV" : "Handheld";
    if (s.hzKnown) {
        out += fmt::format("  {} Hz", s.hz);
        if (s.vrr) out += "  VRR";
    }
    out += "\n";
    // the game's picture and what the screen gets
    u32 rw = 0, rh = 0;
    AuroraGetRenderSize(&rw, &rh);
    out += fmt::format("Render {}x{}", rw, rh);
    if (s.outW && s.outH) out += fmt::format("  Out {}x{}", s.outW, s.outH);
    if (level < kFull) return out;
    out += "\n";
    if (s.clocks) out += fmt::format("CPU {}  GPU {}  RAM {} MHz\n", s.cpu, s.gpu, s.emc);
    else out += "Clocks n/a\n";
    if (s.soc || s.pcb) {
        out += "Temp";
        if (s.soc) out += fmt::format("  SoC {:.0f}°C", s.socC);
        if (s.pcb) out += fmt::format("  Board {:.0f}°C", s.pcbC);
        if (s.fanKnown) out += fmt::format("  Fan {:.0f}%", s.fan * 100.f);
        out += "\n";
    } else {
        out += "Temp n/a\n";
    }
    if (s.batteryKnown) out += fmt::format("Battery {}%{}", s.battery, s.charging ? " (charging)" : "");
    else out += "Battery n/a";
    if (s.memTotalMiB) out += fmt::format("  Mem {}/{} MiB", s.memUsedMiB, s.memTotalMiB);
    return out;
}

}  // namespace dusk::perf_overlay
