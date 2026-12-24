#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <utility>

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
