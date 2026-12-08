#import <UIKit/UIKit.h>
#include <atomic>
#include <SDL3/SDL.h>
#include "thermal_policy.h"
#include "render_policy.h"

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

static bool g_thermal_effects_limited=false;
bool PTIOSThermalEffectsLimited() {
    NSProcessInfo* info=NSProcessInfo.processInfo;
    return g_thermal_effects_limited || info.thermalState>=NSProcessInfoThermalStateSerious || info.lowPowerModeEnabled;
}
static int g_effective_frame_limit=60;
static const char* g_frame_limit_reason="Normal";
int PTIOSGetEffectiveFrameLimit() { return g_effective_frame_limit; }
const char* PTIOSGetFrameLimitReason() { return g_frame_limit_reason; }

static int g_display_max_hz=60;
int PTIOSGetDisplayMaxHz() { return g_display_max_hz; }
int PTIOSFrameLimit(int requested, SDL_Window* window, bool menu) {
    static pt::ios::ThermalPolicy policy;
    static double next_poll = 0;
    static int thermal = 0;
    static bool low_power = false;
    const double now = SDL_GetTicksNS() * 1e-9;
    if (now >= next_poll) {
        NSProcessInfo* info = NSProcessInfo.processInfo;
        thermal = static_cast<int>(info.thermalState);
        low_power = info.lowPowerModeEnabled;
        UIWindow* ui_window=window ? (__bridge UIWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(window),SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER,nullptr) : nil;
        UIScreen* screen=ui_window.windowScene.screen ?: ui_window.screen;
        g_display_max_hz=screen && screen.maximumFramesPerSecond>0 ? static_cast<int>(screen.maximumFramesPerSecond) : 60;
        next_poll = now + 1;
    }
    const int display_cap=pt::ios::DisplayFrameLimit(requested,g_display_max_hz);
    const int thermal_cap=policy.FrameLimit(display_cap,thermal,low_power,now);
    g_thermal_effects_limited=policy.reduced || thermal>=2 || low_power;
    const int effective=menu ? std::min(thermal_cap,60) : thermal_cap;
    g_effective_frame_limit=effective;
    g_frame_limit_reason=thermal>=3 ? "Critical thermal state" : low_power ? "Low Power Mode" : thermal>=2 ? "Serious thermal state" : policy.reduced ? "Thermal cooldown" : thermal==1 && display_cap>60 ? "Fair thermal state" : policy.high_refresh_reduced && display_cap>60 ? "High-refresh cooldown" : menu && thermal_cap>60 ? "Menu limit" : display_cap<pt::ios::NormalizeFrameLimit(requested) ? "Display limit" : "Normal";
    static int last_thermal = -1;
    static int last_requested = -1;
    static int last_effective = -1;
    static bool last_low_power = false;
    if (thermal != last_thermal || low_power != last_low_power || requested != last_requested || effective != last_effective) {
        SDL_Log("ios: thermal state %d, low power %s, requested FPS limit %d, effective FPS limit %d (display max %d Hz)",
                thermal, low_power ? "on" : "off", requested, effective,g_display_max_hz);
        last_thermal = thermal;
        last_low_power = low_power;
        last_requested = requested;
        last_effective = effective;
    }
    return effective;
}
