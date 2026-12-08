#import <UIKit/UIKit.h>
#include <atomic>
#include <SDL3/SDL.h>
#include "thermal_policy.h"

static std::atomic<bool> g_ios_memory_warning{false};

@interface PTIOSMemoryWarningObserver : NSObject
@end

@implementation PTIOSMemoryWarningObserver
+ (void)load {
    [[NSNotificationCenter defaultCenter] addObserverForName:UIApplicationDidReceiveMemoryWarningNotification
                                                      object:nil
                                                       queue:nil
                                                  usingBlock:^(__unused NSNotification* notification) {
        g_ios_memory_warning.store(true, std::memory_order_relaxed);
    }];
}
@end

bool PTIOSCanRestoreQuality() {
    NSProcessInfo* info = NSProcessInfo.processInfo;
    return info.thermalState == NSProcessInfoThermalStateNominal && !info.lowPowerModeEnabled;
}

bool PTIOSConsumeMemoryWarning() {
    return g_ios_memory_warning.exchange(false, std::memory_order_acq_rel);
}

static int g_effective_frame_limit=60;
static const char* g_frame_limit_reason="Normal";
int PTIOSGetEffectiveFrameLimit() { return g_effective_frame_limit; }
const char* PTIOSGetFrameLimitReason() { return g_frame_limit_reason; }

int PTIOSFrameLimit(int requested) {
    static pt::ios::ThermalPolicy policy;
    static double next_poll = 0;
    static int thermal = 0;
    static bool low_power = false;
    const double now = SDL_GetTicksNS() * 1e-9;
    if (now >= next_poll) {
        NSProcessInfo* info = NSProcessInfo.processInfo;
        thermal = static_cast<int>(info.thermalState);
        low_power = info.lowPowerModeEnabled;
        next_poll = now + 1;
    }
    const int effective = policy.FrameLimit(requested, thermal, low_power, now);
    g_effective_frame_limit=effective;
    g_frame_limit_reason=thermal>=3 ? "Critical thermal state" : low_power ? "Low Power Mode" : thermal>=2 ? "Serious thermal state" : policy.reduced ? "Thermal cooldown" : "Normal";
    static int last_thermal = -1;
    static int last_requested = -1;
    static int last_effective = -1;
    static bool last_low_power = false;
    if (thermal != last_thermal || low_power != last_low_power || requested != last_requested || effective != last_effective) {
        SDL_Log("ios: thermal state %d, low power %s, requested FPS limit %d, effective FPS limit %d",
                thermal, low_power ? "on" : "off", requested, effective);
        last_thermal = thermal;
        last_low_power = low_power;
        last_requested = requested;
        last_effective = effective;
    }
    return effective;
}
