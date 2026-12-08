#include "../ios/render_policy.h"
#include "../ios/thermal_policy.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace pt::ios;

int main() {
    assert(NormalizeFrameLimit(0)==60);
    assert(NormalizeFrameLimit(-1)==60);
    assert(NormalizeFrameLimit(120)==120);
    assert(NormalizeFrameLimit(240)==120);
    assert(DisplayFrameLimit(120,60)==60);
    assert(DisplayFrameLimit(120,120)==120);
    assert(DisplayFrameLimit(120,0)==60);
    assert(DisplayFrameLimit(90,120)==90);
    assert(NormalizeFrameLimit(20)==20);
    assert(NormalizeFrameLimit(30)==30);
    assert(LowerRenderWidth(1920)==1600);
    assert(LowerRenderWidth(1280)==1216);
    assert(LowerRenderWidth(641)==640);
    assert(LowerRenderWidth(640)==640);
    assert(LowerRenderWidth(480)==480);
    assert(Preset(0,false).fps==30);
    assert(Preset(1,false).width==1280);
    assert(Preset(2,false).width==1600 && !Preset(2,false).bloom);
    assert(Preset(2,true).width==1920 && Preset(2,true).bloom);

    // Generic capabilities, not a chipset or model-name whitelist.
    assert(!HigherQualityHardware(4096,4096));
    assert(HigherQualityHardware(8192,512));
    assert(HigherQualityHardware(16384,1024));
    assert(!HigherQualityHardware(0,3072));
    assert(HigherQualityHardware(0,4096));
    assert(!HigherQualityEligible(4096,4096));
    assert(!HigherQualityEligible(8192,2048));
    assert(HigherQualityEligible(8192,3072));
    assert(HigherQualityEligible(16384,8192));
    assert(!HigherQualityEligible(0,3072));
    assert(HigherQualityEligible(0,4096));
    assert(!HigherQualityEligible(16384,std::numeric_limits<double>::quiet_NaN()));
    assert(StartupWidthCap(1024,false)==1344);
    assert(StartupWidthCap(4096,false)==1600);
    assert(StartupWidthCap(3072,true)==1920);
    assert(StartupWidthCap(std::numeric_limits<double>::quiet_NaN(),true)==960);
    assert(SelectableWidthCap(8192,100,1000,false)==1600);
    assert(SelectableWidthCap(6144,650,1000,true)==2560);
    assert(SelectableWidthCap(6144,680,1000,true)==2304);
    assert(SelectableWidthCap(4608,700,1000,true)==2304);
    assert(SelectableWidthCap(4608,701,1000,true)==1920);
    assert(SelectableWidthCap(8192,100,0,true)==1920);
    assert(SelectableWidthCap(8192,-1,1000,true)==1920);
    assert(SelectableWidthCap(8192,std::numeric_limits<double>::quiet_NaN(),1000,true)==1920);
    assert(LowerRenderWidth(2560)==2304);
    assert(LowerRenderWidth(2304)==1920);

    // Manual resolution may increase within a measured safe tier; unknown
    // budgets and active allocation failures must not permit an increase.
    assert(RuntimeWidthCap(968,700,1000,false)==896);
    assert(RuntimeWidthCap(1400,700,1000,false)==1024);
    assert(RuntimeWidthCap(2500,950,1000,false)==896);
    assert(RuntimeWidthCap(7000,600,1000,true)==2560);
    assert(ManualWidthCap(1400,700,1000,false,false,768)==1024);
    assert(ManualWidthCap(1400,700,1000,false,true,768)==768);
    assert(ManualWidthCap(1400,700,0,false,false,768)==768);
    assert(ManualWidthCap(400,700,1000,false,false,1024)==640);
    assert(ManualWidthLimit(1400,700,1000,false,false,768).reason==WidthLimitReason::Memory);
    assert(ManualWidthLimit(1400,700,0,false,false,768).reason==WidthLimitReason::UnknownBudget);
    assert(ManualWidthLimit(1400,900,1000,false,false,768).reason==WidthLimitReason::GpuBudget);
    assert(ManualWidthLimit(1400,700,1000,false,true,768).reason==WidthLimitReason::PendingAllocation);
    assert(ManualWidthLimit(400,700,1000,false,false,1024).width==640);
    assert(ManualWidthLimit(1400,700,1000,false,false,768).width==1024);

    // Every intermediate edit moves the deadline; only the last edit applies.
    RenderChange edit;
    assert(!edit.Consume(0));
    edit.Queue(10.0);
    assert(edit.pending && !edit.Consume(10.1));
    edit.Queue(10.15);
    assert(!edit.Consume(10.25));
    assert(edit.Consume(10.34));
    assert(!edit.pending && !edit.Consume(10.5));
    edit.Queue(11);
    edit.Cancel();
    assert(!edit.Consume(12));

    // Heat and interrupted cooldown must not cause immediate 60 FPS recovery.
    ThermalPolicy thermal;
    assert(thermal.FrameLimit(60,0,false,0)==60);
    assert(thermal.FrameLimit(60,2,false,1)==30);
    assert(thermal.FrameLimit(60,3,false,2)==20);
    assert(thermal.FrameLimit(20,2,false,3)==20);
    for (int i=4;i<64;++i) assert(thermal.FrameLimit(60,1,false,i)==30);
    assert(thermal.FrameLimit(60,1,false,64)==60);
    assert(thermal.FrameLimit(60,0,false,65)==60);
    for (int i=66;i<125;++i) assert(thermal.FrameLimit(60,0,false,i)==60);
    assert(thermal.FrameLimit(60,0,false,125)==60);
    assert(thermal.FrameLimit(60,0,true,126)==30);
    assert(thermal.FrameLimit(60,0,false,127)==30);
    assert(thermal.FrameLimit(60,0,false,200)==30);
    for (int i=201;i<260;++i) assert(thermal.FrameLimit(60,0,false,i)==30);
    assert(thermal.FrameLimit(60,0,false,260)==60);

    // Readable mips recover with available memory; hard limits remain.
    assert(TextureDimensionCap(200,2,false)==64);
    assert(TextureDimensionCap(400,2,false)==128);
    assert(TextureDimensionCap(700,2,false)==256);
    assert(TextureDimensionCap(968,1,false)==512);
    assert(TextureDimensionCap(1400,1,false)==512);
    assert(TextureDimensionCap(1400,2,false)==1024);
    assert(TextureDimensionCap(1400,2,true)==512);
    assert(TextureDimensionCap(2500,2,false)==2048);
    assert(TextureDimensionCap(2500,0,false)==512);
    assert(TextureDimensionCap(1536,2,false,true)==2048);
    assert(TextureDimensionCap(6144,2,false,true,true)==4096);
    assert(TextureDimensionCap(6144,2,false,true,false)==2048);
    assert(TextureDimensionCap(6144,2,false,false,true)==2048);
    assert(TextureDimensionCap(6144,2,true,true,true)==512);
    assert(TextureDimensionCap(6144,1,false,true,true)==2048);
    assert(TextureDimensionCap(1536,2,false,false)==1024);
    assert(TextureDimensionCap(1400,2,false,true)==1024);
    assert(TextureDimensionCap(1536,2,true,true)==512);
    assert(TextureDimensionCap(1536,1,false,true)==1024);
    assert(TextureDimensionCap(700,2,false,true)==256);
    assert(TextureDimensionCap(std::numeric_limits<double>::quiet_NaN(),2,false)==64);
    TexturePressureRecovery texture;
    for (int i=0;i<60;i+=2) assert(!texture.Sample(i,2000,700,1000,false));
    assert(texture.Sample(60,2000,700,1000,false));
    assert(!texture.Sample(62,2000,700,1000,true));
    assert(!texture.Sample(64,2000,700,0,false));
    assert(!texture.Sample(66,2000,900,1000,false));
    assert(!texture.Sample(68,2000,700,1000,false));
    assert(!texture.Sample(130,2000,700,1000,false));

    // The 60 Hz FIFO path must not double pace; lower, unknown, high refresh
    // and non-FIFO modes retain the software limiter.
    assert(!UseSoftwareFrameLimit(60,true,60));
    assert(!UseSoftwareFrameLimit(60,true,59.94));
    assert(UseSoftwareFrameLimit(30,true,60));
    assert(UseSoftwareFrameLimit(20,true,60));
    assert(UseSoftwareFrameLimit(60,false,60));
    assert(UseSoftwareFrameLimit(60,true,120));
    assert(UseSoftwareFrameLimit(60,true,0));
    assert(UseSoftwareFrameLimit(60,true,std::numeric_limits<double>::quiet_NaN()));

    ThermalPolicy high_refresh;
    assert(high_refresh.FrameLimit(120,0,false,0)==120);
    assert(high_refresh.FrameLimit(120,1,false,1)==60);
    assert(high_refresh.FrameLimit(120,2,false,2)==30);
    assert(high_refresh.FrameLimit(120,3,false,3)==20);
    for(int i=4;i<64;++i) assert(high_refresh.FrameLimit(120,0,false,i)==30);
    assert(high_refresh.FrameLimit(120,0,false,64)==120);
    assert(high_refresh.FrameLimit(120,0,true,65)==30);
    assert(UseSoftwareFrameLimit(60,true,60,120));
    assert(UseSoftwareFrameLimit(120,true,120,120));
    ThermalPolicy fair_recovery;
    assert(fair_recovery.FrameLimit(120,2,false,0)==30);
    for(int i=1;i<61;++i) assert(fair_recovery.FrameLimit(120,1,false,i)==30);
    assert(fair_recovery.FrameLimit(120,1,false,61)==60);
    for(int i=62;i<122;++i) assert(fair_recovery.FrameLimit(120,0,false,i)==60);
    assert(fair_recovery.FrameLimit(120,0,false,122)==120);
    EffectsPressure effects;
    assert(!effects.Sample(0,2000,500,1000,false,false));
    assert(effects.Sample(2,700,500,1000,false,false));
    for(int i=4;i<34;i+=2) assert(effects.Sample(i,2000,500,1000,false,false));
    assert(!effects.Sample(34,2000,500,1000,false,false));
    assert(effects.Sample(36,2000,500,1000,false,true));
    assert(effects.Sample(38,2000,500,1000,false,false));
    assert(effects.Sample(100,2000,500,1000,false,false));
    assert(effects.Sample(102,2000,960,1000,false,false));
    assert(effects.Sample(104,2000,500,1000,true,false));
    for(int i=106;i<136;i+=2) assert(effects.Sample(i,2000,500,1000,false,false));
    assert(!effects.Sample(136,2000,500,1000,false,false));
    RenderRecovery r;
    auto sample=[&](double t,bool menu=true,double headroom=3000.0,double used=700.0,double budget=1000.0,bool pressure=false,bool cool=true,int current=960,int desired=1600) {
        return r.Sample(t,headroom,used,budget,pressure,cool,menu,current,desired);
    };
    for(int t=0;t<60;t+=2) assert(sample(t)==960);
    assert(sample(60)==1088);
    assert(sample(62,true,3000,700,1000,false,true,1088)==1088);
    r.Reset();
    for(int t=0;t<=60;t+=2) assert(sample(t,false)==960);
    assert(sample(62,true)==1088);
    r.Reset();
    for(int t=0;t<60;t+=2) assert(sample(t)==960);
    assert(sample(60,true,3000,700,1000,true)==960);
    assert(sample(62)==960);
    r.Reset();
    for(int t=0;t<60;t+=2) assert(sample(t)==960);
    assert(sample(60,true,3000,700,1000,false,false)==960);
    assert(sample(62)==960);
    r.Reset();
    assert(sample(0)==960);
    assert(sample(60)==960); // suspension is not healthy observation time
    for(int t=62;t<120;t+=2) assert(sample(t)==960);
    assert(sample(120)==1088);
    r.Reset();
    for(int t=0;t<=60;t+=2) assert(sample(t,true,3000,700,0)==960);
    for(int t=0;t<=60;t+=2) assert(sample(t,true,3000,800,1000)==960);
    for(int t=0;t<=60;t+=2) assert(sample(t,true,2000)==960);
    assert(sample(62,true,std::numeric_limits<double>::quiet_NaN())==960);
    r.Reset();
    for(int t=0;t<60;t+=2) assert(sample(t,true,3000,700,1000,false,true,1500,1920)==1500);
    assert(sample(60,true,3000,700,1000,false,true,1500,1920)==1600);
    r.Reset();
    for(int t=0;t<60;t+=2) assert(sample(t,true,4000,700,1000,false,true,1600,1920)==1600);
    assert(sample(60,true,4000,700,1000,false,true,1600,1920)==1728);
    r.Reset();
    for(int t=0;t<60;t+=2) assert(sample(t,true,3000,700,1000,false,true,960,1000)==960);
    assert(sample(60,true,3000,700,1000,false,true,960,1000)==1000);
    r.Failed();
    for(int t=0;t<=180;t+=2) assert(sample(t)==960);
    r.Reset(); // manual selection does not re-enable automatic growth after failure
    for(int t=0;t<=180;t+=2) assert(sample(t)==960);
    std::cout << "iOS render policy tests passed\n";
}
