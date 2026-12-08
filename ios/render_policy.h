#pragma once
#include <algorithm>
#include <cmath>

namespace pt::ios {
inline int NormalizeFrameLimit(int requested) {
    return requested <= 0 ? 60 : std::clamp(requested, 20, 120);
}

inline int DisplayFrameLimit(int requested, int display_max_hz) {
    return std::min(NormalizeFrameLimit(requested),display_max_hz>0 ? std::min(display_max_hz,120) : 60);
}

// A hardware tier is a capability estimate, not a model/chip whitelist.
// Unknown installed RAM is conservative unless actual process headroom itself
// demonstrates a generous budget. Never treat invalid memory telemetry as free RAM.
inline bool HigherQualityEligible(int ram_mib, double headroom_mb) {
    return std::isfinite(headroom_mb) &&
        ((ram_mib >= 7500 && headroom_mb >= 3072.0) ||
         (ram_mib <= 0 && headroom_mb >= 4096.0));
}
// Hardware eligibility does not disappear merely because startup memory is busy.
// Actual allocation ceilings remain independently constrained by live headroom.
inline bool HigherQualityHardware(int ram_mib,double headroom_mb) {
    return ram_mib>=7500 || (ram_mib<=0&&std::isfinite(headroom_mb)&&headroom_mb>=4096.0);
}
inline int StartupWidthCap(double headroom_mb, bool high_tier) {
    if (!std::isfinite(headroom_mb) || headroom_mb < 512.0) return 960;
    if (headroom_mb < 768.0) return 1088;
    if (headroom_mb < 1024.0) return 1216;
    if (headroom_mb < 1536.0) return 1344;
    if (headroom_mb < 2048.0) return 1472;
    return high_tier && headroom_mb >= 3072.0 ? 1920 : 1600;
}
// Larger widths are manual opt-ins, not automatic defaults. Require both a
// generous process budget and known GPU headroom on any current/future device.
inline int SelectableWidthCap(double headroom_mb, double gpu_used, double gpu_budget, bool high_tier) {
    const int base=StartupWidthCap(headroom_mb,high_tier);
    if (!high_tier || !std::isfinite(gpu_used) || !std::isfinite(gpu_budget) ||
        gpu_budget <= 0.0 || gpu_used < 0.0) return base;
    const double ratio=gpu_used/gpu_budget;
    if (headroom_mb >= 6144.0 && ratio <= 0.65) return 2560;
    if (headroom_mb >= 4608.0 && ratio <= 0.70) return 2304;
    return base;
}

// Use the same safety ceiling for manual scene resizing and the memory guard.
// A manual request can recover within this ceiling instead of being stuck at
// an old low resolution for the whole session.
inline int RuntimeWidthCap(double headroom_mb, double used, double budget, bool high_tier) {
    int cap=SelectableWidthCap(headroom_mb,used,budget,high_tier);
    if (!std::isfinite(headroom_mb) || headroom_mb<512.0) cap=640;
    else if (headroom_mb<768.0) cap=768;
    else if (headroom_mb<1024.0) cap=896;
    else if (headroom_mb<1536.0) cap=1024;
    else if (headroom_mb<2048.0) cap=1280;
    if (std::isfinite(used) && std::isfinite(budget) && budget>0.0 && used>=0.0) {
        const double ratio=used/budget;
        if (ratio>=0.97) cap=std::min(cap,768);
        else if (ratio>=0.93) cap=std::min(cap,896);
        else if (ratio>=0.88) cap=std::min(cap,1280);
    }
    return cap;
}
enum class WidthLimitReason { Memory, GpuBudget, PendingAllocation, UnknownBudget };
struct WidthLimit { int width; WidthLimitReason reason; };
inline WidthLimit ManualWidthLimit(double headroom_mb, double used, double budget, bool high_tier,
                                  bool allocation_pending, int current) {
    const int cap=RuntimeWidthCap(headroom_mb,used,budget,high_tier);
    if (allocation_pending) return {std::min(cap,current),WidthLimitReason::PendingAllocation};
    const bool valid=std::isfinite(used) && std::isfinite(budget) && budget>0.0 && used>=0.0;
    if (!std::isfinite(headroom_mb) || headroom_mb<768.0) return {std::min(cap,current),WidthLimitReason::Memory};
    if (!valid) return {std::min(cap,current),WidthLimitReason::UnknownBudget};
    if (used/budget>=0.85) return {std::min(cap,current),WidthLimitReason::GpuBudget};
    return {cap,WidthLimitReason::Memory};
}
inline int ManualWidthCap(double headroom_mb, double used, double budget, bool high_tier,
                          bool allocation_pending, int current) {
    return ManualWidthLimit(headroom_mb,used,budget,high_tier,allocation_pending,current).width;
}
inline const char* WidthLimitText(WidthLimitReason reason) {
    switch(reason) {
        case WidthLimitReason::GpuBudget:return "GPU memory budget";
        case WidthLimitReason::PendingAllocation:return "allocation recovery";
        case WidthLimitReason::UnknownBudget:return "GPU budget unavailable";
        default:return "memory / quality tier";
    }
}

// Repeated menu adjustments should not recreate GPU render targets for every
// intermediate choice. The last choice wins after a brief quiet interval.
struct RenderChange {
    bool pending = false;
    double deadline = 0.0;
    void Queue(double now) { pending=true; deadline=now+0.18; }
    bool Consume(double now) {
        if (!pending || now < deadline) return false;
        pending=false; return true;
    }
    void Cancel() { pending=false; }
};

// Texture detail changes base mip admission, not just shader sampling bias.
// Preserve readable textures when there is headroom, but never override emergency caps.
// Native BC images are much smaller than CPU-decoded RGBA; use the same conservative
// limits until device measurements justify more aggressive compressed budgets.
inline unsigned TextureDimensionCap(double headroom_mb, int detail, bool pressure, bool native_bc=false, bool large_budget=false) {
    if (!std::isfinite(headroom_mb) || headroom_mb < 256.0) return 64;
    if (headroom_mb < 512.0) return 128;
    if (headroom_mb < 768.0) return 256;
    unsigned cap=512;
    if (headroom_mb >= 2048.0) cap=2048;
    else if (headroom_mb >= 1536.0 || (detail >= 2 && headroom_mb >= 1280.0)) cap=1024;
    // Native BC needs at most one byte per pixel (versus four for RGBA8).
    // Fine can keep a 2048px compressed source mip in the same approximate
    // allocation budget as a 1024px RGBA8 mip. Never extend the decoded path.
    if (native_bc && detail>=2 && headroom_mb>=1536.0 && !pressure) cap=2048;
    // Explicit Fine mode on a large-memory device may retain the original
    // 4K native compressed mip. Decoded RGBA stays on the proven cap.
    if (native_bc && large_budget && detail>=2 && headroom_mb>=6144.0 && !pressure) cap=4096;
    if (detail <= 0) cap=std::min(cap,512u);
    if (pressure) cap=std::min(cap,512u);
    return cap;
}

// Do not erase user-selected effects during a temporary memory/thermal event.
// A separate latch avoids repeated changes while allocations settle.
struct EffectsPressure {
    bool reduced=false;
    double healthy_since=-1.0, last_sample=-1.0;
    bool Sample(double now,double headroom,double used,double budget,bool warning,bool thermal) {
        const bool valid=std::isfinite(used)&&std::isfinite(budget)&&budget>0&&used>=0;
        const bool danger=warning||thermal||!std::isfinite(headroom)||headroom<768.0||
            (valid&&used/budget>=0.95);
        if (danger) { reduced=true; healthy_since=-1.0; }
        else if (reduced) {
            const bool healthy=headroom>=1024.0 && (valid ? used/budget<=0.80 : headroom>=1536.0);
            if (!healthy) healthy_since=-1.0;
            else {
                if (healthy_since<0||last_sample<0||now<last_sample||now-last_sample>5.0) healthy_since=now;
                if (now-healthy_since>=30.0) reduced=false;
            }
        }
        last_sample=now;
        return reduced;
    }
};
// A pressure latch may recover only after sustained measured headroom; never
// interpret missing GPU telemetry as a safe budget for lifting it.
struct TexturePressureRecovery {
    double healthy_since=-1.0, last_sample=-1.0;
    bool Sample(double now, double headroom_mb, double used, double budget, bool warning) {
        const bool healthy=!warning && std::isfinite(now) && std::isfinite(headroom_mb) &&
            std::isfinite(used) && std::isfinite(budget) && budget>0 && used>=0 &&
            used/budget<=0.80 && headroom_mb>=1792.0;
        if (!healthy) { healthy_since=last_sample=-1.0; return false; }
        if (last_sample<0 || now<last_sample || now-last_sample>5.0) healthy_since=now;
        last_sample=now;
        return now-healthy_since>=60.0;
    }
};

// FIFO already supplies pacing at the display refresh. Avoid adding a second
// software wait at the same refresh on a verified 60 Hz display. Keep the
// limiter for lower requests, thermal caps, variable/high refresh or unknown modes.
inline bool UseSoftwareFrameLimit(int cap, bool fifo, double refresh_hz, int display_max_hz=60) {
    return !(cap==60 && display_max_hz==60 && fifo && std::isfinite(refresh_hz) && refresh_hz>=59.0 && refresh_hz<=60.0);
}

inline int LowerRenderWidth(int current) {
    constexpr int tiers[] = {2560,2304,1920,1600,1472,1344,1280,1216,1088,1024,960,896,854,768,640};
    for (int tier : tiers) if (tier < current) return tier;
    return current;
}

// A failed allocation must not start another automatic growth attempt in this
// session. An explicit user selection may still request a different resolution.
struct RenderRecovery {
    double healthy_since = -1.0;
    double last_sample = -1.0;
    bool allocation_failed = false;
    void Reset() { healthy_since = -1.0; last_sample = -1.0; }
    void Failed() { allocation_failed = true; Reset(); }
    int Sample(double now, double headroom_mb, double gpu_used, double gpu_budget,
               bool pressure, bool cool, bool menu, int current, int desired) {
        const bool healthy = !allocation_failed && !pressure && cool &&
            std::isfinite(now) && std::isfinite(headroom_mb) &&
            std::isfinite(gpu_used) && std::isfinite(gpu_budget) &&
            gpu_budget > 0.0 && gpu_used >= 0.0 && gpu_used / gpu_budget <= 0.75 &&
            headroom_mb >= 2304.0 && current > 0 && desired > current;
        if (!healthy) { Reset(); return current; }
        if (last_sample < 0.0 || now < last_sample || now - last_sample > 5.0)
            healthy_since = now;
        last_sample = now;
        if (!menu || now - healthy_since < 60.0) return current;
        // Restore only a small step at a time, never past the user's request.
        // Leave extra margin for larger high-tier targets.
        const int ceiling = headroom_mb >= 3584.0 ? desired : std::min(desired,1600);
        const int next = std::min(ceiling,current + 128);
        if (next <= current) return current;
        Reset();
        return next;
    }
};

struct MobilePreset {
    int width;
    int fps;
    int shadows;
    int anisotropy;
    int texture_detail;
    float grain;
    bool bloom;
};
inline MobilePreset Preset(int index, bool high_tier) {
    if (index == 0) return {960,30,1,0,0,0.25f,false};
    if (index == 1) return {1280,60,1,2,1,0.25f,false};
    return {high_tier?1920:1600,60,high_tier?2:1,4,1,high_tier?0.5f:0.25f,high_tier};
}
}
