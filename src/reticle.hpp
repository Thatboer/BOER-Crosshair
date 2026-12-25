#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <utility>
#include <optional>

namespace boer {
constexpr int Canvas = 512;
enum Weapon { General, Rifle, Shotgun, Sniper, WeaponCount };
inline constexpr std::array<const wchar_t*, WeaponCount> Weapons{L"General",L"AR / rifle",L"Shotgun",L"Sniper"};
struct Reticle {
    int length=12, gap=5, thickness=2, dotSize=3, ringRadius=18, outline=1, opacity=100, angle=0, offsetX=0, offsetY=0;
    std::uint32_t color=0x9aff75, outlineColor=0x090b13;
    bool top=true,bottom=true,left=true,right=true,dot=false,ring=false;
};
inline Reticle clamp(Reticle r) {
    r.length=std::clamp(r.length,1,60); r.gap=std::clamp(r.gap,0,60);
    r.thickness=std::clamp(r.thickness,1,18); r.dotSize=std::clamp(r.dotSize,1,24);
    r.ringRadius=std::clamp(r.ringRadius,2,110); r.outline=std::clamp(r.outline,0,8);
    r.opacity=std::clamp(r.opacity,0,100); r.angle=std::clamp(r.angle,0,359);
    r.offsetX=std::clamp(r.offsetX,-200,200); r.offsetY=std::clamp(r.offsetY,-200,200);
    r.color &= 0xffffff; r.outlineColor &= 0xffffff; return r;
}
inline std::array<Reticle,WeaponCount> defaults() {
    std::array<Reticle,WeaponCount> rs{};
    rs[Rifle].length=10; rs[Rifle].gap=5; rs[Rifle].color=0x7eeaff;
    rs[Shotgun].top=rs[Shotgun].bottom=rs[Shotgun].left=rs[Shotgun].right=false;
    rs[Shotgun].ring=true; rs[Shotgun].ringRadius=20; rs[Shotgun].color=0xffd27c;
    rs[Sniper].top=rs[Sniper].bottom=rs[Sniper].left=rs[Sniper].right=false;
    rs[Sniper].dot=true; rs[Sniper].dotSize=3; rs[Sniper].color=0xe6bdff;
    return rs;
}
struct Preset { const wchar_t* name; Reticle style; };
inline std::array<Preset,24> gallery() {
    auto make=[](auto adjust){Reticle r{};adjust(r);return clamp(r);};
    return {{
        {L"BOER Violet",make([](Reticle&r){r.color=0xbb8cff;r.dot=true;r.length=11;r.gap=5;})},
        {L"Pinpoint",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.dot=true;r.dotSize=3;r.color=0xf8f8ff;})},
        {L"Mint classic",make([](Reticle&r){r.color=0x9aff75;r.length=12;r.gap=5;})},
        {L"Ice T",make([](Reticle&r){r.color=0x70e9ff;r.top=false;r.length=12;r.gap=4;r.dot=true;})},
        {L"Amber circle",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.ring=true;r.ringRadius=21;r.color=0xffce75;})},
        {L"Starburst",make([](Reticle&r){r.angle=45;r.length=13;r.gap=3;r.color=0xf3acf9;})},
        {L"Dot + ring",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.ring=r.dot=true;r.ringRadius=15;r.dotSize=4;r.color=0x83d7fc;})},
        {L"Fine white",make([](Reticle&r){r.color=0xffffff;r.outline=1;r.thickness=1;r.length=10;r.gap=4;})},
        {L"Coral bracket",make([](Reticle&r){r.top=r.bottom=false;r.color=0xff8f9e;r.length=10;r.thickness=3;r.gap=7;})},
        {L"Lime focus",make([](Reticle&r){r.color=0xb9ff5c;r.dot=true;r.gap=8;r.length=8;r.thickness=3;})},
        {L"Midnight halo",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.ring=true;r.dot=true;r.color=0x17121f;r.outlineColor=0xf1e6ff;r.outline=2;r.ringRadius=14;})},
        {L"Compact gold",make([](Reticle&r){r.color=0xffe6b0;r.length=5;r.gap=2;r.dot=true;r.thickness=2;})},
        {L"Signal green",make([](Reticle&r){r.color=0x64ff96;r.length=17;r.gap=10;r.thickness=1;})},
        {L"Solar dot",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.dot=true;r.dotSize=5;r.color=0xffb847;})},
        {L"Ruby notch",make([](Reticle&r){r.top=false;r.length=6;r.gap=5;r.color=0xff526d;r.thickness=2;})},
        {L"Vapor ring",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.ring=true;r.ringRadius=11;r.color=0xbc7fff;r.thickness=2;})},
        {L"Arctic diamond",make([](Reticle&r){r.color=0x94dcff;r.angle=45;r.length=7;r.gap=7;r.dot=true;})},
        {L"Warm ivory",make([](Reticle&r){r.color=0xfff4d9;r.length=15;r.gap=2;r.thickness=1;})},
        {L"Laser orchid",make([](Reticle&r){r.color=0xeb75f7;r.length=5;r.gap=0;r.thickness=3;})},
        {L"Minimal teal",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.dot=true;r.dotSize=2;r.color=0x40ecce;})},
        {L"Polar halo",make([](Reticle&r){r.top=r.bottom=r.left=r.right=false;r.ring=true;r.ringRadius=26;r.thickness=1;r.color=0xe5f1ff;})},
        {L"Obsidian edge",make([](Reticle&r){r.color=0x242332;r.outlineColor=0xdcbcff;r.outline=2;r.length=10;r.gap=6;})},
        {L"Sunset bracket",make([](Reticle&r){r.top=r.bottom=false;r.color=0xff9d60;r.length=15;r.gap=12;r.thickness=2;})},
        {L"Neon halo",make([](Reticle&r){r.ring=true;r.dot=true;r.ringRadius=18;r.length=5;r.gap=23;r.color=0x73fcd2;})}
    }};
}
inline std::wstring cleanProfileName(std::wstring name) {
    if(name.size()>48)name.resize(48);
    name.erase(std::remove_if(name.begin(),name.end(),[](wchar_t c){return c<32||c==127;}),name.end());
    auto nonSpace=[](wchar_t c){return c!=L' '&&c!=L'\t';};
    auto begin=std::find_if(name.begin(),name.end(),nonSpace);
    auto end=std::find_if(name.rbegin(),name.rend(),nonSpace).base();
    return begin<end?std::wstring(begin,end):L"";
}
inline float boxDist(float x,float y,float cx,float cy,float hx,float hy) {
    float dx=std::fabs(x-cx)-hx, dy=std::fabs(y-cy)-hy;
    return std::hypot(std::max(0.f,dx),std::max(0.f,dy))+std::min(0.f,std::max(dx,dy));
}
inline float signedDistance(const Reticle& r,float x,float y) {
    float d=1000.f;
    float arm=static_cast<float>(r.length), half=static_cast<float>(r.thickness)/2.f;
    float c=static_cast<float>(r.gap)+arm/2.f;
    if(r.top)d=std::min(d,boxDist(x,y,0.f,-c,half,arm/2.f));
    if(r.bottom)d=std::min(d,boxDist(x,y,0.f,c,half,arm/2.f));
    if(r.left)d=std::min(d,boxDist(x,y,-c,0.f,arm/2.f,half));
    if(r.right)d=std::min(d,boxDist(x,y,c,0.f,arm/2.f,half));
    const float radial=std::hypot(x,y);
    if(r.dot)d=std::min(d,radial-static_cast<float>(r.dotSize)/2.f);
    if(r.ring)d=std::min(d,std::fabs(radial-static_cast<float>(r.ringRadius))-half);
    return d;
}
inline float coverage(float distance) { return std::clamp(.5f-distance,0.f,1.f); }
inline std::uint32_t pixel(float f,float o,std::uint32_t color,std::uint32_t outline,int opacity) {
    // Both coverage values describe union masks; the inner color sits on top of outline.
    const float alpha=static_cast<float>(opacity)/100.f;
    const float v=f*alpha, w=(std::max(o,f)-f)*alpha;
    const auto ch=[&](unsigned shift){return static_cast<unsigned>(std::lround(static_cast<float>((color>>shift)&255)*v+static_cast<float>((outline>>shift)&255)*w));};
    const auto a=static_cast<unsigned>(std::lround((v+w)*255.f));
    return (a<<24)|(ch(16)<<16)|(ch(8)<<8)|ch(0);
}
inline std::vector<std::uint32_t> render(Reticle in,int width=Canvas,int height=Canvas) {
    Reticle r=clamp(in);
    if(width<=0||height<=0||width>1024||height>1024)return {};
    std::vector<std::uint32_t> pixels(static_cast<std::size_t>(width)*height);
    if(!r.opacity || !(r.top||r.bottom||r.left||r.right||r.dot||r.ring))return pixels;
    const float a=static_cast<float>(r.angle)*3.14159265358979323846f/180.f;
    const float c=std::cos(a), s=std::sin(a);
    const float cx=static_cast<float>(width)/2.f, cy=static_cast<float>(height)/2.f;
    constexpr int extent=180; // maximum legal shape with outline and rotation
    for(int y=std::max(0,static_cast<int>(cy)-extent);y<std::min(height,static_cast<int>(cy)+extent);++y)
        for(int x=std::max(0,static_cast<int>(cx)-extent);x<std::min(width,static_cast<int>(cx)+extent);++x) {
            float dx=static_cast<float>(x)+.5f-cx,dy=static_cast<float>(y)+.5f-cy;
            const float dist=signedDistance(r,c*dx+s*dy,c*dy-s*dx);
            const float fill=coverage(dist), outline=coverage(dist-static_cast<float>(r.outline));
            if(fill>0||outline>0)pixels[static_cast<std::size_t>(y)*width+x]=pixel(fill,outline,r.color,r.outlineColor,r.opacity);
        }
    return pixels;
}
// Compose two visual reticles on a common, centered transparent canvas.
inline std::uint32_t overPremultiplied(std::uint32_t src,std::uint32_t dst) {
    const unsigned inv=255u-(src>>24);
    auto channel=[&](unsigned shift){return std::min(255u,((src>>shift)&255u)+(((dst>>shift)&255u)*inv+127u)/255u);};
    return (channel(24)<<24)|(channel(16)<<16)|(channel(8)<<8)|channel(0);
}
inline std::vector<std::uint32_t> renderLayers(const Reticle& base,const std::optional<Reticle>& extra,int width=Canvas,int height=Canvas) {
    if(width<=0||height<=0||width>1024||height>1024)return {};
    std::vector<std::uint32_t> result(static_cast<std::size_t>(width)*height);
    const auto paint=[&](Reticle r){
        r=clamp(r);
        if(!r.opacity||!(r.top||r.bottom||r.left||r.right||r.dot||r.ring))return;
        const float a=static_cast<float>(r.angle)*3.14159265358979323846f/180.f;
        const float c=std::cos(a),s=std::sin(a);
        const float cx=static_cast<float>(width)/2.f+static_cast<float>(r.offsetX),cy=static_cast<float>(height)/2.f+static_cast<float>(r.offsetY);
        constexpr int extent=180;
        for(int y=std::max(0,static_cast<int>(std::floor(cy))-extent);y<std::min(height,static_cast<int>(std::ceil(cy))+extent);++y)
            for(int x=std::max(0,static_cast<int>(std::floor(cx))-extent);x<std::min(width,static_cast<int>(std::ceil(cx))+extent);++x){
                const float dx=static_cast<float>(x)+.5f-cx,dy=static_cast<float>(y)+.5f-cy;
                const float dist=signedDistance(r,c*dx+s*dy,c*dy-s*dx);
                const float fill=coverage(dist),outline=coverage(dist-static_cast<float>(r.outline));
                if(fill>0||outline>0){
                    auto& dst=result[static_cast<std::size_t>(y)*width+x];
                    dst=overPremultiplied(pixel(fill,outline,r.color,r.outlineColor,r.opacity),dst);
                }
            }
    };
    paint(base);
    if(extra)paint(*extra);
    return result;
}
inline std::uint32_t blend(std::uint32_t src,std::uint32_t bg) {
    unsigned a=src>>24, inv=255-a;
    auto channel=[&](unsigned sh){return std::min(255u,((src>>sh)&255u)+(((bg>>sh)&255u)*inv+127)/255);};
    return 0xff000000u|(channel(16)<<16)|(channel(8)<<8)|channel(0);
}
inline std::wstring lower(std::wstring s) {
    for(auto& c:s)if(c>=L'A'&&c<=L'Z') c=static_cast<wchar_t>(c-L'A'+L'a');
    return s;
}
inline bool blocked(std::wstring path) {
    // Conservative exclusions. Path is a regular user-selected executable, never game-memory data.
    path=lower(std::move(path));
    constexpr std::array<const wchar_t*,12> terms{
        L"fortnite",L"call of duty",L"callofduty",L"call_of_duty",L"cod.exe",L"codhq",L"codwarfare",
        L"modernwarfare",L"blackops",L"warzone",L"ricochet",L"codlauncher"
    };
    return std::any_of(terms.begin(),terms.end(),[&](const wchar_t* t){return path.find(t)!=std::wstring::npos;});
}
inline bool approved(const std::wstring& focused,const std::wstring& allowed) {
    return !focused.empty()&&!allowed.empty()&&!blocked(focused)&&!blocked(allowed)&&lower(focused)==lower(allowed);
}
}

