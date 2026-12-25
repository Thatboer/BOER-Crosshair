#include "reticle.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <tuple>
#include <vector>

namespace {
using boer::Reticle;
using Pixel=std::uint32_t;
using Image=std::vector<Pixel>;

struct Runner {
    int cases=0,failures=0;
    void check(const std::string& label,bool passed) {
        ++cases;
        if(!passed) {
            ++failures;
            if(failures<=30)std::cerr<<"FAIL "<<label<<"\n";
        }
    }
};
std::string tuple(std::initializer_list<int> values) {
    std::string out;
    for(int n:values)out+=(out.empty()?"":" / ")+std::to_string(n);
    return out;
}
unsigned component(Pixel p,int channel) {return (p>>(8*channel))&255u;}
unsigned alpha(Pixel p) {return component(p,3);}
Reticle shape(Reticle r,unsigned mask) {
    r.top=(mask&1)!=0;r.bottom=(mask&2)!=0;r.left=(mask&4)!=0;
    r.right=(mask&8)!=0;r.dot=(mask&16)!=0;r.ring=(mask&32)!=0;
    return r;
}
Reticle blank() {return shape(Reticle{},0);}
bool validRange(const Reticle&r){
    return r.length>=1&&r.length<=60&&r.gap>=0&&r.gap<=60&&
        r.thickness>=1&&r.thickness<=18&&r.dotSize>=1&&r.dotSize<=24&&
        r.ringRadius>=2&&r.ringRadius<=110&&r.outline>=0&&r.outline<=8&&
        r.opacity>=0&&r.opacity<=100&&r.angle>=0&&r.angle<=359&&
        r.offsetX>=-200&&r.offsetX<=200&&r.offsetY>=-200&&r.offsetY<=200&&
        r.color<=0xffffff&&r.outlineColor<=0xffffff;
}
bool premultiplied(Pixel p) {
    return component(p,0)<=alpha(p)&&component(p,1)<=alpha(p)&&component(p,2)<=alpha(p);
}
// Reference implementation: distance from an axis-aligned rectangle specified by its
// actual edge coordinates (not by the center/half-extent algorithm in production).
double rectangle(double x,double y,double l,double t,double r,double b){
    if(x>=l&&x<=r&&y>=t&&y<=b)return -std::min({x-l,r-x,y-t,b-y});
    const double dx=x<l?l-x:x>r?x-r:0;
    const double dy=y<t?t-y:y>b?y-b:0;
    return std::sqrt(dx*dx+dy*dy);
}
double dist(const Reticle&r,double x,double y) {
    double d=1e6;
    const double edge=r.gap,far=edge+r.length,h=r.thickness/2.0;
    if(r.top)d=std::min(d,rectangle(x,y,-h,-far,h,-edge));
    if(r.bottom)d=std::min(d,rectangle(x,y,-h,edge,h,far));
    if(r.left)d=std::min(d,rectangle(x,y,-far,-h,-edge,h));
    if(r.right)d=std::min(d,rectangle(x,y,edge,-h,far,h));
    const double radial=std::sqrt(x*x+y*y);
    if(r.dot)d=std::min(d,radial-r.dotSize/2.0);
    if(r.ring)d=std::min(d,std::max(r.ringRadius-h-radial,radial-(r.ringRadius+h)));
    return d;
}
double coverageReference(double d) {
    if(d<=-.5)return 1.0;
    if(d>=.5)return 0.0;
    return .5-d;
}
Pixel pack(const std::array<unsigned,4>& a) {
    return Pixel(a[0])|(Pixel(a[1])<<8)|(Pixel(a[2])<<16)|(Pixel(a[3])<<24);
}
unsigned rounded(double x) {return static_cast<unsigned>(std::floor(x+.5));}
struct Oracle {
    Reticle r;
    double c,s,cx,cy;
    Oracle(const Reticle& input,int w,int h,bool offsets):r(input) {
        const double theta=static_cast<double>(r.angle)*3.14159265358979323846/180.0;
        c=std::cos(theta);s=std::sin(theta);
        cx=w/2.0+(offsets?r.offsetX:0);
        cy=h/2.0+(offsets?r.offsetY:0);
    }
    Pixel at(int x,int y) const {
        const double dx=x+.5-cx,dy=y+.5-cy;
        // Transform the pixel into the reticle's unrotated basis.
        const double d=dist(r,dx*c+dy*s,-dx*s+dy*c);
        const double inner=coverageReference(d),outer=coverageReference(d-r.outline);
        const double f=r.opacity*inner/100.0;
        const double o=r.opacity*(outer-inner)/100.0;
        std::array<unsigned,4> v{};
        for(int k=0;k<3;++k)v[k]=rounded(component(r.color,k)*f+component(r.outlineColor,k)*o);
        v[3]=rounded(255*(f+o));
        return pack(v);
    }
};
Pixel composeReference(Pixel src,Pixel dst){
    // Classical premultiplied source-over, with 8-bit quantization after each input.
    const double transmitted=(255-alpha(src))/255.0;
    std::array<unsigned,4> v{};
    for(int k=0;k<4;++k)v[k]=std::min(255u,rounded(component(src,k)+component(dst,k)*transmitted));
    return pack(v);
}
bool pixelNear(Pixel got,Pixel expected,unsigned tolerance=1) {
    for(int k=0;k<4;++k){
        const int delta=static_cast<int>(component(got,k))-static_cast<int>(component(expected,k));
        if(std::abs(delta)>static_cast<int>(tolerance))return false;
    }
    return true;
}
bool compareOracle(const Image&actual,const Reticle&a,int w,int h,
                   bool offsets=false,const std::optional<Reticle>&b=std::nullopt) {
    if(actual.size()!=static_cast<std::size_t>(w)*h)return false;
    const Oracle first(a,w,h,offsets);
    const std::optional<Oracle> second=b?std::optional<Oracle>(Oracle(*b,w,h,offsets)):std::nullopt;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        const Pixel actualPixel=actual[static_cast<std::size_t>(y)*w+x];
        Pixel expected=first.at(x,y);
        if(second)expected=composeReference(second->at(x,y),expected);
        if(!premultiplied(actualPixel)||!pixelNear(actualPixel,expected,second?2u:1u))return false;
    }
    return true;
}

int geometry(Runner&t){
    const int start=t.cases;
    // Each tuple identifies one independently rendered shape/configuration/angle/canvas.
    // Rotation-invariant radial-only shapes run only their meaningful zero-angle case.
    const std::array<int,6> angles{0,13,29,47,61,78};
    const std::array<std::pair<int,int>,3> dimensions{{{41,42},{64,51},{83,83}}};
    for(unsigned mask=1;mask<64;++mask)for(int config=0;config<5;++config){
        Reticle r=shape(Reticle{},mask);
        const std::array<int,5> lens{4,7,12,16,23},gaps{0,3,6,8,12},widths{1,2,5,7,11},
            dots{1,4,7,11,19},rings{3,7,11,15,25},outlines{0,1,3,2,4},opacities{25,55,80,100,40};
        const std::array<Pixel,5> colors{0xffffffu,0xa3f620u,0x20c8ffu,0xf15a93u,0xffae36u};
        const std::array<Pixel,5> edges{0x151929u,0x5520bbu,0x113900u,0xfdf7d1u,0x2c1d54u};
        r.length=lens[config];r.gap=gaps[config];r.thickness=widths[config];r.dotSize=dots[config];
        r.ringRadius=rings[config];r.outline=outlines[config];r.opacity=opacities[config];
        r.color=colors[config];r.outlineColor=edges[config];
        for(int angle:angles){
            if(!(mask&15)&&angle!=0)continue;
            r.angle=angle;
            for(auto [w,h]:dimensions){
                t.check("bitmap mask/config/angle/w/h "+tuple({static_cast<int>(mask),config,angle,w,h}),
                    compareOracle(boer::render(r,w,h),r,w,h));
            }
        }
    }
    // Legal extreme dimensions and clipping, with genuinely different shapes.
    for(unsigned mask:{1u,2u,4u,8u,15u,16u,32u,63u})for(int angle:{0,33,91}){
        if(!(mask&15)&&angle!=0)continue;
        Reticle r=shape(Reticle{},mask);
        r.length=60;r.gap=60;r.thickness=18;r.dotSize=24;r.ringRadius=110;r.outline=8;
        r.opacity=100;r.color=0x7255ff;r.outlineColor=0x102030;r.angle=angle;
        // Large enough to verify the entire maximum geometry, and a clipped non-square canvas.
        for(auto [w,h]:std::array<std::pair<int,int>,2>{{{301,301},{109,76}}}){
            t.check("extreme geometry "+tuple({static_cast<int>(mask),angle,w,h}),
                    compareOracle(boer::render(r,w,h),r,w,h));
        }
    }
    // Zero opacity and no shape must be fully transparent, not just center-transparent.
    for(unsigned mask:{0u,1u,16u,32u,63u})for(int opacity:{0,100}){
        if(mask&&opacity)continue;
        Reticle r=shape(Reticle{},mask);r.opacity=opacity;
        const auto im=boer::render(r,33,34);
        t.check("transparency "+tuple({static_cast<int>(mask),opacity}),
            im.size()==33u*34u&&std::all_of(im.begin(),im.end(),[](Pixel p){return p==0;}));
    }
    return t.cases-start;
}
int layers(Runner&t){
    const int start=t.cases;
    const std::array<std::pair<int,int>,4> positions{{{0,0},{7,-5},{-18,11},{30,23}}};
    const std::array<std::pair<unsigned,unsigned>,4> masks{{{16,32},{15,16},{9,36},{63,17}}};
    const std::array<std::pair<int,int>,4> opacity{{{100,100},{25,70},{0,90},{70,0}}};
    const std::array<std::pair<int,int>,2> dims{{{51,49},{62,52}}};
    for(auto [maskA,maskB]:masks)for(auto [oa,ob]:opacity)for(auto [x,y]:positions)for(auto [w,h]:dims){
        Reticle a=shape(Reticle{},maskA),b=shape(Reticle{},maskB);
        a.length=8;a.gap=3;a.thickness=3;a.dotSize=9;a.ringRadius=10;a.outline=2;
        b.length=12;b.gap=5;b.thickness=4;b.dotSize=7;b.ringRadius=14;b.outline=1;
        a.color=0xf34f22;a.outlineColor=0x17316a;b.color=0x4ce8d2;b.outlineColor=0xffdba3;
        a.opacity=oa;b.opacity=ob;a.angle=23;b.angle=67;a.offsetX=-x/2;a.offsetY=-y/2;b.offsetX=x;b.offsetY=y;
        t.check("composition "+tuple({static_cast<int>(maskA),static_cast<int>(maskB),oa,ob,x,y,w,h}),
            compareOracle(boer::renderLayers(a,b,w,h),a,w,h,true,b));
    }
    // Independent single-layer translation and clipping at both ends of legal offsets.
    for(unsigned mask:{1u,16u,32u,63u})for(auto [x,y]:std::array<std::pair<int,int>,5>{{{-200,-200},{-24,12},{0,0},{25,-7},{200,200}}}){
        Reticle a=shape(Reticle{},mask);a.offsetX=x;a.offsetY=y;
        t.check("single visual layer offset "+tuple({static_cast<int>(mask),x,y}),
            compareOracle(boer::renderLayers(a,std::nullopt,51,49),a,51,49,true));
    }
    // Exact source-over expected colors for selected transparent/full/half center pixels.
    Reticle a=shape(Reticle{},16);a.dotSize=9;a.outline=0;a.color=0xff0000;
    Reticle b=a;b.color=0x0000ff;
    for(auto [oa,ob,expected]:std::array<std::tuple<int,int,Pixel>,6>{{{0,0,0u},{100,0,0xffff0000u},{0,100,0xff0000ffu},{100,100,0xff0000ffu},{50,50,0xc0400080u},{100,50,0xff7f0080u}}}){
        a.opacity=oa;b.opacity=ob;
        auto im=boer::renderLayers(a,b,33,33);
        t.check("exact stack center "+tuple({oa,ob}),im.size()==1089&&im[16*33+16]==expected);
    }
    return t.cases-start;
}
bool sameFields(const Reticle&a,const Reticle&b){
    return a.length==b.length&&a.gap==b.gap&&a.thickness==b.thickness&&a.dotSize==b.dotSize&&
        a.ringRadius==b.ringRadius&&a.outline==b.outline&&a.opacity==b.opacity&&a.angle==b.angle&&
        a.offsetX==b.offsetX&&a.offsetY==b.offsetY&&a.color==b.color&&a.outlineColor==b.outlineColor&&
        a.top==b.top&&a.bottom==b.bottom&&a.left==b.left&&a.right==b.right&&a.dot==b.dot&&a.ring==b.ring;
}
int boundaries(Runner&t){
    const int start=t.cases;
    struct Field{const char*name;int Reticle::*member;int lo,hi;};
    const std::array<Field,10> fields{{
        {"length",&Reticle::length,1,60},{"gap",&Reticle::gap,0,60},
        {"thickness",&Reticle::thickness,1,18},{"dotSize",&Reticle::dotSize,1,24},
        {"ringRadius",&Reticle::ringRadius,2,110},{"outline",&Reticle::outline,0,8},
        {"opacity",&Reticle::opacity,0,100},{"angle",&Reticle::angle,0,359},
        {"offsetX",&Reticle::offsetX,-200,200},{"offsetY",&Reticle::offsetY,-200,200}
    }};
    for(const auto&f:fields){
        const std::array<int,7> input{std::numeric_limits<int>::min(),f.lo-1,f.lo,(f.lo+f.hi)/2,f.hi,f.hi+1,std::numeric_limits<int>::max()};
        const std::array<int,7> expected{f.lo,f.lo,f.lo,(f.lo+f.hi)/2,f.hi,f.hi,f.hi};
        for(std::size_t i=0;i<input.size();++i){
            Reticle a{},target{};a.*(f.member)=input[i];target.*(f.member)=expected[i];
            t.check(std::string("clamp immutable-other-fields ")+f.name+" "+std::to_string(input[i]),
                sameFields(boer::clamp(a),target));
        }
    }
    for(Pixel color:{0x0u,0xffffffu,0x7f123456u,0xff89abcdu,0xffffffffu}){
        Reticle a{};a.color=color;a.outlineColor=~color;
        const auto r=boer::clamp(a);
        t.check("RGB upper bits stripped "+std::to_string(color),
            r.color==(color&0xffffffu)&&r.outlineColor==((~color)&0xffffffu));
    }
    for(auto [w,h]:std::array<std::pair<int,int>,10>{{{0,1},{1,0},{-1,10},{10,-1},{1025,1},{1,1025},{1,1},{1,1024},{1024,1},{1024,1024}}}){
        const bool valid=w>0&&h>0&&w<=1024&&h<=1024;
        const auto im=boer::render(blank(),w,h),layers=boer::renderLayers(blank(),std::nullopt,w,h);
        t.check("canvas allocation bounds "+tuple({w,h}),
            valid?(im.size()==static_cast<std::size_t>(w)*h&&layers.size()==im.size()&&std::all_of(im.begin(),im.end(),[](Pixel p){return p==0;})&&std::all_of(layers.begin(),layers.end(),[](Pixel p){return p==0;})):(im.empty()&&layers.empty()));
    }
    return t.cases-start;
}
int presets(Runner&t){
    const int start=t.cases;
    const auto gallery=boer::gallery();
    std::set<std::wstring> names;
    std::set<Image> images;
    t.check("gallery contains 24 built-in designs",gallery.size()==24);
    for(std::size_t i=0;i<gallery.size();++i){
        const auto&p=gallery[i];
        const auto im=boer::render(p.style,72,72);
        t.check("preset validity/distinct bitmap/oracle "+std::to_string(i),
            p.name&&*p.name&&names.insert(p.name).second&&images.insert(im).second&&
            validRange(p.style)&&std::any_of(im.begin(),im.end(),[](Pixel p){return p!=0;})&&
            compareOracle(im,p.style,72,72));
    }
    const auto defaults=boer::defaults();
    std::set<Image> slots;
    for(int i=0;i<boer::WeaponCount;++i){
        auto im=boer::render(defaults[i],65,65);
        t.check("default slot "+std::to_string(i),validRange(defaults[i])&&
            slots.insert(im).second&&compareOracle(im,defaults[i],65,65));
    }
    return t.cases-start;
}
int policy(Runner&t){
    const int start=t.cases;
    // These are documented conservative text exclusions, not tests of any game's actual
    // anticheat behavior and not a claim that other executable paths are supported.
    const std::array<std::wstring,12> banned{L"fortnite",L"call of duty",L"callofduty",L"call_of_duty",
        L"cod.exe",L"codhq",L"codwarfare",L"modernwarfare",L"blackops",L"warzone",L"ricochet",L"codlauncher"};
    auto convertCase=[](std::wstring s,int mode){
        for(std::size_t i=0;i<s.size();++i) {
            if(s[i]>=L'a'&&s[i]<=L'z'&&(mode==1||(mode==2&&i%2==0)))s[i]=static_cast<wchar_t>(s[i]-L'a'+L'A');
        }
        return s;
    };
    for(std::size_t i=0;i<banned.size();++i)for(int mode=0;mode<3;++mode){
        const auto word=convertCase(banned[i],mode);
        const std::array<std::wstring,3> paths{
            L"C:\\Synthetic fixture\\"+word+L"\\fixture.exe",
            L"D:\\QA test\\prefix-"+word+L"-suffix.exe",
            L"\\\\QAHost\\fixture\\"+word};
        for(std::size_t j=0;j<paths.size();++j)
            t.check("conservative exclusion "+tuple({static_cast<int>(i),mode,static_cast<int>(j)}),
                boer::blocked(paths[j])&&!boer::approved(paths[j],paths[j]));
    }
    const std::array<std::wstring,4> allowed{L"C:\\QA\\InertFixture.exe",L"D:\\Program Files\\VisualDesign.exe",
        L"\\\\TestShare\\Tools\\PreviewHost.exe",L"C:\\Fixtures\\alpha-123.exe"};
    for(std::size_t i=0;i<allowed.size();++i){
        const auto&target=allowed[i];
        std::wstring expectedLower=target;
        for(auto& c:expectedLower)if(c>=L'A'&&c<=L'Z')c=static_cast<wchar_t>(c-L'A'+L'a');
        const std::array<std::pair<std::wstring,bool>,5> choices{{
            {target,true},{expectedLower,true},{L"",false},{target+L".backup",false},{L"C:\\Elsewhere\\InertFixture.exe",false}}};
        for(std::size_t j=0;j<choices.size();++j)t.check("exact approval "+tuple({static_cast<int>(i),static_cast<int>(j)}),
            !boer::blocked(target)&&boer::lower(target)==expectedLower&&boer::approved(target,choices[j].first)==choices[j].second);
    }
    t.check("empty approval cannot match",!boer::approved(L"",L"")&&!boer::approved(L"",allowed[0]));
    const std::array<std::pair<std::wstring,std::wstring>,8> names{{
        {L"   Inert fixture  ",L"Inert fixture"},{L"\tAlpha\t",L"Alpha"},{L"\r\n",L""},
        {L"",L""},{L"A\nB",L"AB"},{L"Alpha  Beta",L"Alpha  Beta"},
        {std::wstring(60,L'x'),std::wstring(48,L'x')},{L"\u00e9mist",L"\u00e9mist"}}};
    for(std::size_t i=0;i<names.size();++i)t.check("profile name cleanup "+std::to_string(i),boer::cleanProfileName(names[i].first)==names[i].second);
    return t.cases-start;
}
}
int main(){
    Runner t;
    const auto begin=std::chrono::steady_clock::now();
    auto run=[&](const char*name,int(*suite)(Runner&)){
        const int failedBefore=t.failures,n=suite(t);
        std::cout<<name<<": "<<n<<" cases, "<<(t.failures-failedBefore)<<" failed\n";
    };
    run("Independent geometry and pixel oracle",geometry);
    run("Layer composition and positioning",layers);
    run("Input clamping and canvas boundaries",boundaries);
    run("Preset/default consistency",presets);
    run("Approval exclusions and profile names",policy);
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<"TOTAL "<<t.cases<<" distinct parameterized cases; "<<(t.cases-t.failures)<<" passed; "<<t.failures<<" failed; "<<ms<<" ms\n";
    // Cases are counted at the complete parameter-tuple level, not for individual pixels.
    return t.failures||t.cases<5000?1:0;
}

