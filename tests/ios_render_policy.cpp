#include "../ios/render_policy.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace pt::ios;

int main() {
    assert(NormalizeFrameLimit(0)==60);
    assert(NormalizeFrameLimit(-1)==60);
    assert(NormalizeFrameLimit(120)==60);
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
