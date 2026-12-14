#pragma once

#include <string>

// (switch2) The performance overlay (Interface: "Performance Overlay"), a separate switch from the FPS counter.
namespace dusk::perf_overlay {

// video.perfOverlay values
inline constexpr int kOff = 0;
inline constexpr int kDisplay = 1;  // display mode, refresh rate / VRR, render and output resolution
inline constexpr int kFull = 2;     // plus FPS and frame time, clocks, temperatures, fan, battery, memory

// The overlay's lines for that level; the system values are read at most once a second.
std::string text(int level, bool withFps);

}  // namespace dusk::perf_overlay
