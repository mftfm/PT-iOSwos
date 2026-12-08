#pragma once
#include <algorithm>
namespace pt::ios {
// NSProcessInfoThermalState: nominal=0, fair=1, serious=2, critical=3.
struct ThermalPolicy {
    bool reduced = false;
    bool high_refresh_reduced = false;
    double cool_since = -1.0;
    double nominal_since = -1.0;
    double last_sample = -1.0;
    int FrameLimit(int requested, int thermal, bool low_power, double now) {
        // A suspended app or a gap in sampling cannot prove continuous cooling.
        if (last_sample < 0.0 || now < last_sample || now-last_sample > 5.0) cool_since=nominal_since=-1.0;
        last_sample=now;
        if (thermal >= 2 || low_power) {
            reduced=true;
            high_refresh_reduced=true;
            cool_since=nominal_since=-1.0;
        } else {
            // A sustained fair/nominal state permits recovery to 60 FPS.
            // High refresh requires its own continuous nominal interval.
            if (reduced) {
                if (cool_since<0.0) cool_since=now;
                if (now-cool_since>=60.0) reduced=false;
            }
            if (thermal==0) {
                if (nominal_since<0.0) nominal_since=now;
                if (now-nominal_since>=60.0) high_refresh_reduced=false;
            } else {
                high_refresh_reduced=true;
                nominal_since=-1.0;
            }
        }
        const int cap=thermal>=3 ? 20 : reduced ? 30 : (thermal==1 || high_refresh_reduced) ? 60 : 120;
        return std::min(requested > 0 ? requested : 60, cap);
    }
};
}
