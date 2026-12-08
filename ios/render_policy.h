#pragma once
#include <algorithm>
#include <cmath>

namespace pt::ios {
inline int NormalizeFrameLimit(int requested) {
    return requested <= 0 ? 60 : std::clamp(requested, 1, 60);
}

inline int LowerRenderWidth(int current) {
    constexpr int tiers[] = {1920,1600,1472,1344,1280,1216,1088,1024,960,896,854,768,640};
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
