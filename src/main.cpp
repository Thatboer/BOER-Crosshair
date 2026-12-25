#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <array>
#include <string>
#include <vector>
#include <filesystem>
#include <cwchar>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <climits>
#include <algorithm>
#include <optional>
#include "reticle.hpp"

using namespace boer;
namespace {
constexpr UINT RefreshMsg=WM_APP+1, TrayMsg=WM_APP+2;
constexpr const wchar_t* EditorTitle=L"BOER Crosshair 0.4.1 — BOER Studio";
constexpr int IdGame=100,IdWeapon=101,IdAdd=102,IdRemove=103,IdEnable=104,IdSave=105,
    IdReset=106,IdExport=107,IdImport=108,IdColorChoose=109,IdOutlineChoose=110,
    IdApplyKeys=111,IdBg=112,IdZoom=113,IdStatus=114,IdQuit=115,IdRename=116,IdDuplicate=117,IdGallery=118,IdProfileExport=119,IdProfileImport=120,IdOnboarding=121,IdPath=122,IdState=123,IdTabDesign=130,IdTabGallery=131,IdTabProfiles=132,IdTabKeys=133,IdSlotBase=140,IdPresetBase=150,IdDiscover=370,IdSaved=371,IdBrowsePrev=372,IdBrowseNext=373,IdSettingsLayer=374,IdSizeValue=375,IdXValue=376,IdYValue=377,IdSettings=162,IdSearch=163,IdCategory=164,IdSavedSearch=165,IdSavedCategory=166,IdSavedPrev=167,IdSavedNext=168,IdSavedCount=169,IdBrowseCount=170,IdSaveDesign=171,IdLayer=172,IdLayerAdd=173,IdLayerRemove=174,IdLayerCopy=175,IdCenter=176,IdSizeDown=177,IdSizeUp=178,IdPosLeft=179,IdPosRight=180,IdPosUp=181,IdPosDown=182,IdSavedDelete=183,IdSavedRename=184,IdDiscoverCount=185,IdDiscoverBrowse=186,IdDiscoverDesign=187,IdDiscoverSaved=188,IdDiscoverRandom=189;
constexpr int IdBrowseSaveBase=400,IdSavedCardBase=420,IdSavedStarBase=440,IdFeaturedBase=460;
constexpr int NumericBase=200, FlagBase=220, ColorID=240,OutlineColorID=241,HotkeyBase=250,NumericSpinBase=300,SliderBase=350;
constexpr std::array<int,10> Minimum{1,0,1,1,2,0,0,0,-200,-200};
constexpr std::array<int,10> Maximum{60,60,18,24,110,8,100,359,200,200};
constexpr int TrayEditor=500,TrayToggle=501,TrayExit=502,TrayWeaponBase=510;
constexpr COLORREF Ink=RGB(231,227,242),Muted=RGB(168,161,190),Surface=RGB(17,18,27), Accent=RGB(183,153,255);
constexpr std::array<const wchar_t*,10> Fields{L"Arm length",L"Center gap",L"Thickness",L"Dot diameter",L"Ring radius",L"Outline",L"Opacity %",L"Rotation °",L"Offset X",L"Offset Y"};
constexpr std::array<int Reticle::*,10> Members{&Reticle::length,&Reticle::gap,&Reticle::thickness,&Reticle::dotSize,&Reticle::ringRadius,&Reticle::outline,&Reticle::opacity,&Reticle::angle,&Reticle::offsetX,&Reticle::offsetY};
constexpr std::array<const wchar_t*,6> Flags{L"Top arm",L"Bottom arm",L"Left arm",L"Right arm",L"Center dot",L"Ring"};
constexpr std::array<bool Reticle::*,6> FlagMembers{&Reticle::top,&Reticle::bottom,&Reticle::left,&Reticle::right,&Reticle::dot,&Reticle::ring};
constexpr int KeyCount=9;
constexpr std::array<const wchar_t*,KeyCount> HotkeyLabels{L"Next weapon",L"Previous weapon",L"Toggle overlay",L"Open editor",L"General",L"AR / rifle",L"Shotgun",L"Sniper",L"Quick editor"};
constexpr std::array<WORD,KeyCount> DefaultKeys{
    MAKEWORD(VK_F6,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F7,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F8,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F9,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F2,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F3,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F4,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD(VK_F5,HOTKEYF_CONTROL|HOTKEYF_SHIFT),
    MAKEWORD('E',HOTKEYF_CONTROL)
};
struct Game {
    std::wstring path,name;
    std::array<Reticle,WeaponCount> styles=defaults();
    int active=0;
    std::array<std::optional<Reticle>,WeaponCount> extra{};
};
struct SavedDesign {std::wstring name; Reticle style; std::optional<Reticle> extra; bool favorite=false;};
struct App {
    HINSTANCE instance=nullptr;
    HWND editor=nullptr,preview=nullptr,overlay=nullptr,activeWindow=nullptr,quick=nullptr,quickPreview=nullptr,quickTarget=nullptr;
    bool quickRegistered=false;
    int quickPreset=0;
    UINT taskbarCreated=0,dpi=96,layoutDpi=96;
    HFONT font=nullptr,heading=nullptr,smallFont=nullptr;
    HBRUSH dark=nullptr,field=nullptr;
    HWINEVENTHOOK foregroundHook=nullptr,locationHook=nullptr,minimizeHook=nullptr;
    std::vector<std::array<int,4>> layoutBounds;
    std::vector<HWND> layoutControls;
    std::vector<int> layoutFonts,layoutPages;
    int page=0,buildingPage=-1,selectedLayer=0,browsePage=0,savedPage=0,savedSelected=-1;
    std::vector<SavedDesign> saved;
    std::array<int,12> browseMap{},savedMap{};
    std::filesystem::path config;
    std::vector<Game> games{Game{L"",L"Default designer",defaults(),0}};
    std::array<WORD,KeyCount> keys=DefaultKeys;
    int selectedGame=0,selectedWeapon=0,activeGame=-1,background=0,zoom=1;
    bool enabled=false,loading=false,dirty=false,tray=false,layerReady=false,benchmark=false;
    NOTIFYICONDATAW notify{};
    Reticle rendered{};
    std::optional<Reticle> renderedExtra;
    RECT renderedClip{};
} app;
bool sameStyle(const Reticle&a,const Reticle&b){
    for(auto m:Members)if(a.*m!=b.*m)return false;
    for(auto m:FlagMembers)if(a.*m!=b.*m)return false;
    return a.color==b.color&&a.outlineColor==b.outlineColor;
}
bool sameExtra(const std::optional<Reticle>&a,const std::optional<Reticle>&b){return a.has_value()==b.has_value()&&(!a||sameStyle(*a,*b));}
HWND control(int id){return GetDlgItem(app.editor,id);}
std::wstring textOf(HWND h,int limit=1024){
    if(!h)return L"";
    int n=std::min(GetWindowTextLengthW(h),limit);
    std::wstring s(static_cast<std::size_t>(n)+1,L'\0');
    n=GetWindowTextW(h,s.data(),n+1);s.resize(static_cast<std::size_t>(n));return s;
}
void setStatus(const std::wstring&s){if(app.editor)SetWindowTextW(control(IdStatus),s.c_str());}
std::wstring lastName(const std::wstring&p){return std::filesystem::path(p).filename().wstring();}
std::wstring hex(std::uint32_t v){wchar_t b[8]{};swprintf_s(b,L"#%06X",static_cast<unsigned>(v&0xffffff));return b;}
std::optional<std::uint32_t> parseColor(std::wstring s){
    if(!s.empty()&&s[0]==L'#')s.erase(0,1);
    if(s.size()!=6)return {};
    for(auto c:s)if(!((c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')||(c>=L'A'&&c<=L'F')))return {};
    return static_cast<std::uint32_t>(std::stoul(s,nullptr,16));
}
std::wstring iniRead(const std::filesystem::path&f,const std::wstring&section,const wchar_t*key,const std::wstring&def=L""){
    std::vector<wchar_t>b(32768);
    DWORD n=GetPrivateProfileStringW(section.c_str(),key,def.c_str(),b.data(),static_cast<DWORD>(b.size()),f.c_str());
    return std::wstring(b.data(),n);
}
int iniInt(const std::filesystem::path&f,const std::wstring&s,const wchar_t*k,int def){
    return static_cast<int>(GetPrivateProfileIntW(s.c_str(),k,def,f.c_str()));
}
bool iniWrite(const std::filesystem::path&f,const std::wstring&s,const wchar_t*k,const std::wstring&v){
    return WritePrivateProfileStringW(s.c_str(),k,v.c_str(),f.c_str())!=FALSE;
}
bool iniWrite(const std::filesystem::path&f,const std::wstring&s,const wchar_t*k,int v){return iniWrite(f,s,k,std::to_wstring(v));}
void ensureUnicodeIni(const std::filesystem::path& p){
    if(std::filesystem::exists(p))return;
    HANDLE h=CreateFileW(p.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h!=INVALID_HANDLE_VALUE){ const wchar_t bom=0xfeff;DWORD n=0;WriteFile(h,&bom,sizeof(bom),&n,nullptr);CloseHandle(h);}
}
Reticle readStyle(const std::filesystem::path&p,const std::wstring&s,Reticle r){
    for(std::size_t i=0;i<Members.size();++i)r.*Members[i]=iniInt(p,s,Fields[i],r.*Members[i]);
    for(std::size_t i=0;i<FlagMembers.size();++i)r.*FlagMembers[i]=iniInt(p,s,Flags[i],r.*FlagMembers[i]?1:0)!=0;
    if(auto c=parseColor(iniRead(p,s,L"Color",hex(r.color))))r.color=*c;
    if(auto c=parseColor(iniRead(p,s,L"OutlineColor",hex(r.outlineColor))))r.outlineColor=*c;
    return clamp(r);
}
bool writeStyle(const std::filesystem::path&p,const std::wstring&s,Reticle r){
    r=clamp(r);bool ok=true;
    for(std::size_t i=0;i<Members.size();++i)ok=iniWrite(p,s,Fields[i],r.*Members[i])&&ok;
    for(std::size_t i=0;i<FlagMembers.size();++i)ok=iniWrite(p,s,Flags[i],r.*FlagMembers[i]?1:0)&&ok;
    ok=iniWrite(p,s,L"Color",hex(r.color))&&ok;
    return iniWrite(p,s,L"OutlineColor",hex(r.outlineColor))&&ok;
}
std::wstring gameSection(int i){return L"Profile"+std::to_wstring(i);}
std::wstring weaponSection(int i,int w){return gameSection(i)+L".Weapon"+std::to_wstring(w);}
std::wstring extraSection(const std::wstring&s){return s+L".Layer2";}
std::optional<Reticle> readExtra(const std::filesystem::path&p,const std::wstring&s){if(iniInt(p,s,L"ExtraLayer",0)!=1)return {};return readStyle(p,extraSection(s),Reticle{});}
bool writeExtra(const std::filesystem::path&p,const std::wstring&s,const std::optional<Reticle>&r){return iniWrite(p,s,L"ExtraLayer",r?1:0)&&(!r||writeStyle(p,extraSection(s),*r));}
std::wstring savedSection(int i){return L"Saved"+std::to_wstring(i);}
void loadConfig(){
    app.games={Game{L"",L"Default designer",defaults(),0}};
    const auto&p=app.config;
    for(int w=0;w<WeaponCount;++w){app.games[0].styles[w]=readStyle(p,weaponSection(0,w),app.games[0].styles[w]);app.games[0].extra[w]=readExtra(p,weaponSection(0,w));}
    app.selectedWeapon=std::clamp(iniInt(p,L"General",L"DefaultWeapon",0),0,WeaponCount-1);
    app.games[0].active=app.selectedWeapon;
    app.background=std::clamp(iniInt(p,L"General",L"PreviewBackground",0),0,2);
    app.zoom=std::clamp(iniInt(p,L"General",L"PreviewZoom",1),1,3);
    int count=std::clamp(iniInt(p,L"General",L"Profiles",0),0,24);
    for(int i=1;i<=count;++i){
        auto path=iniRead(p,gameSection(i),L"Path");
        // A profile isn't granted authority merely by importing a reticle. Stored profiles were explicitly selected.
        if(path.empty()||blocked(path)||std::any_of(app.games.begin(),app.games.end(),[&](const Game&g){return approved(path,g.path);}))continue;
        auto name=cleanProfileName(iniRead(p,gameSection(i),L"Name",lastName(path)));
        Game g{path,name.empty()?lastName(path):name,defaults(),std::clamp(iniInt(p,gameSection(i),L"Weapon",0),0,WeaponCount-1)};
        for(int w=0;w<WeaponCount;++w){g.styles[w]=readStyle(p,weaponSection(i,w),g.styles[w]);g.extra[w]=readExtra(p,weaponSection(i,w));}
        app.games.push_back(std::move(g));
    }
    for(std::size_t i=0;i<app.keys.size();++i)app.keys[i]=static_cast<WORD>(std::clamp(iniInt(p,L"Hotkeys",HotkeyLabels[i],app.keys[i]),0,65535));
    app.selectedGame=std::clamp(iniInt(p,L"General",L"EditorProfile",0),0,static_cast<int>(app.games.size())-1);
    app.selectedWeapon=app.games[app.selectedGame].active;
    app.enabled=false;app.selectedLayer=0;app.saved.clear();
    const int savedCount=std::clamp(iniInt(p,L"General",L"SavedDesigns",0),0,48);
    for(int i=0;i<savedCount;++i){auto section=savedSection(i);auto name=cleanProfileName(iniRead(p,section,L"Name"));if(!name.empty())app.saved.push_back({name,readStyle(p,section,Reticle{}),readExtra(p,section),iniInt(p,section,L"Favorite",0)==1});}
    // Every launch starts paused, intentionally.
}
std::filesystem::path tempSibling(const std::filesystem::path& p) {
    return std::filesystem::path(p.wstring()+L".tmp-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
}
bool commitIni(const std::filesystem::path& temporary,const std::filesystem::path& destination){
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,temporary.c_str());
    if(MoveFileExW(temporary.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,destination.c_str());return true;
    }
    DeleteFileW(temporary.c_str());return false;
}
bool saveConfig(){
    std::filesystem::path temporary;
    try{
        std::filesystem::create_directories(app.config.parent_path());temporary=tempSibling(app.config);
        ensureUnicodeIni(temporary);
        bool ok=iniWrite(temporary,L"General",L"Profiles",static_cast<int>(app.games.size())-1);
        ok=iniWrite(temporary,L"General",L"DefaultWeapon",app.games[0].active)&&ok;
        ok=iniWrite(temporary,L"General",L"EditorProfile",app.selectedGame)&&ok;
        ok=iniWrite(temporary,L"General",L"PreviewBackground",app.background)&&ok;
        ok=iniWrite(temporary,L"General",L"PreviewZoom",app.zoom)&&ok;
        for(std::size_t i=0;i<app.games.size();++i){
            const auto&g=app.games[i];
            ok=iniWrite(temporary,gameSection(static_cast<int>(i)),L"Path",g.path)&&ok;
            ok=iniWrite(temporary,gameSection(static_cast<int>(i)),L"Name",g.name)&&ok;
            ok=iniWrite(temporary,gameSection(static_cast<int>(i)),L"Weapon",g.active)&&ok;
            for(int w=0;w<WeaponCount;++w){auto section=weaponSection(static_cast<int>(i),w);ok=writeStyle(temporary,section,g.styles[w])&&writeExtra(temporary,section,g.extra[w])&&ok;}
        }
        ok=iniWrite(temporary,L"General",L"SavedDesigns",static_cast<int>(app.saved.size()))&&ok;
        for(std::size_t i=0;i<app.saved.size();++i){auto section=savedSection(static_cast<int>(i));const auto&d=app.saved[i];ok=iniWrite(temporary,section,L"Name",d.name)&&iniWrite(temporary,section,L"Favorite",d.favorite?1:0)&&writeStyle(temporary,section,d.style)&&writeExtra(temporary,section,d.extra)&&ok;}
        for(std::size_t i=0;i<app.keys.size();++i)ok=iniWrite(temporary,L"Hotkeys",HotkeyLabels[i],app.keys[i])&&ok;
        if(ok&&commitIni(temporary,app.config)){app.dirty=false;return true;}
        DeleteFileW(temporary.c_str());return false;
    }catch(...){if(!temporary.empty())DeleteFileW(temporary.c_str());return false;}
}
std::optional<int> strictInt(const std::wstring& t){
    if(t.empty()||t.size()>10)return {};
    std::size_t index=t[0]==L'-'?1:0;if(index==t.size())return {};
    for(;index<t.size();++index)if(t[index]<L'0'||t[index]>L'9')return {};
    try{std::size_t used=0;long long v=std::stoll(t,&used);if(used!=t.size()||v<INT_MIN||v>INT_MAX)return {};return static_cast<int>(v);}catch(...){return {};}
}
std::optional<Reticle> readStrictStyle(const std::filesystem::path&p,const std::wstring&section){
    Reticle r{};
    for(std::size_t i=0;i<Members.size();++i){
        auto value=strictInt(iniRead(p,section,Fields[i]));if(!value)return {};r.*Members[i]=*value;
    }
    for(std::size_t i=0;i<FlagMembers.size();++i){
        auto value=strictInt(iniRead(p,section,Flags[i]));if(!value||(*value!=0&&*value!=1))return {};r.*FlagMembers[i]=*value!=0;
    }
    auto color=parseColor(iniRead(p,section,L"Color"));
    auto outline=parseColor(iniRead(p,section,L"OutlineColor"));
    if(!color||!outline)return {};r.color=*color;r.outlineColor=*outline;
    if(!sameStyle(r,clamp(r)))return {};
    return r;
}
bool validImportSize(const std::filesystem::path&p){
    std::error_code ec;auto n=std::filesystem::file_size(p,ec);
    return !ec&&n>0&&n<=65536;
}
std::wstring foregroundPath(HWND h){
    if(!h)return L"";
    DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(!pid||pid==GetCurrentProcessId())return L"";
    HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!proc)return L"";
    std::wstring path(32768,L'\0');DWORD n=static_cast<DWORD>(path.size());
    BOOL ok=QueryFullProcessImageNameW(proc,0,path.data(),&n);
    CloseHandle(proc);
    if(!ok)return L"";
    path.resize(n);return path;
}
UINT modifiers(WORD key);
void closeQuick(bool restore=false){HWND target=app.quickTarget;app.quickTarget=nullptr;if(app.quick){DestroyWindow(app.quick);app.quick=nullptr;app.quickPreview=nullptr;}if(restore&&target&&IsWindow(target)&&!IsIconic(target))SetForegroundWindow(target);}
void quickRegistration(bool active){if(!active&&app.quickRegistered){UnregisterHotKey(app.editor,HotkeyBase+8);app.quickRegistered=false;}else if(active&&!app.quickRegistered){WORD k=app.keys[8];app.quickRegistered=RegisterHotKey(app.editor,HotkeyBase+8,modifiers(k),LOBYTE(k))!=FALSE;}}
void hideOverlay(){closeQuick();quickRegistration(false);if(app.overlay)ShowWindow(app.overlay,SW_HIDE);app.activeWindow=nullptr;app.activeGame=-1;}
bool displayOverlay(const Reticle& r,const RECT&bounds,const std::optional<Reticle>& extra={}){
    if(!app.overlay)return false;
    const int size=extra?768:Canvas;
    const int cx=bounds.left+(bounds.right-bounds.left)/2+(extra?0:r.offsetX);
    const int cy=bounds.top+(bounds.bottom-bounds.top)/2+(extra?0:r.offsetY);
    POINT dest{cx-size/2,cy-size/2};
    RECT clip{std::clamp(static_cast<int>(bounds.left-dest.x),0,size),std::clamp(static_cast<int>(bounds.top-dest.y),0,size),std::clamp(static_cast<int>(bounds.right-dest.x),0,size),std::clamp(static_cast<int>(bounds.bottom-dest.y),0,size)};
    if(clip.left>=clip.right||clip.top>=clip.bottom)return false;
    if(app.layerReady&&sameStyle(r,app.rendered)&&sameExtra(extra,app.renderedExtra)&&EqualRect(&clip,&app.renderedClip)){
        return SetWindowPos(app.overlay,HWND_TOPMOST,dest.x,dest.y,size,size,SWP_NOACTIVATE|SWP_SHOWWINDOW)!=FALSE;
    }
    auto pixels=extra?renderLayers(r,extra,size,size):render(r);
    if(pixels.empty())return false;
    bool visible=false;
    for(int y=0;y<size;++y)for(int x=0;x<size;++x){auto&pixel=pixels[static_cast<std::size_t>(y)*size+x];if(x<clip.left||x>=clip.right||y<clip.top||y>=clip.bottom)pixel=0;else visible=visible||pixel!=0;}
    if(!visible)return false;
    HDC screen=GetDC(nullptr);
    if(!screen)return false;
    HDC mem=CreateCompatibleDC(screen);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=size;bi.bmiHeader.biHeight=-size;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    void*bits=nullptr;HBITMAP bitmap=mem?CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&bits,nullptr,0):nullptr;
    bool ok=false;
    if(bitmap&&bits){
        memcpy(bits,pixels.data(),pixels.size()*sizeof(std::uint32_t));
        HGDIOBJ previous=SelectObject(mem,bitmap);
        SIZE bitmapSize{size,size};POINT origin{0,0};BLENDFUNCTION mix{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        ok=UpdateLayeredWindow(app.overlay,screen,&dest,&bitmapSize,mem,&origin,0,&mix,ULW_ALPHA)!=FALSE;
        SelectObject(mem,previous);
        if(ok)ok=SetWindowPos(app.overlay,HWND_TOPMOST,dest.x,dest.y,size,size,SWP_NOACTIVATE|SWP_SHOWWINDOW)!=FALSE;
    }
    if(bitmap)DeleteObject(bitmap);if(mem)DeleteDC(mem);ReleaseDC(nullptr,screen);
    if(ok){app.layerReady=true;app.rendered=r;app.renderedExtra=extra;app.renderedClip=clip;}
    return ok;
}
void refreshOverlay(){
    if(!app.enabled){hideOverlay();return;}
    HWND fg=GetForegroundWindow();
    if(app.quick){if(fg==app.quick)fg=app.quickTarget;else if(fg!=app.quickTarget)closeQuick();}
    if(!fg||IsIconic(fg)||!IsWindowVisible(fg)){hideOverlay();return;}
    const auto path=foregroundPath(fg);
    if(path.empty()||blocked(path)){hideOverlay();return;}
    int profile=-1;
    for(std::size_t i=1;i<app.games.size();++i)if(approved(path,app.games[i].path)){profile=static_cast<int>(i);break;}
    if(profile<0){hideOverlay();return;}
    RECT rc{};
    if(!GetClientRect(fg,&rc)){hideOverlay();return;}
    POINT tl{rc.left,rc.top},br{rc.right,rc.bottom};
    if(!ClientToScreen(fg,&tl)||!ClientToScreen(fg,&br)||br.x-tl.x<100||br.y-tl.y<100){hideOverlay();return;}
    rc={tl.x,tl.y,br.x,br.y};
    const auto&g=app.games[profile];const auto&r=g.styles[g.active];
    if(!displayOverlay(r,rc,g.extra[g.active])){hideOverlay();return;}
    app.activeWindow=fg;app.activeGame=profile;quickRegistration(true);
}
void CALLBACK eventHook(HWINEVENTHOOK,DWORD event,HWND h,LONG object,LONG child,DWORD,DWORD){
    if(!app.editor)return;
    if(event==EVENT_SYSTEM_FOREGROUND||event==EVENT_SYSTEM_MINIMIZESTART||event==EVENT_SYSTEM_MINIMIZEEND||(event==EVENT_OBJECT_LOCATIONCHANGE&&h==app.activeWindow&&object==OBJID_WINDOW&&child==CHILDID_SELF))
        PostMessageW(app.editor,RefreshMsg,0,0);
}
Reticle& baseEditing(){return app.games[app.selectedGame].styles[app.selectedWeapon];}
std::optional<Reticle>& extraEditing(){return app.games[app.selectedGame].extra[app.selectedWeapon];}
Reticle& editing(){return app.selectedLayer==1&&extraEditing()?*extraEditing():baseEditing();}
void useDesign(const Reticle&r,const std::optional<Reticle>&extra={}){baseEditing()=r;extraEditing()=extra;app.selectedLayer=0;app.dirty=true;}
void invalidateButtons(){for(int i=IdSlotBase;i<IdSlotBase+WeaponCount;++i)if(control(i))InvalidateRect(control(i),nullptr,FALSE);if(control(IdState))SetWindowTextW(control(IdState),app.enabled?L"ARMED • approved apps only":L"PAUSED • preview only");}
void syncEditor(){
    app.loading=true;
    if(!extraEditing())app.selectedLayer=0;
    if(control(IdSettingsLayer)){auto title=std::wstring(L"POSITION & SIZE  /  ")+(app.selectedLayer==1?L"Layer 2":L"Layer 1");SetWindowTextW(control(IdSettingsLayer),title.c_str());}
    if(control(IdSizeValue)){const auto&value=editing();auto sz=L"Arm "+std::to_wstring(value.length)+L" px  •  Ring "+std::to_wstring(value.ringRadius)+L" px";SetWindowTextW(control(IdSizeValue),sz.c_str());auto x=std::to_wstring(value.offsetX)+L" px",y=std::to_wstring(value.offsetY)+L" px";SetWindowTextW(control(IdXValue),x.c_str());SetWindowTextW(control(IdYValue),y.c_str());}
    if(control(IdLayer)){SendMessageW(control(IdLayer),CB_RESETCONTENT,0,0);SendMessageW(control(IdLayer),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Layer 1 · Base"));if(extraEditing())SendMessageW(control(IdLayer),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Layer 2 · Overlay"));SendMessageW(control(IdLayer),CB_SETCURSEL,app.selectedLayer,0);EnableWindow(control(IdLayerAdd),!extraEditing());EnableWindow(control(IdLayerCopy),!extraEditing());EnableWindow(control(IdLayerRemove),extraEditing().has_value());}
    const auto&r=editing();
    SendMessageW(control(IdWeapon),CB_SETCURSEL,app.selectedWeapon,0);
    for(std::size_t i=0;i<Members.size();++i){SetDlgItemInt(app.editor,NumericBase+static_cast<int>(i),static_cast<UINT>(r.*Members[i]),TRUE);SendMessageW(control(NumericSpinBase+static_cast<int>(i)),UDM_SETPOS32,0,r.*Members[i]);}
    for(std::size_t i=0;i<FlagMembers.size();++i)CheckDlgButton(app.editor,FlagBase+static_cast<int>(i),r.*FlagMembers[i]?BST_CHECKED:BST_UNCHECKED);
    SetWindowTextW(control(ColorID),hex(r.color).c_str());SetWindowTextW(control(OutlineColorID),hex(r.outlineColor).c_str());
    SetWindowTextW(control(IdPath),app.selectedGame==0?L"Design only • no external overlay":app.games[app.selectedGame].path.c_str());
    CheckDlgButton(app.editor,IdEnable,app.enabled?BST_CHECKED:BST_UNCHECKED);
    EnableWindow(control(IdRemove),app.selectedGame!=0);
    EnableWindow(control(IdRename),app.selectedGame!=0);
    EnableWindow(control(IdDuplicate),app.games.size()<25);
    for(int i=0;i<10;++i)SendMessageW(control(SliderBase+i),TBM_SETPOS,TRUE,r.*Members[i]);
    app.loading=false;InvalidateRect(control(IdColorChoose),nullptr,FALSE);InvalidateRect(control(IdOutlineChoose),nullptr,FALSE);invalidateButtons();InvalidateRect(app.preview,nullptr,FALSE);
}
void readEditor(){
    if(app.loading||!app.editor||!app.preview)return;
    auto r=editing();
    for(std::size_t i=0;i<Members.size();++i){
        auto value=strictInt(textOf(control(NumericBase+static_cast<int>(i)),5));
        if(value)r.*Members[i]=*value;
    }
    for(std::size_t i=0;i<FlagMembers.size();++i)r.*FlagMembers[i]=IsDlgButtonChecked(app.editor,FlagBase+static_cast<int>(i))==BST_CHECKED;
    if(auto c=parseColor(textOf(control(ColorID),8)))r.color=*c;
    if(auto c=parseColor(textOf(control(OutlineColorID),8)))r.outlineColor=*c;
    r=clamp(r);
    if(!sameStyle(r,editing())){editing()=r;InvalidateRect(control(IdColorChoose),nullptr,FALSE);InvalidateRect(control(IdOutlineChoose),nullptr,FALSE);for(int i=0;i<10;++i)SendMessageW(control(SliderBase+i),TBM_SETPOS,TRUE,r.*Members[i]);app.dirty=true;InvalidateRect(app.preview,nullptr,FALSE);refreshOverlay();}
}
void populateGames(){
    SendMessageW(control(IdGame),CB_RESETCONTENT,0,0);
    for(const auto&g:app.games){auto entry=g.name;if(!g.path.empty()&&g.name!=lastName(g.path))entry+=L" • "+lastName(g.path);SendMessageW(control(IdGame),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(entry.c_str()));}
    SendMessageW(control(IdGame),CB_SETCURSEL,app.selectedGame,0);
}
void chooseGame(bool duplicate=false){
    if(app.games.size()>=25){setStatus(L"Profile limit reached (24 apps).");return;}
    wchar_t path[32768]{};
    OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=app.editor;f.lpstrFilter=L"Applications (*.exe)\0*.exe\0\0";
    f.lpstrFile=path;f.nMaxFile=static_cast<DWORD>(std::size(path));f.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
    f.lpstrTitle=L"Choose an application that explicitly permits overlays";
    if(!GetOpenFileNameW(&f))return;
    std::wstring p=path;
    if(blocked(p)){MessageBoxW(app.editor,L"Fortnite, Call of Duty and known related executable paths are excluded. Third-party overlays are not officially supported or may violate publisher rules.",L"Application not supported",MB_OK|MB_ICONWARNING);return;}
    for(std::size_t i=1;i<app.games.size();++i)if(approved(p,app.games[i].path)){
        if(duplicate){setStatus(L"That executable already has a profile; use a different one.");return;}
        app.selectedGame=static_cast<int>(i);app.selectedWeapon=app.games[i].active;populateGames();syncEditor();return;
    }
    std::wstring warning=L"Only approve an application if its publisher and the mode you use permit external crosshairs.\n\n"+p+L"\n\nThis app will remain paused until you enable it. Approve this exact executable?";
    if(MessageBoxW(app.editor,warning.c_str(),L"Confirm permitted overlay use",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
    const auto copied=duplicate?app.games[app.selectedGame].styles:app.games[0].styles;
    const auto extras=duplicate?app.games[app.selectedGame].extra:app.games[0].extra;
    const int slot=duplicate?app.games[app.selectedGame].active:0;
    app.games.push_back({p,lastName(p),copied,slot,extras});app.selectedLayer=0;
    app.selectedGame=static_cast<int>(app.games.size())-1;app.selectedWeapon=slot;populateGames();syncEditor();
    app.dirty=true;if(saveConfig())setStatus(L"Application profile saved. Enable when permitted.");else setStatus(L"Profile added, but save failed.");
}
struct RenameState {std::wstring name;};
INT_PTR CALLBACK renameProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto*state=reinterpret_cast<RenameState*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(msg==WM_INITDIALOG){state=reinterpret_cast<RenameState*>(l);SetWindowLongPtrW(h,GWLP_USERDATA,l);SetDlgItemTextW(h,1001,state->name.c_str());SendDlgItemMessageW(h,1001,EM_SETLIMITTEXT,48,0);return TRUE;}
    if(msg==WM_COMMAND&&LOWORD(w)==IDOK&&state){
        auto name=cleanProfileName(textOf(GetDlgItem(h,1001),48));
        if(name.empty()){SetDlgItemTextW(h,1002,L"Enter a profile name first.");return TRUE;}
        state->name=std::move(name);EndDialog(h,IDOK);return TRUE;
    }
    if((msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)||msg==WM_CLOSE){EndDialog(h,IDCANCEL);return TRUE;}
    return FALSE;
}
void renameGame(){
    if(app.selectedGame<=0)return;
    RenameState state{app.games[app.selectedGame].name};
    if(DialogBoxParamW(app.instance,MAKEINTRESOURCEW(100),app.editor,renameProc,reinterpret_cast<LPARAM>(&state))==IDOK){
        app.games[app.selectedGame].name=std::move(state.name);populateGames();app.dirty=true;
        setStatus(saveConfig()?L"Application profile renamed.":L"Renamed in memory; save failed.");
    }
}
struct GalleryState{int selected=0;};
void sampleReticle(HDC dc,RECT rc,const Reticle&r,bool highlighted){
    HBRUSH bg=CreateSolidBrush(highlighted?RGB(60,40,88):RGB(32,29,44));
    FillRect(dc,&rc,bg);DeleteObject(bg);
    HBRUSH border=CreateSolidBrush(highlighted?Accent:RGB(73,64,95));FrameRect(dc,&rc,border);DeleteObject(border);
    const int W=rc.right-rc.left-4,H=rc.bottom-rc.top-25;
    if(W<10||H<10)return;
    const int renderW=96,renderH=72;auto source=render(r,renderW,renderH);
    std::vector<std::uint32_t> pixels(source.size());
    std::uint32_t base=highlighted?0x3c2858:0x201d2c;
    for(std::size_t i=0;i<pixels.size();++i)pixels[i]=blend(source[i],base);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=renderW;bi.bmiHeader.biHeight=-renderH;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    StretchDIBits(dc,rc.left+2,rc.top+2,W,H,0,0,renderW,renderH,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
}
INT_PTR CALLBACK galleryProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto*state=reinterpret_cast<GalleryState*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(msg==WM_INITDIALOG){state=reinterpret_cast<GalleryState*>(l);SetWindowLongPtrW(h,GWLP_USERDATA,l);return TRUE;}
    if(msg==WM_DRAWITEM&&state){
        auto*di=reinterpret_cast<DRAWITEMSTRUCT*>(l);int id=static_cast<int>(di->CtlID)-1100;
        const auto presets=gallery();if(id<0||id>=static_cast<int>(presets.size()))return FALSE;
        const bool active=state->selected==id;
        sampleReticle(di->hDC,di->rcItem,presets[id].style,active);
        RECT caption=di->rcItem;caption.top=caption.bottom-24;caption.left+=3;caption.right-=3;
        SetBkMode(di->hDC,TRANSPARENT);SetTextColor(di->hDC,active?RGB(250,245,255):Ink);
        DrawTextW(di->hDC,presets[id].name,-1,&caption,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
        if(di->itemState&ODS_FOCUS)DrawFocusRect(di->hDC,&di->rcItem);
        return TRUE;
    }
    if(msg==WM_COMMAND&&state){
        int id=LOWORD(w);
        if(id>=1100&&id<1112){state->selected=id-1100;for(int n=1100;n<1112;++n)InvalidateRect(GetDlgItem(h,n),nullptr,TRUE);return TRUE;}
        if(id==IDOK){EndDialog(h,IDOK);return TRUE;}
    }
    if((msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)||msg==WM_CLOSE){EndDialog(h,IDCANCEL);return TRUE;}
    return FALSE;
}
void openGallery(){
    GalleryState state{};
    if(DialogBoxParamW(app.instance,MAKEINTRESOURCEW(101),app.editor,galleryProc,reinterpret_cast<LPARAM>(&state))==IDOK){
        useDesign(gallery()[static_cast<std::size_t>(state.selected)].style);syncEditor();refreshOverlay();
        setStatus(L"Preset applied to the selected weapon. Adjust or save as needed.");
    }
}
void onboarding(){
    MessageBoxW(app.editor,L"1. Start in Default designer and use the gallery or edit the reticle.\n\n2. Add a profile only for an application and mode that expressly permit external crosshairs. Fortnite and Call of Duty are excluded.\n\n3. Customize four independent weapon slots, save, then enable. The overlay appears only for the approved foreground window.\n\n4. Ctrl+Shift+F2-F5 switches weapons; F8 pauses, F9 opens the editor. Rebind shortcuts in-app.\n\nProfiles are entirely local. Use Export to share visual styles; imported files cannot authorize an application.",L"Quick start • BOER Crosshair",MB_OK|MB_ICONINFORMATION);
}
void removeGame(){
    if(app.selectedGame<=0)return;
    if(MessageBoxW(app.editor,L"Remove this saved application profile and its four reticles?",L"Remove profile",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
    hideOverlay();app.games.erase(app.games.begin()+app.selectedGame);
    app.selectedGame=0;app.selectedWeapon=0;populateGames();syncEditor();
    app.dirty=true;setStatus(saveConfig()?L"Profile removed.":L"Profile removed in memory; save failed.");
}
void chooseColor(bool outline){
    static COLORREF custom[16]{};
    auto current=outline?editing().outlineColor:editing().color;
    CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);cc.hwndOwner=app.editor;cc.lpCustColors=custom;
    cc.rgbResult=RGB((current>>16)&255,(current>>8)&255,current&255);cc.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(ChooseColorW(&cc)){
        std::uint32_t value=(static_cast<std::uint32_t>(GetRValue(cc.rgbResult))<<16)|(static_cast<std::uint32_t>(GetGValue(cc.rgbResult))<<8)|GetBValue(cc.rgbResult);
        if(outline)editing().outlineColor=value;else editing().color=value;
        app.dirty=true;syncEditor();refreshOverlay();
    }
}
std::wstring styleFileSection(int n){return L"Weapon"+std::to_wstring(n);}
bool exportStyles(const std::filesystem::path& destination,bool wholeProfile){
    auto temporary=tempSibling(destination);ensureUnicodeIni(temporary);
    bool ok=iniWrite(temporary,L"BOER",L"Version",2)&&iniWrite(temporary,L"BOER",L"Kind",wholeProfile?L"Profile":L"Reticle");
    if(wholeProfile){
        for(int w=0;w<WeaponCount;++w){auto section=styleFileSection(w);ok=writeStyle(temporary,section,app.games[app.selectedGame].styles[w])&&writeExtra(temporary,section,app.games[app.selectedGame].extra[w])&&ok;}
    }else ok=writeStyle(temporary,L"Reticle",baseEditing())&&writeExtra(temporary,L"Reticle",extraEditing())&&ok;
    if(ok&&commitIni(temporary,destination))return true;
    DeleteFileW(temporary.c_str());return false;
}
struct StyleBundle{
    std::array<Reticle,WeaponCount> styles;
    std::array<std::optional<Reticle>,WeaponCount> extras;
    Reticle& operator[](int i){return styles[i];}
};
std::optional<StyleBundle> loadStyles(const std::filesystem::path&path,bool wholeProfile){
    if(!validImportSize(path))return {};auto version=iniRead(path,L"BOER",L"Version");if(version!=L"1"&&version!=L"2")return {};
    const auto kindName=iniRead(path,L"BOER",L"Kind");
    if(wholeProfile&&kindName!=L"Profile")return {};
    if(!wholeProfile&&!kindName.empty()&&kindName!=L"Reticle")return {};
    StyleBundle result{app.games[app.selectedGame].styles,app.games[app.selectedGame].extra};
    auto read=[&](int index,const std::wstring&section){
        auto r=readStrictStyle(path,section);if(!r)return false;result.styles[index]=*r;result.extras[index].reset();
        if(version==L"2"){auto flag=strictInt(iniRead(path,section,L"ExtraLayer"));if(!flag||(*flag!=0&&*flag!=1))return false;if(*flag){auto e=readStrictStyle(path,extraSection(section));if(!e)return false;result.extras[index]=*e;}}
        return true;
    };
    if(wholeProfile){for(int i=0;i<WeaponCount;++i)if(!read(i,styleFileSection(i)))return {};}
    else if(!read(app.selectedWeapon,L"Reticle"))return {};
    return result;
}
void transferStyle(bool exportMode,bool wholeProfile=false){
    wchar_t path[32768]{};
    if(exportMode)wcscpy_s(path,wholeProfile?L"BOER-Profile.ini":L"BOER-Reticle.ini");
    OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=app.editor;f.lpstrFilter=L"BOER style files (*.ini)\0*.ini\0\0";
    f.lpstrFile=path;f.nMaxFile=static_cast<DWORD>(std::size(path));f.lpstrDefExt=L"ini";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(exportMode?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(exportMode?GetSaveFileNameW(&f):GetOpenFileNameW(&f)))return;
    try{
        const std::filesystem::path dest=path;
        if(exportMode){
            bool ok=exportStyles(dest,wholeProfile);
            setStatus(ok?(wholeProfile?L"Four-slot profile exported; no application permissions included.":L"Reticle exported; no application permissions included."):L"Export failed; existing file unchanged.");
        }else{
            auto imported=loadStyles(dest,wholeProfile);
            if(!imported){setStatus(L"Import rejected: invalid, missing or out-of-range values. Nothing changed.");return;}
            if(wholeProfile&&MessageBoxW(app.editor,L"Replace the visual reticle styles in all four weapon slots of the selected profile? No application permissions will change.",L"Import four-slot profile",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
            app.games[app.selectedGame].styles=imported->styles;app.games[app.selectedGame].extra=imported->extras;app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();
            setStatus(wholeProfile?L"Four styles imported. Save when ready.":L"Reticle imported. Save when ready.");
        }
    }catch(...){setStatus(L"Style file could not be read or written.");}
}
UINT modifiers(WORD key){
    BYTE flags=HIBYTE(key);return ((flags&HOTKEYF_CONTROL)?MOD_CONTROL:0)|((flags&HOTKEYF_SHIFT)?MOD_SHIFT:0)|((flags&HOTKEYF_ALT)?MOD_ALT:0)|MOD_NOREPEAT;
}
bool registerKeys(const std::array<WORD,KeyCount>& keys){
    for(int i=0;i<KeyCount;++i)UnregisterHotKey(app.editor,HotkeyBase+i);
    app.quickRegistered=false;bool ok=true;
    for(int i=0;i<KeyCount;++i){
        auto k=keys[i];const BYTE mods=HIBYTE(k);int n=((mods&HOTKEYF_CONTROL)?1:0)+((mods&HOTKEYF_SHIFT)?1:0)+((mods&HOTKEYF_ALT)?1:0);
        if(!LOBYTE(k)||n<(i==8?1:2)||!RegisterHotKey(app.editor,HotkeyBase+i,modifiers(k),LOBYTE(k)))ok=false;
    }
    UnregisterHotKey(app.editor,HotkeyBase+8); // validate the binding, but hold it only for a permitted foreground app.
    if(!ok)for(int i=0;i<KeyCount;++i)UnregisterHotKey(app.editor,HotkeyBase+i);
    return ok;
}
void applyKeys(){
    std::array<WORD,KeyCount> candidate{};
    for(int i=0;i<KeyCount;++i)candidate[i]=static_cast<WORD>(SendMessageW(control(HotkeyBase+i),HKM_GETHOTKEY,0,0));
    for(int i=0;i<KeyCount;++i){const BYTE mods=HIBYTE(candidate[i]);int n=((mods&HOTKEYF_CONTROL)?1:0)+((mods&HOTKEYF_SHIFT)?1:0)+((mods&HOTKEYF_ALT)?1:0);if(!LOBYTE(candidate[i])||n<(i==8?1:2)){setStatus(L"Use two modifiers for global shortcuts and at least one for the quick editor.");return;}for(int j=0;j<i;++j)if(candidate[i]==candidate[j]){setStatus(L"Two shortcuts use the same key combination.");return;}}
    const auto previous=app.keys;
    if(registerKeys(candidate)){
        app.keys=candidate;refreshOverlay();app.dirty=true;setStatus(saveConfig()?L"Hotkeys registered and saved.":L"Hotkeys registered; save failed.");return;
    }
    const bool restored=registerKeys(previous);
    for(int i=0;i<KeyCount;++i)SendMessageW(control(HotkeyBase+i),HKM_SETHOTKEY,previous[i],0);
    setStatus(restored?L"Hotkey conflict or missing modifier. Previous bindings restored.":L"Hotkeys unavailable. Choose a different key combination.");
}
void toggleEnabled(){
    if(!app.enabled&&app.games.size()<=1){setStatus(L"Add a permitted application first. The default designer is preview-only.");CheckDlgButton(app.editor,IdEnable,BST_UNCHECKED);return;}
    if(!app.enabled&&(!app.foregroundHook||!app.locationHook||!app.minimizeHook)){setStatus(L"Foreground tracking unavailable. Preview-only.");CheckDlgButton(app.editor,IdEnable,BST_UNCHECKED);return;}
    app.enabled=!app.enabled;invalidateButtons();CheckDlgButton(app.editor,IdEnable,app.enabled?BST_CHECKED:BST_UNCHECKED);refreshOverlay();
    setStatus(app.enabled?L"Enabled for approved foreground apps only.":L"Paused. No external crosshair is visible.");
}
void selectWeapon(int index,bool relative=false){
    refreshOverlay();
    if(app.activeGame<1){
        // Never activate an unknown application from a hotkey.
        if(GetForegroundWindow()!=app.editor)return;
        auto&g=app.games[app.selectedGame];int old=app.selectedWeapon;
        app.selectedWeapon=relative?(old+index+WeaponCount)%WeaponCount:std::clamp(index,0,WeaponCount-1);
        g.active=app.selectedWeapon;app.selectedLayer=0;syncEditor();app.dirty=true;return;
    }
    auto&g=app.games[app.activeGame];
    g.active=relative?(g.active+index+WeaponCount)%WeaponCount:std::clamp(index,0,WeaponCount-1);
    if(app.selectedGame==app.activeGame){app.selectedWeapon=g.active;app.selectedLayer=0;syncEditor();}
    app.dirty=true;refreshOverlay();
    // Save on explicit Save/close, not on every hotkey; no extra disk work during a game.
}
void showEditor(){closeQuick();
    ShowWindow(app.editor,SW_RESTORE);SetForegroundWindow(app.editor);hideOverlay();InvalidateRect(app.preview,nullptr,FALSE);
}
void trayMenu(){
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,TrayEditor,L"Open editor");
    AppendMenuW(menu,MF_STRING,TrayToggle,app.enabled?L"Pause overlay":L"Enable overlay");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    for(int w=0;w<WeaponCount;++w)AppendMenuW(menu,MF_STRING,TrayWeaponBase+w,Weapons[w]);
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,TrayExit,L"Exit BOER Crosshair");
    POINT pt{};GetCursorPos(&pt);
    SetForegroundWindow(app.editor);UINT cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,app.editor,nullptr);DestroyMenu(menu);
    if(cmd)PostMessageW(app.editor,WM_COMMAND,MAKEWPARAM(cmd,0),0);
    PostMessageW(app.editor,WM_NULL,0,0);
}
constexpr int BaseWidth=1280,BaseHeight=786;
int px(int logical){return MulDiv(logical,static_cast<int>(app.layoutDpi),96);}
void refreshFonts(){
    HFONT oldFont=app.font,oldHead=app.heading,oldSmall=app.smallFont;
    auto font=[](int size,int weight){return CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");};
    app.font=font(15,FW_NORMAL);app.heading=font(31,FW_BOLD);app.smallFont=font(12,FW_SEMIBOLD);
    for(std::size_t i=0;i<app.layoutControls.size();++i){
        HFONT f=app.layoutFonts[i]==1?app.heading:app.layoutFonts[i]==2?app.smallFont:app.font;
        SendMessageW(app.layoutControls[i],WM_SETFONT,reinterpret_cast<WPARAM>(f),TRUE);
    }
    if(oldFont)DeleteObject(oldFont);if(oldHead)DeleteObject(oldHead);if(oldSmall)DeleteObject(oldSmall);
}
void applyLayout(HWND h,const RECT* suggested=nullptr){
    RECT original{};GetWindowRect(h,&original);
    HMONITOR monitor=suggested?MonitorFromRect(suggested,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(monitor,&mi);
    RECT work=mi.rcWork;
    if(work.right<=work.left||work.bottom<=work.top)work={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    app.dpi=GetDpiForWindow(h);if(!app.dpi)app.dpi=96;
    app.layoutDpi=static_cast<UINT>(std::clamp(std::min({static_cast<int>(app.dpi),
        static_cast<int>((work.right-work.left-28)*96/BaseWidth),static_cast<int>((work.bottom-work.top-58)*96/BaseHeight)}),64,384));
    refreshFonts();
    for(std::size_t i=0;i<app.layoutControls.size();++i){
        const auto&b=app.layoutBounds[i];MoveWindow(app.layoutControls[i],px(b[0]),px(b[1]),px(b[2]),px(b[3]),TRUE);
    }
    const DWORD style=static_cast<DWORD>(GetWindowLongPtrW(h,GWL_STYLE));
    const DWORD ex=static_cast<DWORD>(GetWindowLongPtrW(h,GWL_EXSTYLE));
    RECT frame{0,0,px(BaseWidth),px(BaseHeight)};
    AdjustWindowRectExForDpi(&frame,style,FALSE,ex,app.dpi);
    const int W=frame.right-frame.left,H=frame.bottom-frame.top;
    int left=suggested?suggested->left:original.left,top=suggested?suggested->top:original.top;
    left=std::clamp(left,static_cast<int>(work.left),static_cast<int>(std::max(work.left,work.right-W)));top=std::clamp(top,static_cast<int>(work.top),static_cast<int>(std::max(work.top,work.bottom-H)));
    SetWindowPos(h,nullptr,left,top,W,H,SWP_NOACTIVATE|SWP_NOZORDER);
    if(app.preview)InvalidateRect(app.preview,nullptr,FALSE);
}
HWND make(const wchar_t*className,const wchar_t*text,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0,HFONT font=nullptr){
    HWND c=CreateWindowExW(ex,className,text,WS_CHILD|WS_VISIBLE|style,px(x),px(y),px(w),px(h),app.editor,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),app.instance,nullptr);
    if(c){if(wcscmp(className,L"BUTTON")==0&&(style&BS_TYPEMASK)==BS_AUTOCHECKBOX)SetWindowTheme(c,L"",L"");SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font?font:app.font),TRUE);app.layoutControls.push_back(c);app.layoutBounds.push_back({x,y,w,h});app.layoutFonts.push_back(font==app.heading?1:font==app.smallFont?2:0);app.layoutPages.push_back(app.buildingPage);}return c;
}
void label(const wchar_t*t,int x,int y,int w,int h=20,HFONT f=nullptr){make(L"STATIC",t,SS_LEFT|SS_NOPREFIX,x,y,w,h,0,0,f);}
void button(const wchar_t*t,int x,int y,int w,int h,int id){make(L"BUTTON",t,WS_TABSTOP|BS_OWNERDRAW,x,y,w,h,id);}
void combo(int id,int x,int y,int w){make(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,x,y,w,300,id);}
void numeric(int i,int x,int y){
    label(Fields[i],x,y+4,110);
    auto slider=make(TRACKBAR_CLASSW,L"",WS_TABSTOP|TBS_NOTICKS|TBS_HORZ,x+107,y-1,82,28,SliderBase+i);
    SendMessageW(slider,TBM_SETRANGEMIN,FALSE,Minimum[i]);SendMessageW(slider,TBM_SETRANGEMAX,TRUE,Maximum[i]);
    make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|ES_CENTER,x+192,y,43,25,NumericBase+i,WS_EX_CLIENTEDGE);
    SendMessageW(control(NumericBase+i),EM_SETLIMITTEXT,5,0);
    auto spin=make(UPDOWN_CLASSW,L"",UDS_SETBUDDYINT|UDS_ARROWKEYS|UDS_NOTHOUSANDS,x+235,y,16,25,NumericSpinBase+i);
    SendMessageW(spin,UDM_SETBUDDY,reinterpret_cast<WPARAM>(control(NumericBase+i)),0);
    SendMessageW(spin,UDM_SETRANGE32,Minimum[i],Maximum[i]);
}
int navPage(int id){switch(id){case IdTabDesign:return 0;case IdTabGallery:return 1;case IdTabProfiles:return 2;case IdTabKeys:return 3;case IdDiscover:return 4;case IdSaved:return 5;case IdSettings:return 6;default:return -1;}}
int kind(const Reticle&r){return r.ring?3:(r.top||r.bottom||r.left||r.right)?2:1;}
bool matchesName(const std::wstring&name,const std::wstring&query){return lower(name).find(lower(query))!=std::wstring::npos;}
void refreshGallery(){
    const auto presets=gallery();app.browseMap.fill(-1);app.savedMap.fill(-1);
    const auto q=textOf(control(IdSearch),64),sq=textOf(control(IdSavedSearch),64);
    const int category=std::max(0,static_cast<int>(SendMessageW(control(IdCategory),CB_GETCURSEL,0,0)));
    const int sc=std::max(0,static_cast<int>(SendMessageW(control(IdSavedCategory),CB_GETCURSEL,0,0)));
    std::vector<int> matches,savedMatches;
    for(int i=0;i<static_cast<int>(presets.size());++i)if(matchesName(presets[i].name,q)&&(category==0||kind(presets[i].style)==category))matches.push_back(i);
    int browsePages=std::max(1,(static_cast<int>(matches.size())+11)/12);app.browsePage=std::clamp(app.browsePage,0,browsePages-1);
    for(int j=0;j<12&&app.browsePage*12+j<static_cast<int>(matches.size());++j)app.browseMap[j]=matches[app.browsePage*12+j];
    for(int i=0;i<static_cast<int>(app.saved.size());++i){const auto&d=app.saved[i];if(matchesName(d.name,sq)&&(sc==0||(sc==1&&d.favorite)||(sc>=2&&kind(d.style)==sc-1)))savedMatches.push_back(i);}
    int pages=std::max(1,(static_cast<int>(savedMatches.size())+11)/12);app.savedPage=std::clamp(app.savedPage,0,pages-1);
    for(int j=0;j<12&&app.savedPage*12+j<static_cast<int>(savedMatches.size());++j)app.savedMap[j]=savedMatches[app.savedPage*12+j];
    for(int j=0;j<12;++j){
        auto b=control(IdPresetBase+j),bs=control(IdBrowseSaveBase+j),card=control(IdSavedCardBase+j),star=control(IdSavedStarBase+j);
        if(app.browseMap[j]>=0){SetWindowTextW(b,presets[app.browseMap[j]].name);SetWindowTextW(bs,L"+ Save to library");}
        if(app.savedMap[j]>=0){const auto&d=app.saved[app.savedMap[j]];SetWindowTextW(card,d.name.c_str());SetWindowTextW(star,d.favorite?L"★ Favorite":L"☆ Favorite");}
        ShowWindow(b,app.page==1&&app.browseMap[j]>=0?SW_SHOW:SW_HIDE);ShowWindow(bs,app.page==1&&app.browseMap[j]>=0?SW_SHOW:SW_HIDE);
        ShowWindow(card,app.page==5&&app.savedMap[j]>=0?SW_SHOW:SW_HIDE);ShowWindow(star,app.page==5&&app.savedMap[j]>=0?SW_SHOW:SW_HIDE);
        InvalidateRect(b,nullptr,FALSE);InvalidateRect(card,nullptr,FALSE);
    }
    auto message=std::to_wstring(matches.size())+L" original designs  •  Page "+std::to_wstring(app.browsePage+1)+L" / "+std::to_wstring(browsePages)+L"  •  Click a card to apply";EnableWindow(control(IdBrowsePrev),app.browsePage>0);EnableWindow(control(IdBrowseNext),app.browsePage+1<browsePages);
    SetWindowTextW(control(IdBrowseCount),message.c_str());
    auto count=std::to_wstring(savedMatches.size())+L" designs  •  Page "+std::to_wstring(app.savedPage+1)+L" / "+std::to_wstring(pages);
    if(savedMatches.empty())count=L"No matching saved designs. Save one from Browse or Designer.";
    SetWindowTextW(control(IdSavedCount),count.c_str());EnableWindow(control(IdSavedPrev),app.savedPage>0);EnableWindow(control(IdSavedNext),app.savedPage+1<pages);
    int favorites=static_cast<int>(std::count_if(app.saved.begin(),app.saved.end(),[](const SavedDesign&d){return d.favorite;}));
    auto metrics=L"24 original designs     •     "+std::to_wstring(app.saved.size())+L" saved locally     •     "+std::to_wstring(favorites)+L" favorites";
    SetWindowTextW(control(IdDiscoverCount),metrics.c_str());
    EnableWindow(control(IdSavedRename),app.savedSelected>=0&&app.savedSelected<static_cast<int>(app.saved.size()));
    EnableWindow(control(IdSavedDelete),app.savedSelected>=0&&app.savedSelected<static_cast<int>(app.saved.size()));
}
void storeDesign(std::wstring name,Reticle r,std::optional<Reticle> extra,bool favorite,bool prompt){
    if(prompt){RenameState state{name};if(DialogBoxParamW(app.instance,MAKEINTRESOURCEW(100),app.editor,renameProc,reinterpret_cast<LPARAM>(&state))!=IDOK)return;name=state.name;}
    if(app.saved.size()>=48){setStatus(L"Local library has reached its 48-design limit. Remove an old design first.");return;}
    auto same=std::find_if(app.saved.begin(),app.saved.end(),[&](const SavedDesign&d){return lower(d.name)==lower(name);});
    if(same!=app.saved.end()){if(!prompt&&sameStyle(same->style,r)&&sameExtra(same->extra,extra)){same->favorite=true;app.dirty=true;setStatus(saveConfig()?L"Already saved. Added to Favorites.":L"Could not save favorite.");refreshGallery();return;}setStatus(L"Choose a unique design name.");return;}
    app.saved.push_back({name,r,extra,favorite});app.dirty=true;app.savedSelected=static_cast<int>(app.saved.size())-1;
    setStatus(saveConfig()?L"Saved to your local design library.":L"Design kept in memory; could not save.");refreshGallery();
}
void renameSaved(){
    if(app.savedSelected<0||app.savedSelected>=static_cast<int>(app.saved.size()))return;
    RenameState state{app.saved[app.savedSelected].name};if(DialogBoxParamW(app.instance,MAKEINTRESOURCEW(100),app.editor,renameProc,reinterpret_cast<LPARAM>(&state))!=IDOK)return;
    for(int i=0;i<static_cast<int>(app.saved.size());++i)if(i!=app.savedSelected&&lower(app.saved[i].name)==lower(state.name)){setStatus(L"Choose a unique design name.");return;}
    app.saved[app.savedSelected].name=state.name;app.dirty=true;setStatus(saveConfig()?L"Design renamed.":L"Rename could not be saved.");refreshGallery();
}
void deleteSaved(){
    if(app.savedSelected<0||app.savedSelected>=static_cast<int>(app.saved.size()))return;
    if(MessageBoxW(app.editor,L"Remove the selected copy from your saved library? Active profile settings will remain unchanged.",L"Remove saved design",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
    app.saved.erase(app.saved.begin()+app.savedSelected);app.savedSelected=-1;app.dirty=true;setStatus(saveConfig()?L"Saved design removed.":L"Could not save library.");refreshGallery();
}
void scaleSelected(double scale){auto&r=editing();for(int i:{0,1,2,3,4,5}){auto member=Members[i];int old=r.*member;int v=static_cast<int>(std::lround(old*scale));if(v==old&&old>0)v+=scale>1?1:-1;r.*member=v;}r=clamp(r);app.dirty=true;syncEditor();refreshOverlay();setStatus(L"Selected layer size changed.");}
void moveSelected(int id){auto&r=editing();if(id==IdCenter)r.offsetX=r.offsetY=0;else if(id==IdPosLeft)r.offsetX-=1;else if(id==IdPosRight)r.offsetX+=1;else if(id==IdPosUp)r.offsetY-=1;else if(id==IdPosDown)r.offsetY+=1;r=clamp(r);app.dirty=true;syncEditor();refreshOverlay();setStatus(L"Selected layer position changed.");}
void showPage(int page){
    if(page<0||page>6)return;
    app.page=page;
    for(std::size_t i=0;i<app.layoutControls.size();++i)
        if(app.layoutPages[i]>=0)ShowWindow(app.layoutControls[i],app.layoutPages[i]==page?SW_SHOW:SW_HIDE);
    for(int id:{IdDiscover,IdTabGallery,IdSaved,IdTabDesign,IdTabProfiles,IdTabKeys,IdSettings})InvalidateRect(control(id),nullptr,FALSE);
    refreshGallery();InvalidateRect(app.editor,nullptr,TRUE);
}
void categoryCombo(int id,int x,int y,int w,bool saved){
    combo(id,x,y,w);for(auto t:{L"All designs",L"Minimal / dots",L"Classic / lines",L"Rings"})SendMessageW(control(id),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
    if(saved)SendMessageW(control(id),CB_INSERTSTRING,1,reinterpret_cast<LPARAM>(L"Favorites"));
    SendMessageW(control(id),CB_SETCURSEL,0,0);
}
void searchBox(int id,int x,int y,int w,const wchar_t*hint){
    auto e=make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,x,y,w,32,id,WS_EX_CLIENTEDGE);
    SendMessageW(e,EM_SETLIMITTEXT,64,0);SendMessageW(e,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(hint));
}
void addControls(){
    app.loading=true;
    label(L"BOER",24,17,145,39,app.heading);label(L"CROSSHAIR STUDIO",26,58,150,20,app.smallFont);
    label(L"LIBRARY",26,107,145,20,app.smallFont);
    button(L"Discover",18,135,153,43,IdDiscover);button(L"Browse",18,184,153,43,IdTabGallery);button(L"Saved designs",18,233,153,43,IdSaved);
    label(L"WORKSPACE",26,305,145,21,app.smallFont);
    button(L"Designer",18,334,153,43,IdTabDesign);button(L"App profiles",18,383,153,43,IdTabProfiles);button(L"Keybinds",18,432,153,43,IdTabKeys);
    label(L"SYSTEM",26,503,145,21,app.smallFont);
    button(L"Settings",18,532,153,43,IdSettings);button(L"Quick start",18,581,153,43,IdOnboarding);
    label(L"v0.4.1 PREVIEW",26,714,145,20,app.smallFont);
    label(L"APPLICATION",202,18,330,20,app.smallFont);
    combo(IdGame,202,42,330);make(L"STATIC",L"",SS_PATHELLIPSIS,202,76,330,18,IdPath,0,app.smallFont);
    label(L"WEAPON SLOT",553,18,370,20,app.smallFont);
    combo(IdWeapon,552,42,370);for(auto t:Weapons)SendMessageW(control(IdWeapon),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));ShowWindow(control(IdWeapon),SW_HIDE);
    for(int i=0;i<WeaponCount;++i)button(Weapons[i],552+i*94,41,89,32,IdSlotBase+i);
    make(L"STATIC",L"PAUSED • preview only",SS_LEFT,948,19,300,20,IdState,0,app.smallFont);
    make(L"BUTTON",L"Enable approved overlays",WS_TABSTOP|BS_AUTOCHECKBOX,948,43,300,30,IdEnable);
    app.buildingPage=0;
    label(L"Designer",202,111,530,39,app.heading);
    label(L"Compose a reticle using editable visual layers.",204,151,520,22);
    app.preview=make(L"BoerPreview",L"",0,202,183,530,400,0);
    combo(IdBg,202,594,242);for(auto t:{L"Dark grid",L"Light",L"Neutral gray"})SendMessageW(control(IdBg),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
    SendMessageW(control(IdBg),CB_SETCURSEL,app.background,0);
    combo(IdZoom,454,594,142);for(auto t:{L"Actual 1×",L"Zoom 2×",L"Zoom 3×"})SendMessageW(control(IdZoom),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));SendMessageW(control(IdZoom),CB_SETCURSEL,app.zoom-1,0);
    button(L"Save design",606,591,126,31,IdSaveDesign);
    label(L"LAYERS",204,639,530,20,app.smallFont);combo(IdLayer,202,660,250);
    button(L"+ Layer",460,659,87,30,IdLayerAdd);button(L"Duplicate",554,659,88,30,IdLayerCopy);button(L"Remove",649,659,83,30,IdLayerRemove);
    label(L"LAYER PROPERTIES",752,124,502,24,app.smallFont);
    for(int i=0;i<10;++i)numeric(i,752+(i%2)*251,166+(i/2)*40);
    label(L"COMPONENTS",752,377,502,22,app.smallFont);
    for(int i=0;i<6;++i)make(L"BUTTON",Flags[i],WS_TABSTOP|BS_AUTOCHECKBOX,752+(i%3)*170,406+(i/3)*34,163,27,FlagBase+i);
    label(L"COLORS & OUTLINE",752,484,502,22,app.smallFont);
    label(L"Fill",752,519,75);make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|ES_CENTER,816,516,92,31,ColorID,WS_EX_CLIENTEDGE);
    button(L"Choose",915,516,110,31,IdColorChoose);
    label(L"Outline",752,560,75);make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|ES_CENTER,816,557,92,31,OutlineColorID,WS_EX_CLIENTEDGE);
    button(L"Choose",915,557,110,31,IdOutlineChoose);
    SendMessageW(control(ColorID),EM_SETLIMITTEXT,7,0);SendMessageW(control(OutlineColorID),EM_SETLIMITTEXT,7,0);
    button(L"Reset selected layer",752,611,210,34,IdReset);
    label(L"Changes update the live canvas immediately.",752,660,500,24,app.smallFont);
    app.buildingPage=1;
    label(L"Browse",202,111,1040,39,app.heading);
    searchBox(IdSearch,202,161,655,L"Search built-in designs");categoryCombo(IdCategory,876,160,365,false);
    make(L"STATIC",L"",SS_LEFT,202,200,1038,22,IdBrowseCount,0,app.smallFont);
    for(int i=0;i<12;++i){int x=202+(i%4)*263,y=230+(i/4)*151;button(L"",x,y,253,110,IdPresetBase+i);button(L"+ Save to library",x,y+111,253,28,IdBrowseSaveBase+i);}
    button(L"Previous page",202,690,163,28,IdBrowsePrev);button(L"Next page",375,690,163,28,IdBrowseNext);button(L"Featured gallery",1032,690,212,28,IdGallery);
    app.buildingPage=2;
    label(L"Application profiles",202,111,1040,39,app.heading);
    label(L"Choose an exact executable only if its publisher and mode permit overlays.",204,164,1020,28);
    button(L"+ Add permitted application",202,216,350,52,IdAdd);button(L"Remove selected profile",566,216,350,52,IdRemove);
    button(L"Rename selected profile",202,282,350,45,IdRename);button(L"Duplicate to approved app",566,282,350,45,IdDuplicate);
    label(L"IMPORT AND EXPORT",204,359,1010,24,app.smallFont);
    label(L"Transfer your designs without sharing executable paths or overlay permissions.",204,396,1010,30);
    button(L"Export selected slot",202,438,350,45,IdExport);button(L"Import selected slot",566,438,350,45,IdImport);
    button(L"Export all four slots",202,497,350,45,IdProfileExport);button(L"Import all four slots",566,497,350,45,IdProfileImport);
    label(L"Fortnite and Call of Duty paths are excluded. The designer is always available.",204,590,1010,40,app.smallFont);
    app.buildingPage=3;
    label(L"Keybinds",202,111,1040,39,app.heading);
    label(L"Choose a key combination, then Apply. Conflicts restore the last working set.",204,163,1030,30);
    label(L"ACTION",204,220,300,28,app.smallFont);label(L"KEYBOARD SHORTCUT",615,220,300,28,app.smallFont);
    for(int i=0;i<KeyCount;++i){
        int y=255+i*43;label(HotkeyLabels[i],204,y+6,390);
        make(HOTKEY_CLASSW,L"",WS_TABSTOP,615,y,330,32,HotkeyBase+i,WS_EX_CLIENTEDGE);
        SendMessageW(control(HotkeyBase+i),HKM_SETHOTKEY,app.keys[i],0);
        SendMessageW(control(HotkeyBase+i),HKM_SETRULES,HKCOMB_NONE,MAKELPARAM(HOTKEYF_CONTROL|HOTKEYF_SHIFT,0));
    }
    button(L"Apply shortcuts",202,663,240,39,IdApplyKeys);label(L"Ctrl+E quick editor works only in an approved foreground app.",460,673,720,25,app.smallFont);
    app.buildingPage=4;
    label(L"Discover",202,111,1040,39,app.heading);label(L"Make your crosshair yours.",204,169,1040,39,app.heading);
    label(L"An offline studio of original reticles and your own saved creations.",204,217,1023,28);
    make(L"STATIC",L"",SS_LEFT,204,252,1015,25,IdDiscoverCount,0,app.smallFont);
    button(L"Browse designs",202,297,253,44,IdDiscoverBrowse);button(L"Open designer",465,297,253,44,IdDiscoverDesign);button(L"Your saved designs",728,297,253,44,IdDiscoverSaved);button(L"Try a random preset",991,297,253,44,IdDiscoverRandom);
    label(L"FEATURED ORIGINALS",204,377,1038,24,app.smallFont);
    for(int i=0;i<4;++i)button(L"",202+i*263,412,253,214,IdFeaturedBase+i);
    label(L"Local collection • No accounts or telemetry.",204,654,1023,26,app.smallFont);
    app.buildingPage=5;
    label(L"Saved designs",202,111,1040,39,app.heading);
    searchBox(IdSavedSearch,202,161,655,L"Search your collection");categoryCombo(IdSavedCategory,876,160,365,true);
    make(L"STATIC",L"",SS_LEFT,202,200,1038,22,IdSavedCount,0,app.smallFont);
    for(int i=0;i<12;++i){int x=202+(i%4)*263,y=230+(i/4)*151;button(L"",x,y,253,110,IdSavedCardBase+i);button(L"",x,y+111,253,28,IdSavedStarBase+i);}
    button(L"Previous page",202,690,163,28,IdSavedPrev);button(L"Next page",375,690,163,28,IdSavedNext);
    button(L"Rename selected",812,690,207,28,IdSavedRename);button(L"Delete selected",1029,690,215,28,IdSavedDelete);
    app.buildingPage=6;
    label(L"Settings",202,111,1040,39,app.heading);
    label(L"DISPLAY",204,169,1010,25,app.smallFont);
    label(L"Windowed / borderless native overlay",204,208,1010,32);
    label(L"Tracks only an explicitly approved foreground app and its client-area center. Exclusive fullscreen is not supported.",204,244,1000,48,app.smallFont);
    make(L"STATIC",L"POSITION & SIZE / Layer 1",SS_LEFT|SS_NOPREFIX,204,316,1010,25,IdSettingsLayer,0,app.smallFont);
    label(L"Scale geometry",204,357,300,30);button(L"Smaller",560,350,136,38,IdSizeDown);button(L"Larger",706,350,136,38,IdSizeUp);make(L"STATIC",L"",SS_LEFT,860,359,380,28,IdSizeValue);
    label(L"Position X",204,409,300,30);button(L"Move left",560,402,136,38,IdPosLeft);button(L"Move right",706,402,136,38,IdPosRight);make(L"STATIC",L"",SS_LEFT,860,411,380,28,IdXValue);
    label(L"Position Y",204,461,300,30);button(L"Move up",560,454,136,38,IdPosUp);button(L"Move down",706,454,136,38,IdPosDown);make(L"STATIC",L"",SS_LEFT,860,463,380,28,IdYValue);
    button(L"Center selected layer",560,508,282,38,IdCenter);
    label(L"STARTUP & PRIVACY",204,583,1010,25,app.smallFont);
    label(L"Always starts paused. Preferences and designs are stored on this device; no network or capture access.",204,619,995,49,app.smallFont);
    app.buildingPage=-1;
    make(L"STATIC",L"Paused • add an approved app; preview is always available.",SS_LEFT,202,744,750,27,IdStatus,0,app.smallFont);
    button(L"Save settings",970,735,170,37,IdSave);button(L"Exit",1150,735,92,37,IdQuit);
    populateGames();syncEditor();showPage(4);
}
void drawDesignCard(const DRAWITEMSTRUCT&d,const std::wstring&name,const Reticle&r,const std::optional<Reticle>&extra,bool selected){
    RECT rc=d.rcItem;HBRUSH bg=CreateSolidBrush(selected?RGB(51,37,80):RGB(29,30,42)),edge=CreateSolidBrush(selected?Accent:RGB(53,54,76));
    FillRect(d.hDC,&rc,bg);FrameRect(d.hDC,&rc,edge);DeleteObject(bg);DeleteObject(edge);
    auto extent=[](const Reticle&v){return std::max({v.length+v.gap+v.outline+v.thickness,v.ring?v.ringRadius+v.thickness+v.outline:0,v.dot?v.dotSize+v.outline:0})+std::max(std::abs(v.offsetX),std::abs(v.offsetY));};
    const int dim=std::clamp(2*std::max(extent(r),extra?extent(*extra):0)+12,64,768);auto pixels=renderLayers(r,extra,dim,dim);const unsigned base=selected?0x332550:0x1d1e2a;
    for(auto&p:pixels)p=blend(p,base);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=dim;bi.bmiHeader.biHeight=-dim;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    const int square=std::max(1,std::min(static_cast<int>(rc.right-rc.left-8),static_cast<int>(rc.bottom-rc.top-px(29))));
    int x=(rc.left+rc.right-square)/2,y=rc.top+4;
    SetStretchBltMode(d.hDC,COLORONCOLOR);if(!pixels.empty())StretchDIBits(d.hDC,x,y,square,square,0,0,dim,dim,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
    RECT t=rc;t.top=t.bottom-px(27);t.left+=4;t.right-=4;SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,Ink);
    DrawTextW(d.hDC,name.c_str(),-1,&t,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
}
constexpr std::array<int,4> Featured{0,1,3,6};
void drawNavIcon(HDC dc,int page,RECT r,bool active){
    int x=r.left+px(11),y=(r.top+r.bottom)/2,k=std::max(4,px(7));auto line=[&](int a,int b,int c,int d){MoveToEx(dc,x+a,y+b,nullptr);LineTo(dc,x+c,y+d);};
    auto pen=CreatePen(PS_SOLID,std::max(1,px(1)),active?Accent:Muted);auto op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    if(page==4){Ellipse(dc,x-k,y-k,x+k+1,y+k+1);line(-k/2,k/2,k/2,-k/2);line(k/2,-k/2,0,k/2);}
    else if(page==1){Ellipse(dc,x-k,y-k,x+k/2,y+k/2);line(k/3,k/3,k,k);}
    else if(page==5){line(-k/2,-k,-k/2,k);line(-k/2,k,0,k/2);line(0,k/2,k/2,k);line(k/2,k,k/2,-k);line(k/2,-k,-k/2,-k);}
    else if(page==0){line(-k,k,k/2,-k/2);line(k/2,-k/2,k,-k);line(k,-k,k,k/2);line(k,k/2,-k,k);}
    else if(page==2){Rectangle(dc,x-k,y-k/2,x+k/2,y+k);Rectangle(dc,x-k/2,y-k,x+k,y+k/2);}
    else if(page==3){Rectangle(dc,x-k,y-k/2,x+k+1,y+k/2+1);for(int i=-1;i<=1;++i)line(i*k/3,-1,i*k/3,1);line(-k/2,k/3,k/2,k/3);}
    else if(page==6){Ellipse(dc,x-k/2,y-k/2,x+k/2+1,y+k/2+1);line(-k,0,-k/2,0);line(k/2,0,k,0);line(0,-k,0,-k/2);line(0,k/2,0,k);line(-k,-k,-k/2,-k/2);line(k/2,k/2,k,k);}
    SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);
}
LRESULT drawCombo(const DRAWITEMSTRUCT&d){
    RECT r=d.rcItem;auto b=CreateSolidBrush((d.itemState&ODS_SELECTED)?RGB(66,43,123):RGB(34,35,48));FillRect(d.hDC,&r,b);DeleteObject(b);
    if(d.itemID!=static_cast<UINT>(-1)){int n=static_cast<int>(SendMessageW(d.hwndItem,CB_GETLBTEXTLEN,d.itemID,0));if(n>=0&&n<4096){std::wstring t(static_cast<std::size_t>(n)+1,L'\0');SendMessageW(d.hwndItem,CB_GETLBTEXT,d.itemID,reinterpret_cast<LPARAM>(t.data()));SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,Ink);r.left+=5;DrawTextW(d.hDC,t.c_str(),-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);}}
    if(d.itemState&ODS_FOCUS)DrawFocusRect(d.hDC,&r);return TRUE;
}
LRESULT drawEditorButton(const DRAWITEMSTRUCT&d){
    const int id=static_cast<int>(d.CtlID);RECT r=d.rcItem;
    if(id>=IdPresetBase&&id<IdPresetBase+12){
        int i=app.browseMap[id-IdPresetBase];if(i>=0&&i<static_cast<int>(gallery().size())){auto p=gallery()[i];drawDesignCard(d,p.name,p.style,{},(d.itemState&ODS_SELECTED)!=0);}
    }else if(id>=IdSavedCardBase&&id<IdSavedCardBase+12){
        int i=app.savedMap[id-IdSavedCardBase];if(i>=0&&i<static_cast<int>(app.saved.size())){const auto&p=app.saved[i];drawDesignCard(d,p.name,p.style,p.extra,app.savedSelected==i);}
    }else if(id>=IdFeaturedBase&&id<IdFeaturedBase+4){
        auto p=gallery()[Featured[id-IdFeaturedBase]];drawDesignCard(d,p.name,p.style,{},(d.itemState&ODS_SELECTED)!=0);
    }else{
        const int page=navPage(id);bool active=(page>=0&&page==app.page)||(id>=IdSlotBase&&id<IdSlotBase+WeaponCount&&id-IdSlotBase==app.selectedWeapon);
        bool primary=id==IdSave||id==IdAdd||id==IdSaveDesign||id==IdDiscoverBrowse;
        bool disabled=(d.itemState&ODS_DISABLED)!=0;
        COLORREF fillColor=disabled?RGB(31,32,43):active||primary?RGB(68,43,132):(d.itemState&ODS_SELECTED)?RGB(52,45,78):RGB(33,34,47);
        HBRUSH fill=CreateSolidBrush(fillColor);HPEN pen=CreatePen(PS_SOLID,1,active||primary?Accent:RGB(60,61,84));
        auto ob=SelectObject(d.hDC,fill),op=SelectObject(d.hDC,pen);RoundRect(d.hDC,r.left,r.top,r.right,r.bottom,px(9),px(9));SelectObject(d.hDC,ob);SelectObject(d.hDC,op);DeleteObject(fill);DeleteObject(pen);
        SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,disabled?Muted:Ink);
        auto title=textOf(d.hwndItem,100);r.left+=8;r.right-=8;
        if(page>=0){drawNavIcon(d.hDC,page,r,active);r.left+=px(24);}
        if(id==IdColorChoose||id==IdOutlineChoose){auto color=id==IdColorChoose?editing().color:editing().outlineColor;HBRUSH swatch=CreateSolidBrush(RGB((color>>16)&255,(color>>8)&255,color&255));RECT chip{r.left+2,r.top+7,r.left+px(18),r.bottom-7};FillRect(d.hDC,&chip,swatch);DeleteObject(swatch);r.left+=px(18);}
        DrawTextW(d.hDC,title.c_str(),-1,&r,(page>=0?DT_LEFT:DT_CENTER)|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
    if(d.itemState&ODS_FOCUS){RECT f=d.rcItem;InflateRect(&f,-3,-3);DrawFocusRect(d.hDC,&f);}
    return TRUE;
}
LRESULT CALLBACK previewProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT rc{};GetClientRect(h,&rc);
        int W=rc.right,H=rc.bottom;
        if(W>0&&H>0&&W<=2048&&H<=2048){
            const int renderSize=extraEditing()?768:Canvas;auto src=renderLayers(baseEditing(),extraEditing(),renderSize,renderSize);std::vector<std::uint32_t> out(static_cast<std::size_t>(W)*H);
            int z=std::max(1,app.zoom);
            for(int y=0;y<H;++y)for(int x=0;x<W;++x){
                std::uint32_t bg=app.background==1?0xd9dce5:app.background==2?0x70737f:((x%24==0||y%24==0)?0x292438:0x191623);
                int sx=(x-W/2)/z+renderSize/2,sy=(y-H/2)/z+renderSize/2;
                std::uint32_t p=(sx>=0&&sy>=0&&sx<renderSize&&sy<renderSize)?src[static_cast<std::size_t>(sy)*renderSize+sx]:0;
                out[static_cast<std::size_t>(y)*W+x]=blend(p,bg);
            }
            BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
            StretchDIBits(dc,0,0,W,H,0,0,W,H,out.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
        }
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
constexpr int QSlot=900,QPrev=910,QNext=911,QMinus=912,QPlus=913,QOpacityDown=914,QOpacityUp=915,QColor=916,QFull=917,QClose=918,QInfo=919;
void syncQuick(){
    if(!app.quick)return;
    auto&r=editing();std::wstring status=std::wstring(Weapons[app.selectedWeapon])+L"  |  Size "+std::to_wstring(r.length)+L"  |  Opacity "+std::to_wstring(r.opacity)+L"%";
    SetWindowTextW(GetDlgItem(app.quick,QInfo),status.c_str());InvalidateRect(app.quickPreview,nullptr,FALSE);
}
LRESULT CALLBACK quickProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
    case WM_CTLCOLORSTATIC: SetTextColor(reinterpret_cast<HDC>(w),Ink);SetBkColor(reinterpret_cast<HDC>(w),Surface);return reinterpret_cast<LRESULT>(app.dark);
    case WM_COMMAND:{
        int id=LOWORD(w);
        if(id==QClose){closeQuick(true);refreshOverlay();return 0;}
        if(id==QFull){closeQuick();showEditor();return 0;}
        // Recheck the permitted target before any live edit.
        refreshOverlay();if(!app.quick||app.activeGame<1)return 0;
        app.selectedGame=app.activeGame;app.selectedWeapon=app.games[app.activeGame].active;app.selectedLayer=0;
        if(id>=QSlot&&id<QSlot+WeaponCount){app.selectedWeapon=id-QSlot;app.games[app.selectedGame].active=app.selectedWeapon;}
        else if(id==QPrev||id==QNext){app.quickPreset=(app.quickPreset+(id==QNext?1:static_cast<int>(gallery().size())-1))%static_cast<int>(gallery().size());useDesign(gallery()[app.quickPreset].style);}
        else if(id==QMinus)editing().length--;
        else if(id==QPlus)editing().length++;
        else if(id==QOpacityDown)editing().opacity-=10;
        else if(id==QOpacityUp)editing().opacity+=10;
        else if(id==QColor){constexpr std::array<std::uint32_t,7> palette{0xffffff,0x25ef83,0x62d9ff,0xffda48,0xff6679,0xc992ff,0xffa848};auto r=std::find(palette.begin(),palette.end(),editing().color);editing().color= r==palette.end()||r+1==palette.end()?palette[0]:*(r+1);}
        else return 0;
        editing()=clamp(editing());app.dirty=true;populateGames();syncEditor();syncQuick();refreshOverlay();return 0;
    }
    case WM_CLOSE:closeQuick(true);refreshOverlay();return 0;
    case WM_KEYDOWN:if(w==VK_ESCAPE){closeQuick(true);refreshOverlay();return 0;}break;
    }
    return DefWindowProcW(h,msg,w,l);
}
void toggleQuick(){
    if(app.quick){closeQuick(true);refreshOverlay();return;}
    refreshOverlay();if(!app.enabled||app.activeGame<1||!app.activeWindow||GetForegroundWindow()!=app.activeWindow)return;
    HWND target=app.activeWindow;int index=app.activeGame;
    RECT r{};if(!GetWindowRect(target,&r))return;
    UINT dpi=GetDpiForWindow(target);if(!dpi)dpi=96;
    auto n=[dpi](int v){return MulDiv(v,dpi,96);};
    RECT frame{0,0,n(340),n(324)};AdjustWindowRectExForDpi(&frame,WS_POPUP|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW|WS_EX_TOPMOST,dpi);
    int W=frame.right-frame.left,H=frame.bottom-frame.top;
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(target,MONITOR_DEFAULTTONEAREST),&mi);
    int x=std::clamp(static_cast<int>(r.right-W-n(18)),static_cast<int>(mi.rcWork.left),static_cast<int>(std::max(mi.rcWork.left,mi.rcWork.right-W)));
    int y=std::clamp(static_cast<int>(r.top+n(50)),static_cast<int>(mi.rcWork.top),static_cast<int>(std::max(mi.rcWork.top,mi.rcWork.bottom-H)));
    app.quickTarget=target;app.selectedGame=index;app.selectedWeapon=app.games[index].active;app.selectedLayer=0;
    app.quick=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"BoerQuick",L"BOER  |  Quick editor",WS_POPUP|WS_CAPTION|WS_SYSMENU,x,y,W,H,nullptr,nullptr,app.instance,nullptr);
    if(!app.quick){app.quickTarget=nullptr;return;}
    auto c=[&](const wchar_t*cls,const wchar_t*t,DWORD flags,int id,int x,int y,int w,int h){HWND hWnd=CreateWindowExW(0,cls,t,WS_CHILD|WS_VISIBLE|flags,n(x),n(y),n(w),n(h),app.quick,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),app.instance,nullptr);SendMessageW(hWnd,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return hWnd;};
    c(L"STATIC",L"",SS_LEFT,QInfo,12,10,316,24);
    for(int i=0;i<WeaponCount;++i)c(L"BUTTON",Weapons[i],WS_TABSTOP,QSlot+i,12+i*80,40,76,26);
    app.quickPreview=c(L"BoerPreview",L"",0,0,12,76,316,105);
    c(L"BUTTON",L"< Preset",WS_TABSTOP,QPrev,12,188,152,28);c(L"BUTTON",L"Preset >",WS_TABSTOP,QNext,176,188,152,28);
    c(L"BUTTON",L"Size -",WS_TABSTOP,QMinus,12,223,76,28);c(L"BUTTON",L"Size +",WS_TABSTOP,QPlus,92,223,76,28);
    c(L"BUTTON",L"Opacity -",WS_TABSTOP,QOpacityDown,172,223,76,28);c(L"BUTTON",L"Opacity +",WS_TABSTOP,QOpacityUp,252,223,76,28);
    c(L"BUTTON",L"Cycle color",WS_TABSTOP,QColor,12,260,100,30);c(L"BUTTON",L"Full editor",WS_TABSTOP,QFull,120,260,100,30);c(L"BUTTON",L"Close / Esc",WS_TABSTOP,QClose,228,260,100,30);
    populateGames();syncEditor();syncQuick();
    ShowWindow(app.quick,SW_SHOW);SetForegroundWindow(app.quick);UpdateWindow(app.quick);refreshOverlay();
}
LRESULT CALLBACK overlayProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_NCHITTEST)return HTTRANSPARENT;
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_ERASEBKGND)return 1;
    return DefWindowProcW(h,msg,w,l);
}
void destroyApp(){
    hideOverlay();if(app.dirty&&!saveConfig())MessageBoxW(app.editor,L"Could not save all settings. Check local profile folder permissions.",L"BOER Crosshair",MB_OK|MB_ICONWARNING);
    DestroyWindow(app.editor);
}
LRESULT CALLBACK editorProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(app.taskbarCreated&&msg==app.taskbarCreated){app.tray=Shell_NotifyIconW(NIM_ADD,&app.notify)!=FALSE;return 0;}
    switch(msg){
    case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);HBRUSH edge=CreateSolidBrush(RGB(51,52,73));RECT rail{px(183),0,px(185),px(BaseHeight)},top{px(185),px(98),px(BaseWidth),px(100)},bar{px(185),px(731),px(BaseWidth),px(733)};FillRect(dc,&rail,edge);FillRect(dc,&top,edge);FillRect(dc,&bar,edge);if(app.page==0){RECT props{px(744),px(114),px(1260),px(703)};FrameRect(dc,&props,edge);}DeleteObject(edge);EndPaint(h,&ps);return 0;}
    case WM_MEASUREITEM:{auto*item=reinterpret_cast<MEASUREITEMSTRUCT*>(l);if(item->CtlType==ODT_COMBOBOX){item->itemHeight=px(24);return TRUE;}break;}
    case WM_DRAWITEM:{auto*d=reinterpret_cast<DRAWITEMSTRUCT*>(l);if(d->CtlType==ODT_COMBOBOX)return drawCombo(*d);return drawEditorButton(*d);}
    case WM_HSCROLL:{HWND slider=reinterpret_cast<HWND>(l);int id=GetDlgCtrlID(slider);if(!app.loading&&id>=SliderBase&&id<SliderBase+10){int value=static_cast<int>(SendMessageW(slider,TBM_GETPOS,0,0));SetDlgItemInt(app.editor,NumericBase+id-SliderBase,static_cast<UINT>(value),TRUE);readEditor();return 0;}break;}
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:
        SetTextColor(reinterpret_cast<HDC>(w),GetDlgCtrlID(reinterpret_cast<HWND>(l))==IdState?(app.enabled?RGB(127,230,171):Accent):Ink);SetBkColor(reinterpret_cast<HDC>(w),Surface);return reinterpret_cast<LRESULT>(app.dark);
    case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(w),Ink);SetBkColor(reinterpret_cast<HDC>(w),RGB(34,35,48));return reinterpret_cast<LRESULT>(app.field);
    case WM_COMMAND:{
        int id=LOWORD(w),code=HIWORD(w);
        if(app.loading)break;
        if(navPage(id)>=0){showPage(navPage(id));return 0;}
        if(id>=IdSlotBase&&id<IdSlotBase+WeaponCount){app.selectedWeapon=id-IdSlotBase;app.games[app.selectedGame].active=app.selectedWeapon;app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();return 0;}
        if(id>=IdPresetBase&&id<IdPresetBase+12){int i=app.browseMap[id-IdPresetBase];if(i>=0){useDesign(gallery()[i].style);syncEditor();refreshOverlay();setStatus(L"Preset applied. Fine-tune in Designer.");}return 0;}
        if(id>=IdFeaturedBase&&id<IdFeaturedBase+4){useDesign(gallery()[Featured[id-IdFeaturedBase]].style);syncEditor();refreshOverlay();showPage(0);setStatus(L"Featured preset applied. Make it yours.");return 0;}
        if(id>=IdBrowseSaveBase&&id<IdBrowseSaveBase+12){int i=app.browseMap[id-IdBrowseSaveBase];if(i>=0){auto p=gallery()[i];storeDesign(p.name,p.style,{},true,false);}return 0;}
        if(id>=IdSavedCardBase&&id<IdSavedCardBase+12){int i=app.savedMap[id-IdSavedCardBase];if(i>=0&&i<static_cast<int>(app.saved.size())){app.savedSelected=i;const auto&d=app.saved[i];useDesign(d.style,d.extra);syncEditor();refreshOverlay();refreshGallery();setStatus(L"Saved design applied. Open Designer to refine.");}return 0;}
        if(id>=IdSavedStarBase&&id<IdSavedStarBase+12){int i=app.savedMap[id-IdSavedStarBase];if(i>=0&&i<static_cast<int>(app.saved.size())){app.saved[i].favorite=!app.saved[i].favorite;app.dirty=true;setStatus(saveConfig()?L"Favorite updated.":L"Could not save favorite.");refreshGallery();}return 0;}
        if((id==IdSearch||id==IdSavedSearch)&&code==EN_CHANGE){app.savedPage=0;app.browsePage=0;refreshGallery();return 0;}
        if((id==IdCategory||id==IdSavedCategory)&&code==CBN_SELCHANGE){app.savedPage=0;app.browsePage=0;refreshGallery();return 0;}
        if(id==IdLayer&&code==CBN_SELCHANGE){app.selectedLayer=std::max(0,static_cast<int>(SendMessageW(control(IdLayer),CB_GETCURSEL,0,0)));syncEditor();return 0;}
        if(id==IdGame&&code==CBN_SELCHANGE){
            app.selectedGame=static_cast<int>(SendMessageW(control(IdGame),CB_GETCURSEL,0,0));if(app.selectedGame<0)app.selectedGame=0;
            app.selectedWeapon=app.games[app.selectedGame].active;app.selectedLayer=0;syncEditor();return 0;
        }
        if(id==IdWeapon&&code==CBN_SELCHANGE){
            app.selectedWeapon=std::max(0,static_cast<int>(SendMessageW(control(IdWeapon),CB_GETCURSEL,0,0)));
            app.games[app.selectedGame].active=app.selectedWeapon;app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();return 0;
        }
        if(id==IdBg&&code==CBN_SELCHANGE){app.background=std::clamp(static_cast<int>(SendMessageW(control(IdBg),CB_GETCURSEL,0,0)),0,2);app.dirty=true;InvalidateRect(app.preview,nullptr,FALSE);return 0;}
        if(id==IdZoom&&code==CBN_SELCHANGE){app.zoom=std::clamp(1+static_cast<int>(SendMessageW(control(IdZoom),CB_GETCURSEL,0,0)),1,3);app.dirty=true;InvalidateRect(app.preview,nullptr,FALSE);return 0;}
        if((id>=NumericBase&&id<NumericBase+10)||id==ColorID||id==OutlineColorID){
            if(code==EN_CHANGE){readEditor();return 0;}if(code==EN_KILLFOCUS){bool valid=true;if(id>=NumericBase&&id<NumericBase+10){auto v=strictInt(textOf(control(id),5));valid=v&&*v>=Minimum[id-NumericBase]&&*v<=Maximum[id-NumericBase];}else valid=parseColor(textOf(control(id),8)).has_value();readEditor();syncEditor();if(!valid)setStatus(L"Invalid or out-of-range entry normalized to a valid value.");return 0;}
        }
        if(id>=FlagBase&&id<FlagBase+6&&code==BN_CLICKED){readEditor();return 0;}
        switch(id){
            case IdDiscoverBrowse:showPage(1);return 0;
            case IdDiscoverDesign:showPage(0);return 0;
            case IdDiscoverSaved:showPage(5);return 0;
            case IdDiscoverRandom:useDesign(gallery()[static_cast<std::size_t>(GetTickCount64()%gallery().size())].style);syncEditor();refreshOverlay();showPage(0);return 0;
            case IdSaveDesign:storeDesign(L"My design",baseEditing(),extraEditing(),false,true);return 0;
            case IdBrowsePrev:--app.browsePage;refreshGallery();return 0;
            case IdBrowseNext:++app.browsePage;refreshGallery();return 0;
            case IdSavedPrev:--app.savedPage;refreshGallery();return 0;
            case IdSavedNext:++app.savedPage;refreshGallery();return 0;
            case IdSavedRename:renameSaved();return 0;
            case IdSavedDelete:deleteSaved();return 0;
            case IdLayerAdd:if(!extraEditing()){Reticle layer{};layer.top=layer.bottom=layer.left=layer.right=false;layer.dot=true;layer.color=0xbb8cff;extraEditing()=layer;app.selectedLayer=1;app.dirty=true;syncEditor();refreshOverlay();}return 0;
            case IdLayerCopy:if(!extraEditing()){extraEditing()=baseEditing();extraEditing()->color=0xbb8cff;app.selectedLayer=1;app.dirty=true;syncEditor();refreshOverlay();}return 0;
            case IdLayerRemove:if(extraEditing()){extraEditing().reset();app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();}return 0;
            case IdSizeDown:case IdSizeUp:scaleSelected(id==IdSizeUp?1.15:0.87);return 0;
            case IdCenter:case IdPosLeft:case IdPosRight:case IdPosUp:case IdPosDown:moveSelected(id);return 0;
            case IdAdd:chooseGame(false);return 0;
            case IdDuplicate:chooseGame(true);return 0;
            case IdRename:renameGame();return 0;
            case IdGallery:openGallery();return 0;
            case IdOnboarding:onboarding();return 0;
            case IdProfileExport:transferStyle(true,true);return 0;
            case IdProfileImport:transferStyle(false,true);return 0;
            case IdRemove:removeGame();return 0;
            case IdEnable:case TrayToggle:toggleEnabled();return 0;
            case IdSave:readEditor();setStatus(saveConfig()?L"Profiles saved locally.":L"Saving failed.");return 0;
            case IdReset:editing()=defaults()[app.selectedWeapon];app.dirty=true;syncEditor();refreshOverlay();return 0;
            case IdExport:transferStyle(true);return 0;
            case IdImport:transferStyle(false);return 0;
            case IdColorChoose:chooseColor(false);return 0;
            case IdOutlineChoose:chooseColor(true);return 0;
            case IdApplyKeys:applyKeys();return 0;
            case TrayEditor:showEditor();return 0;
            case TrayExit:case IdQuit:destroyApp();return 0;
            default:if(id>=TrayWeaponBase&&id<TrayWeaponBase+WeaponCount){app.selectedWeapon=id-TrayWeaponBase;app.games[app.selectedGame].active=app.selectedWeapon;app.dirty=true;syncEditor();refreshOverlay();return 0;}
        }break;
    }
    case WM_HOTKEY:
        switch(static_cast<int>(w)-HotkeyBase){case 0:selectWeapon(1,true);break;case 1:selectWeapon(-1,true);break;case 2:toggleEnabled();break;case 3:showEditor();break;case 8:toggleQuick();break;default:if(w>=HotkeyBase+4&&w<HotkeyBase+8)selectWeapon(static_cast<int>(w)-(HotkeyBase+4));break;}return 0;
    case RefreshMsg:refreshOverlay();return 0;
    case TrayMsg:if(l==WM_RBUTTONUP)trayMenu();else if(l==WM_LBUTTONUP)showEditor();return 0;
    case WM_CLOSE:if(app.tray){if(app.dirty)saveConfig();ShowWindow(h,SW_HIDE);refreshOverlay();}else destroyApp();return 0;
    case WM_TIMER:
        if(app.benchmark&&w==1){KillTimer(h,1);ShowWindow(h,SW_HIDE);return 0;}
        if(app.benchmark&&w==2){KillTimer(h,2);DestroyWindow(h);return 0;}
        break;
    case WM_DISPLAYCHANGE:if(app.editor==h)applyLayout(h);refreshOverlay();return 0;
    case WM_DPICHANGED:if(app.editor==h)applyLayout(h,reinterpret_cast<const RECT*>(l));refreshOverlay();return 0;
    case WM_DESTROY:
        if(app.foregroundHook)UnhookWinEvent(app.foregroundHook);if(app.locationHook)UnhookWinEvent(app.locationHook);if(app.minimizeHook)UnhookWinEvent(app.minimizeHook);
        if(app.tray)Shell_NotifyIconW(NIM_DELETE,&app.notify);
        for(int i=0;i<KeyCount;++i)UnregisterHotKey(h,HotkeyBase+i);
        closeQuick();if(app.overlay)DestroyWindow(app.overlay);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
bool init(HINSTANCE i,bool selfTest){
    app.instance=i;
    INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_HOTKEY_CLASS|ICC_STANDARD_CLASSES|ICC_UPDOWN_CLASS|ICC_BAR_CLASSES};InitCommonControlsEx(&cc);
    refreshFonts();
    app.dark=CreateSolidBrush(Surface);app.field=CreateSolidBrush(RGB(34,35,48));
    WNDCLASSW wc{};wc.hInstance=i;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=app.dark;wc.lpfnWndProc=editorProc;wc.lpszClassName=L"BoerCrosshairEditor";wc.hIcon=LoadIconW(i,MAKEINTRESOURCEW(102));if(!wc.hIcon)wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if(!RegisterClassW(&wc))return false;
    wc.lpfnWndProc=previewProc;wc.lpszClassName=L"BoerPreview";if(!RegisterClassW(&wc))return false;
    wc.lpfnWndProc=quickProc;wc.lpszClassName=L"BoerQuick";if(!RegisterClassW(&wc))return false;
    wc.lpfnWndProc=overlayProc;wc.lpszClassName=L"BoerCrosshairOverlay";wc.hbrBackground=nullptr;if(!RegisterClassW(&wc))return false;
    RECT rc{0,0,BaseWidth,BaseHeight};AdjustWindowRectEx(&rc,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE,0);
    app.editor=CreateWindowExW(0,L"BoerCrosshairEditor",EditorTitle,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,rc.right-rc.left,rc.bottom-rc.top,nullptr,nullptr,i,nullptr);
    if(!app.editor)return false;
    app.overlay=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"BoerCrosshairOverlay",L"BOER Crosshair Overlay",WS_POPUP,0,0,Canvas,Canvas,nullptr,nullptr,i,nullptr);
    if(!app.overlay)return false;
    applyLayout(app.editor);addControls();
    if(selfTest)return app.preview!=nullptr;
    app.foregroundHook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,eventHook,0,0,WINEVENT_OUTOFCONTEXT);
    app.locationHook=SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,EVENT_OBJECT_LOCATIONCHANGE,nullptr,eventHook,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    app.minimizeHook=SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART,EVENT_SYSTEM_MINIMIZEEND,nullptr,eventHook,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    if(!app.foregroundHook||!app.locationHook||!app.minimizeHook){EnableWindow(control(IdEnable),FALSE);setStatus(L"Windows foreground tracking unavailable; preview-only.");}
    if(!registerKeys(app.keys)){
        if(registerKeys(DefaultKeys)){app.keys=DefaultKeys;for(int i=0;i<KeyCount;++i)SendMessageW(control(HotkeyBase+i),HKM_SETHOTKEY,app.keys[i],0);setStatus(L"Saved shortcut conflict. Default shortcuts restored.");}
        else setStatus(L"Global shortcuts unavailable. Choose new combinations and Apply.");
    }
    app.notify.cbSize=sizeof(app.notify);app.notify.hWnd=app.editor;app.notify.uID=1;app.notify.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
    app.notify.uCallbackMessage=TrayMsg;app.notify.hIcon=LoadIconW(i,MAKEINTRESOURCEW(102));if(!app.notify.hIcon)app.notify.hIcon=LoadIconW(nullptr,IDI_APPLICATION);wcscpy_s(app.notify.szTip,L"BOER Crosshair");
    app.taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    app.tray=Shell_NotifyIconW(NIM_ADD,&app.notify)!=FALSE;
    ShowWindow(app.editor,SW_SHOW);UpdateWindow(app.editor);return true;
}
int quickFixture(HINSTANCE instance){
    HWND h=CreateWindowExW(0,L"STATIC",L"BOER synthetic permitted fixture",WS_OVERLAPPEDWINDOW|WS_VISIBLE,40,40,850,560,nullptr,nullptr,instance,nullptr);if(!h)return 42;ShowWindow(h,SW_SHOW);SetForegroundWindow(h);MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return 0;
}
int selfTest(){
    wchar_t temp[MAX_PATH]{};GetTempPathW(MAX_PATH,temp);
    app.config=std::filesystem::path(temp)/(L"boer-crosshair-test-"+std::to_wstring(GetCurrentProcessId())+L".ini");
    std::error_code ec;std::filesystem::remove(app.config,ec);
    if(!init(GetModuleHandleW(nullptr),true))return 11;
    if(app.keys[8]!=MAKEWORD('E',HOTKEYF_CONTROL))return 55;
    if(textOf(app.editor)!=EditorTitle)return 56;
    const LONG_PTR ex=GetWindowLongPtrW(app.overlay,GWL_EXSTYLE);
    if((ex&(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE))!=(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE))return 12;
    if(SendMessageW(app.overlay,WM_NCHITTEST,0,0)!=HTTRANSPARENT||SendMessageW(app.overlay,WM_MOUSEACTIVATE,0,0)!=MA_NOACTIVATE)return 13;
    if(gallery().size()!=24)return 67;
    if(!control(IdGame)||!control(IdWeapon)||!control(IdEnable)||!control(IdSave)||!control(IdGallery)||!control(IdRename)||!control(IdDuplicate)||!control(IdProfileImport))return 14;
    RenameState ns{L"Test profile"};HWND rename=CreateDialogParamW(app.instance,MAKEINTRESOURCEW(100),app.editor,renameProc,reinterpret_cast<LPARAM>(&ns));
    if(!rename||textOf(GetDlgItem(rename,1001))!=L"Test profile")return 24;DestroyWindow(rename);
    GalleryState gs{};HWND galleryWindow=CreateDialogParamW(app.instance,MAKEINTRESOURCEW(101),app.editor,galleryProc,reinterpret_cast<LPARAM>(&gs));
    if(!galleryWindow||!GetDlgItem(galleryWindow,1111))return 25;
    SendMessageW(galleryWindow,WM_COMMAND,MAKEWPARAM(1107,BN_CLICKED),0);if(gs.selected!=7)return 26;DestroyWindow(galleryWindow);
    ShowWindow(app.editor,SW_SHOW);UpdateWindow(app.editor);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdTabGallery,BN_CLICKED),0);if(app.page!=1||!IsWindowVisible(control(IdPresetBase))||IsWindowVisible(control(NumericBase)))return 36;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdPresetBase+3,BN_CLICKED),0);if(!sameStyle(editing(),gallery()[3].style))return 37;
    SetWindowTextW(control(IdSearch),L"Ice T");refreshGallery();if(app.browseMap[0]!=3||app.browseMap[1]!=-1)return 57;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseSaveBase,BN_CLICKED),0);if(app.saved.size()!=1||app.saved[0].name!=L"Ice T"||!app.saved[0].favorite)return 58;
    SetWindowTextW(control(IdSearch),L"");refreshGallery();SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseNext,BN_CLICKED),0);if(app.browseMap[0]!=12)return 68;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowsePrev,BN_CLICKED),0);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSaved,BN_CLICKED),0);if(app.page!=5||app.savedMap[0]!=0)return 59;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSavedCardBase,BN_CLICKED),0);if(!sameStyle(baseEditing(),app.saved[0].style))return 60;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSavedStarBase,BN_CLICKED),0);if(app.saved[0].favorite)return 61;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdTabDesign,BN_CLICKED),0);SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdLayerAdd,BN_CLICKED),0);if(!extraEditing()||app.selectedLayer!=1)return 62;
    SetDlgItemInt(app.editor,NumericBase,34,TRUE);readEditor();if(extraEditing()->length!=34||baseEditing().length==34)return 63;
    app.saved.push_back({L"Layer test",baseEditing(),extraEditing(),true});if(!saveConfig())return 64;
    loadConfig();if(app.saved.size()!=2||!app.saved[1].extra||app.saved[1].extra->length!=34||!extraEditing()||extraEditing()->length!=34)return 65;
    syncEditor();SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdLayerRemove,BN_CLICKED),0);if(extraEditing())return 66;
    
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSlotBase+2,BN_CLICKED),0);if(app.selectedWeapon!=2)return 38;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSlotBase,BN_CLICKED),0);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdTabDesign,BN_CLICKED),0);
    SendMessageW(control(SliderBase),TBM_SETPOS,TRUE,37);SendMessageW(app.editor,WM_HSCROLL,MAKEWPARAM(TB_THUMBPOSITION,0),reinterpret_cast<LPARAM>(control(SliderBase)));if(editing().length!=37)return 39;
    SetDlgItemInt(app.editor,NumericBase,37,TRUE);readEditor();if(editing().length!=37)return 15;
    SetWindowTextW(control(ColorID),L"#12ABEF");readEditor();if(editing().color!=0x12abef)return 16;
    if(!saveConfig())return 17;
    Reticle roundtrip=readStyle(app.config,weaponSection(0,0),Reticle{});
    if(roundtrip.length!=37||roundtrip.color!=0x12abef)return 18;
    const auto validFile=app.config.wstring()+L".export.ini";const auto badFile=app.config.wstring()+L".bad.ini";
    extraEditing()=Reticle{};extraEditing()->offsetX=19; if(!exportStyles(validFile,true))return 27;
    auto imported=loadStyles(validFile,true);if(!imported||(*imported)[0].length!=37||!imported->extras[0]||imported->extras[0]->offsetX!=19)return 28;extraEditing().reset();
    ensureUnicodeIni(badFile);iniWrite(badFile,L"BOER",L"Version",1);iniWrite(badFile,L"BOER",L"Kind",L"Profile");
    if(loadStyles(badFile,true))return 29;
    if(!exportStyles(badFile,false))return 30;
    iniWrite(badFile,L"Reticle",L"Arm length",999);if(loadStyles(badFile,false))return 31;
    DeleteFileW(validFile.c_str());DeleteFileW(badFile.c_str());
    app.games.push_back({L"C:\\PermittedTest\\Fixture.exe",L"Arcade Test",defaults(),2});
    app.games.back().styles[2].angle=39;app.selectedGame=1;app.selectedWeapon=2;if(!saveConfig())return 32;
    loadConfig();if(app.games.size()!=2||app.games[1].name!=L"Arcade Test"||app.games[1].styles[2].angle!=39||app.selectedWeapon!=2||app.enabled)return 33;
    app.games.resize(1);app.selectedGame=0;app.selectedWeapon=0;populateGames();syncEditor();
    app.enabled=false;refreshOverlay();if(IsWindowVisible(app.overlay))return 19;
    toggleEnabled();if(app.enabled)return 20;toggleQuick();if(app.quick||app.quickRegistered)return 40; // no approved app: cannot enable
    RECT synthetic{0,0,800,480}; // Test only: no game or third-party process is involved.
    if(!displayOverlay(editing(),synthetic))return 21;
    RECT actual{};if(!GetWindowRect(app.overlay,&actual)||actual.left!=144||actual.top!=-16)return 22;
    hideOverlay();if(IsWindowVisible(app.overlay))return 23;
    hideOverlay();RECT tight{100,100,260,260};if(!displayOverlay(editing(),tight))return 34;
    if(app.renderedClip.left<=0||app.renderedClip.top<=0||app.renderedClip.right>=Canvas||app.renderedClip.bottom>=Canvas)return 35;
    hideOverlay();
    // The second process is our own inert fixture, never a game or another user's program.
    wchar_t exe[MAX_PATH]{};if(!GetModuleFileNameW(nullptr,exe,MAX_PATH))return 41;
    std::wstring command=L"\""+std::wstring(exe)+L"\" --quick-fixture";STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe,command.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi))return 42;
    struct Child{PROCESS_INFORMATION p;~Child(){TerminateProcess(p.hProcess,0);CloseHandle(p.hProcess);CloseHandle(p.hThread);}} child{pi};
    HWND fixture=nullptr;for(int i=0;i<50&&!fixture;++i){Sleep(100);fixture=FindWindowW(L"STATIC",L"BOER synthetic permitted fixture");}
    if(!fixture)return 43;
    DWORD fixturePid=0;GetWindowThreadProcessId(fixture,&fixturePid);if(fixturePid!=pi.dwProcessId)return 44;
    ShowWindow(fixture,SW_SHOW);SetForegroundWindow(fixture);Sleep(100);if(GetForegroundWindow()!=fixture)return 45;
    app.enabled=true;refreshOverlay();if(app.activeGame!=-1||app.quickRegistered)return 46;toggleQuick();if(app.quick)return 47;
    app.games.push_back({std::wstring(exe),L"Fixture",defaults(),0});
    refreshOverlay();if(app.activeGame!=1)return 48;
    toggleQuick();if(!app.quick||app.quickTarget!=fixture)return 49;
    SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QSlot+2,BN_CLICKED),0);if(app.selectedWeapon!=2)return 50;
    SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QNext,BN_CLICKED),0);if(!sameStyle(editing(),gallery()[app.quickPreset].style))return 51;
    SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QPlus,BN_CLICKED),0);
    closeQuick(true);if(app.quick)return 52;
    SetForegroundWindow(app.editor);refreshOverlay();if(app.quickRegistered||IsWindowVisible(app.overlay))return 53;
    auto old=app.keys;SendMessageW(control(HotkeyBase+8),HKM_SETHOTKEY,old[0],0);applyKeys();if(app.keys!=old)return 54;
    hideOverlay();std::filesystem::remove(app.config,ec);DestroyWindow(app.editor);return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    int argc=0;LPWSTR*argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    bool fixture=argc>1&&wcscmp(argv[1],L"--quick-fixture")==0;
    bool self=argc>1&&wcscmp(argv[1],L"--self-test")==0;
    bool benchmark=argc>1&&wcscmp(argv[1],L"--benchmark")==0;
    if(argv)LocalFree(argv);
    if(fixture)return quickFixture(instance);
    if(self)return selfTest();
    if(benchmark){
        app.benchmark=true;
        if(!init(instance,false))return 30;
        if(!SetTimer(app.editor,1,2000,nullptr)||!SetTimer(app.editor,2,15000,nullptr))return 31;
        MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
        return 0;
    }
    HANDLE singleton=CreateMutexW(nullptr,TRUE,L"Local\\BOERStudio.Crosshair");
    if(!singleton)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){HWND old=FindWindowW(L"BoerCrosshairEditor",nullptr);if(old&&textOf(old)==EditorTitle){ShowWindow(old,SW_RESTORE);SetForegroundWindow(old);}else{MessageBoxW(nullptr,L"Another version of BOER Crosshair is still running.\n\nOpen its tray icon and choose Exit BOER Crosshair (or use Exit inside the editor). The regular window X only hides it. Then launch this new executable again. Your saved settings will be kept.\n\nThe currently running application has not been closed or modified.",L"BOER Crosshair 0.4.1 — close previous version",MB_OK|MB_ICONINFORMATION);}CloseHandle(singleton);return 0;}
    PWSTR local=nullptr;
    if(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)!=S_OK){CloseHandle(singleton);return 2;}
    app.config=std::filesystem::path(local)/L"BOER Crosshair"/L"profiles.ini";CoTaskMemFree(local);
    loadConfig();
    if(!init(instance,false)){MessageBoxW(nullptr,L"BOER Crosshair could not create its native Windows interface.",L"BOER Crosshair",MB_OK|MB_ICONERROR);CloseHandle(singleton);return 3;}
    MSG message{};
    while(GetMessageW(&message,nullptr,0,0)>0){if(app.quick&&(message.hwnd==app.quick||IsChild(app.quick,message.hwnd))){if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE){closeQuick(true);refreshOverlay();continue;}if(IsDialogMessageW(app.quick,&message))continue;}if(!IsDialogMessageW(app.editor,&message)){TranslateMessage(&message);DispatchMessageW(&message);}}
    if(app.font)DeleteObject(app.font);if(app.heading)DeleteObject(app.heading);if(app.smallFont)DeleteObject(app.smallFont);if(app.dark)DeleteObject(app.dark);if(app.field)DeleteObject(app.field);
    ReleaseMutex(singleton);CloseHandle(singleton);return static_cast<int>(message.wParam);
}
