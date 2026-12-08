#pragma once
#include <algorithm>
namespace pt::ios {
// NSProcessInfoThermalState: nominal=0, fair=1, serious=2, critical=3.
struct ThermalPolicy {
    bool reduced = false;
    double nominal_since = -1.0;
    double last_sample = -1.0;
    int FrameLimit(int requested, int thermal, bool low_power, double now) {
        // A suspended app or a gap in sampling cannot prove continuous cooling.
        if (last_sample < 0.0 || now < last_sample || now-last_sample > 5.0) nominal_since=-1.0;
        last_sample=now;
        if (thermal >= 2 || low_power) {
            reduced=true;
            nominal_since=-1.0;
        } else if (reduced) {
            if (thermal != 0) nominal_since=-1.0;
            else {
                if (nominal_since<0.0) nominal_since=now;
                if (now-nominal_since>=60.0) reduced=false;
            }
        }
        // Critical temperature warrants a lower ceiling than serious heat.
        const int cap=thermal>=3 ? 20 : reduced ? 30 : thermal==1 ? 60 : 120;
        return std::min(requested > 0 ? requested : 60, cap);
    }
};
}
