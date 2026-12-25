#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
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
#include "icons.hpp"

using namespace boer;
namespace {
constexpr UINT RefreshMsg=WM_APP+1, TrayMsg=WM_APP+2;
constexpr const wchar_t* EditorTitle=L"BOER Crosshair 0.9.0 — BOER Studio";
constexpr int IdGame=100,IdWeapon=101,IdAdd=102,IdRemove=103,IdEnable=104,IdSave=105,
    IdReset=106,IdExport=107,IdImport=108,IdColorChoose=109,IdOutlineChoose=110,
    IdApplyKeys=111,IdBg=112,IdZoom=113,IdStatus=114,IdQuit=115,IdRename=116,IdDuplicate=117,IdGallery=118,IdProfileExport=119,IdProfileImport=120,IdOnboarding=121,IdPath=122,IdState=123,IdTabDesign=130,IdTabGallery=131,IdTabProfiles=132,IdTabKeys=133,IdSlotBase=140,IdPresetBase=150,IdDiscover=370,IdSaved=371,IdBrowsePrev=372,IdBrowseNext=373,IdSettingsLayer=374,IdSizeValue=375,IdXValue=376,IdYValue=377,IdInspectShape=378,IdInspectTransform=379,IdHeroTitle=380,IdHeroSub=381,IdHeroKicker=382,IdHeroCount=383,IdCanvasZoom=384,IdLayerBaseCard=385,IdLayerExtraCard=386,IdUndo=387,IdRedo=388,IdCanvasHint=389,IdGuides=390,IdCanvasCenter=391,IdBrowseSort=392,IdSavedSort=393,IdBrowseEmpty=394,IdSavedEmpty=395,IdDisplayInfo=396,IdBrandSubtitle=397,IdStatOriginal=398,IdStatSaved=399,IdStatFavorite=530,IdBrowseClear=531,IdSavedClear=532,IdSavedBrowseCTA=533,IdSavedCreateCTA=534,IdActiveDesign=535,IdBrowseEdit=536,IdSavedEdit=537,IdPreciseX=538,IdPreciseY=539,IdApplyPosition=540,IdHelpBrowse=541,IdHelpDesign=542,IdHelpProfiles=543,IdHelpKeys=544,IdHelpHeading1=545,IdHelpHeading2=546,IdHelpHeading3=547,IdAdvanced=548,IdContinueSetup=549,IdSetupEnable=550,IdSetupCopy=551,IdSetupStatus=552,IdSimpleHint=553,IdSetupBrowse=554,IdSettings=162,IdSearch=163,IdCategory=164,IdSavedSearch=165,IdSavedCategory=166,IdSavedPrev=167,IdSavedNext=168,IdSavedCount=169,IdBrowseCount=170,IdSaveDesign=171,IdLayer=172,IdLayerAdd=173,IdLayerRemove=174,IdLayerCopy=175,IdCenter=176,IdSizeDown=177,IdSizeUp=178,IdPosLeft=179,IdPosRight=180,IdPosUp=181,IdPosDown=182,IdSavedDelete=183,IdSavedRename=184,IdDiscoverCount=185,IdDiscoverBrowse=186,IdDiscoverDesign=187,IdDiscoverSaved=188,IdDiscoverRandom=189;
constexpr int QSlot=900,QPrev=910,QNext=911,QMinus=912,QPlus=913,QOpacityDown=914,QOpacityUp=915,QColor=916,QFull=917,QClose=918,QInfo=919,QPresetLabel=920,QHint=921;
constexpr int IdBrowseSaveBase=400,IdSavedCardBase=420,IdSavedStarBase=440,IdFeaturedBase=460;
constexpr int NumericBase=200, FlagBase=220, ColorID=240,OutlineColorID=241,HotkeyBase=250,NumericSpinBase=300,SliderBase=350;
constexpr std::array<int,10> Minimum{1,0,1,1,2,0,0,0,-200,-200};
constexpr std::array<int,10> Maximum{60,60,18,24,110,8,100,359,200,200};
constexpr int TrayEditor=500,TrayToggle=501,TrayExit=502,TrayWeaponBase=510;
constexpr COLORREF Ink=RGB(236,232,247),Muted=RGB(168,161,190),Surface=RGB(19,19,28),Accent=RGB(184,154,255),Panel=RGB(27,27,39),Rail=RGB(23,23,34),Header=RGB(23,23,34),Field=RGB(37,37,51),Edge=RGB(51,50,70);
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
struct DesignState{Reticle base;std::optional<Reticle> extra;};
struct EditHistory{std::vector<DesignState> undo,redo;int lastAction=0;ULONGLONG lastTime=0;};
struct Game {
    std::wstring path,name;
    std::array<Reticle,WeaponCount> styles=defaults();
    int active=0;
    std::array<std::optional<Reticle>,WeaponCount> extra{};
    std::array<EditHistory,WeaponCount> history{};
};
struct SavedDesign {std::wstring name; Reticle style; std::optional<Reticle> extra; bool favorite=false;};
struct App {
    HINSTANCE instance=nullptr;
    HWND editor=nullptr,preview=nullptr,overlay=nullptr,activeWindow=nullptr,quick=nullptr,quickPreview=nullptr,quickTarget=nullptr;
    bool quickRegistered=false;
    int quickPreset=0;
    UINT taskbarCreated=0,dpi=96,layoutDpi=96,layoutX=96,layoutY=96;
    HFONT font=nullptr,heading=nullptr,smallFont=nullptr,sectionFont=nullptr,quickFont=nullptr;
    HBRUSH dark=nullptr,field=nullptr,panel=nullptr,rail=nullptr,header=nullptr;HWND hovered=nullptr;
    HWINEVENTHOOK foregroundHook=nullptr,locationHook=nullptr,minimizeHook=nullptr;
    std::vector<std::array<int,4>> layoutBounds;
    std::vector<HWND> layoutControls;
    std::vector<int> layoutFonts,layoutPages,layoutInspect;
    int originX=0,originY=0,inspector=0,buildingInspector=-1;
    int page=0,buildingPage=-1,selectedLayer=0,browsePage=0,savedPage=0,savedSelected=-1,browseSelected=-1;
    bool advanced=false;bool guides=false,dragging=false,dragRecorded=false;POINT dragStart{};int dragOffsetX=0,dragOffsetY=0;
    std::vector<SavedDesign> saved;
    std::array<int,12> browseMap{},savedMap{};
    std::filesystem::path config;
    std::vector<Game> games{Game{L"",L"Default designer",defaults(),0}};
    std::array<WORD,KeyCount> keys=DefaultKeys;
    int selectedGame=0,selectedWeapon=0,activeGame=-1,background=0,zoom=3;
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
    app.background=std::clamp(iniInt(p,L"General",L"PreviewBackground",0),0,2);app.guides=iniInt(p,L"General",L"CanvasGuides",1)!=0;
    app.zoom=std::clamp(iniInt(p,L"General",L"PreviewZoom",3),1,6);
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
        ok=iniWrite(temporary,L"General",L"PreviewBackground",app.background)&&ok;ok=iniWrite(temporary,L"General",L"CanvasGuides",app.guides?1:0)&&ok;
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
void closeQuick(bool restore=false){HWND target=app.quickTarget;app.quickTarget=nullptr;if(app.quick){DestroyWindow(app.quick);app.quick=nullptr;app.quickPreview=nullptr;}if(app.quickFont){DeleteObject(app.quickFont);app.quickFont=nullptr;}if(restore&&target&&IsWindow(target)&&!IsIconic(target))SetForegroundWindow(target);}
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
void refreshHistoryButtons(){if(!control(IdUndo))return;auto&h=app.games[app.selectedGame].history[app.selectedWeapon];auto undo=L"Undo ("+std::to_wstring(h.undo.size())+L")",redo=L"Redo ("+std::to_wstring(h.redo.size())+L")";SetWindowTextW(control(IdUndo),undo.c_str());SetWindowTextW(control(IdRedo),redo.c_str());EnableWindow(control(IdUndo),!h.undo.empty());EnableWindow(control(IdRedo),!h.redo.empty());}
void pushState(std::vector<DesignState>&stack,DesignState state){if(stack.size()>=40)stack.erase(stack.begin());stack.push_back(std::move(state));}
void rememberSlot(int slot,int action=0){auto&g=app.games[app.selectedGame];auto&h=g.history[slot];auto now=GetTickCount64();if(!action||h.lastAction!=action||now-h.lastTime>650||h.undo.empty()||!h.redo.empty())pushState(h.undo,{g.styles[slot],g.extra[slot]});h.redo.clear();h.lastAction=action;h.lastTime=now;if(slot==app.selectedWeapon)refreshHistoryButtons();}
void rememberEdit(int action=0){rememberSlot(app.selectedWeapon,action);}
void clearCoalesce(){auto&h=app.games[app.selectedGame].history[app.selectedWeapon];h.lastAction=0;}
void useDesign(const Reticle&r,const std::optional<Reticle>&extra={}){if(!sameStyle(baseEditing(),r)||!sameExtra(extraEditing(),extra))rememberEdit();baseEditing()=r;extraEditing()=extra;app.selectedLayer=0;app.dirty=true;}
void syncCanvasControls(){if(!control(IdCanvasHint))return;if(control(IdActiveDesign))InvalidateRect(control(IdActiveDesign),nullptr,FALSE);const auto&r=editing();auto status=std::wstring(app.selectedLayer==1?L"Layer 2":L"Layer 1")+L" • X "+std::to_wstring(r.offsetX)+L" px  /  Y "+std::to_wstring(r.offsetY)+L" px  •  Drag or use arrow keys";SetWindowTextW(control(IdCanvasHint),status.c_str());SetWindowTextW(control(IdGuides),app.guides?L"Guides on":L"Guides off");if(control(IdXValue)){auto x=L"Applied "+std::to_wstring(r.offsetX)+L" px",y=L"Applied "+std::to_wstring(r.offsetY)+L" px";SetWindowTextW(control(IdXValue),x.c_str());SetWindowTextW(control(IdYValue),y.c_str());}if(control(IdPreciseX)){SetDlgItemInt(app.editor,IdPreciseX,static_cast<UINT>(r.offsetX),TRUE);SetDlgItemInt(app.editor,IdPreciseY,static_cast<UINT>(r.offsetY),TRUE);}EnableWindow(control(IdLayerExtraCard),extraEditing().has_value());SetWindowTextW(control(IdLayerExtraCard),extraEditing()?L"Layer 2 · Overlay":L"Layer 2 · Empty");InvalidateRect(control(IdLayerBaseCard),nullptr,FALSE);InvalidateRect(control(IdLayerExtraCard),nullptr,FALSE);refreshHistoryButtons();}
void invalidateButtons(){for(int i=IdSlotBase;i<IdSlotBase+WeaponCount;++i)if(control(i))InvalidateRect(control(i),nullptr,FALSE);if(control(IdState))SetWindowTextW(control(IdState),app.enabled?L"ARMED • approved apps only":L"PAUSED • preview only");if(control(IdEnable)){SetWindowTextW(control(IdEnable),app.enabled?L"Overlay on · Pause":L"Overlay paused · Enable");InvalidateRect(control(IdEnable),nullptr,FALSE);}}
void syncEditor(){
    app.loading=true;
    if(!extraEditing())app.selectedLayer=0;
    if(control(IdSettingsLayer)){auto title=std::wstring(L"POSITION & SIZE  /  ")+(app.selectedLayer==1?L"Layer 2":L"Layer 1");SetWindowTextW(control(IdSettingsLayer),title.c_str());}
    if(control(IdSizeValue)){const auto&value=editing();auto sz=L"Arm "+std::to_wstring(value.length)+L" px  •  Ring "+std::to_wstring(value.ringRadius)+L" px";SetWindowTextW(control(IdSizeValue),sz.c_str());auto x=L"Applied "+std::to_wstring(value.offsetX)+L" px",y=L"Applied "+std::to_wstring(value.offsetY)+L" px";SetWindowTextW(control(IdXValue),x.c_str());SetWindowTextW(control(IdYValue),y.c_str());}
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
    app.loading=false;syncCanvasControls();if(control(IdSetupEnable)){EnableWindow(control(IdSetupEnable),app.games.size()>1);EnableWindow(control(IdSetupCopy),app.selectedGame>0);SetWindowTextW(control(IdSetupStatus),app.selectedGame>0?L"Profile selected. Enable overlay, then open that permitted app.":L"Choose a permitted app first. Nothing is displayed in other windows.");}InvalidateRect(control(IdEnable),nullptr,FALSE);InvalidateRect(control(IdColorChoose),nullptr,FALSE);InvalidateRect(control(IdOutlineChoose),nullptr,FALSE);invalidateButtons();InvalidateRect(app.preview,nullptr,FALSE);
}
void readEditor(int source=0){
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
    if(!sameStyle(r,editing())){rememberEdit(source);editing()=r;InvalidateRect(control(IdColorChoose),nullptr,FALSE);InvalidateRect(control(IdOutlineChoose),nullptr,FALSE);for(int i=0;i<10;++i)SendMessageW(control(SliderBase+i),TBM_SETPOS,TRUE,r.*Members[i]);app.dirty=true;syncCanvasControls();InvalidateRect(app.preview,nullptr,FALSE);refreshOverlay();}
}
void applyHistory(bool redo){auto&h=app.games[app.selectedGame].history[app.selectedWeapon];auto&from=redo?h.redo:h.undo;auto&to=redo?h.undo:h.redo;if(from.empty())return;pushState(to,{baseEditing(),extraEditing()});auto value=std::move(from.back());from.pop_back();baseEditing()=value.base;extraEditing()=value.extra;if(!extraEditing())app.selectedLayer=0;h.lastAction=0;app.dirty=true;syncEditor();refreshOverlay();setStatus(redo?L"Design edit redone.":L"Design edit undone.");}
void setLayerPosition(int x,int y,bool remember){auto&r=editing();x=std::clamp(x,-200,200);y=std::clamp(y,-200,200);if(r.offsetX==x&&r.offsetY==y)return;if(remember)rememberEdit();r.offsetX=x;r.offsetY=y;app.dirty=true;app.loading=true;SetDlgItemInt(app.editor,NumericBase+8,static_cast<UINT>(x),TRUE);SetDlgItemInt(app.editor,NumericBase+9,static_cast<UINT>(y),TRUE);SendMessageW(control(SliderBase+8),TBM_SETPOS,TRUE,x);SendMessageW(control(SliderBase+9),TBM_SETPOS,TRUE,y);SendMessageW(control(NumericSpinBase+8),UDM_SETPOS32,0,x);SendMessageW(control(NumericSpinBase+9),UDM_SETPOS32,0,y);app.loading=false;syncCanvasControls();InvalidateRect(app.preview,nullptr,FALSE);refreshOverlay();}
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
        if(value!=current)rememberEdit();if(outline)editing().outlineColor=value;else editing().color=value;
        app.dirty=true;syncEditor();refreshOverlay();
    }
}
std::wstring styleFileSection(int n){return L"Weapon"+std::to_wstring(n);}
bool exportStyles(const std::filesystem::path& destination,bool wholeProfile){
    std::filesystem::path temporary;try{temporary=tempSibling(destination);ensureUnicodeIni(temporary);
    bool ok=iniWrite(temporary,L"BOER",L"Version",2)&&iniWrite(temporary,L"BOER",L"Kind",wholeProfile?L"Profile":L"Reticle");
    if(wholeProfile){
        for(int w=0;w<WeaponCount;++w){auto section=styleFileSection(w);ok=writeStyle(temporary,section,app.games[app.selectedGame].styles[w])&&writeExtra(temporary,section,app.games[app.selectedGame].extra[w])&&ok;}
    }else ok=writeStyle(temporary,L"Reticle",baseEditing())&&writeExtra(temporary,L"Reticle",extraEditing())&&ok;
    if(ok&&commitIni(temporary,destination))return true;
    }catch(...){/* Invalid or inaccessible destination: keep prior file intact. */}
    if(!temporary.empty())DeleteFileW(temporary.c_str());return false;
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
            for(int w=0;w<WeaponCount;++w){const auto&g=app.games[app.selectedGame];if(!sameStyle(g.styles[w],imported->styles[w])||!sameExtra(g.extra[w],imported->extras[w]))rememberSlot(w);}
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
    setStatus(app.enabled?L"Enabled. Switch to your approved app; Ctrl+E opens quick edit.":L"Paused. No external crosshair is visible.");if(control(IdSetupEnable))SetWindowTextW(control(IdSetupEnable),app.enabled?L"Pause overlay":L"Enable overlay");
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
void darkFrame(HWND h){BOOL enabled=TRUE;COLORREF caption=Header,text=Ink,border=Edge;
    DwmSetWindowAttribute(h,DWMWA_USE_IMMERSIVE_DARK_MODE,&enabled,sizeof(enabled));
    DwmSetWindowAttribute(h,DWMWA_CAPTION_COLOR,&caption,sizeof(caption));
    DwmSetWindowAttribute(h,DWMWA_TEXT_COLOR,&text,sizeof(text));
    DwmSetWindowAttribute(h,DWMWA_BORDER_COLOR,&border,sizeof(border));
}
int px(int logical){return MulDiv(logical,static_cast<int>(app.layoutDpi),96);}
int pxX(int logical){return MulDiv(logical,static_cast<int>(app.layoutX),96);}
int pxY(int logical){return MulDiv(logical,static_cast<int>(app.layoutY),96);}
RECT layoutRect(int x1,int y1,int x2,int y2){return RECT{pxX(x1),pxY(y1),pxX(x2),pxY(y2)};}
void refreshFonts(){
    HFONT oldFont=app.font,oldHead=app.heading,oldSmall=app.smallFont,oldSection=app.sectionFont;
    auto font=[](int size,int weight,int minimum){return CreateFontW(-std::max(minimum,px(size)),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");};
    app.font=font(16,FW_NORMAL,12);app.heading=font(32,FW_SEMIBOLD,20);app.smallFont=font(14,FW_NORMAL,11);app.sectionFont=font(23,FW_SEMIBOLD,16);
    for(std::size_t i=0;i<app.layoutControls.size();++i){
        HFONT f=app.layoutFonts[i]==1?app.heading:app.layoutFonts[i]==2?app.smallFont:app.layoutFonts[i]==3?app.sectionFont:app.font;
        SendMessageW(app.layoutControls[i],WM_SETFONT,reinterpret_cast<WPARAM>(f),TRUE);
    }
    if(oldFont)DeleteObject(oldFont);if(oldHead)DeleteObject(oldHead);if(oldSmall)DeleteObject(oldSmall);if(oldSection)DeleteObject(oldSection);
}
void updateDisplayInfo(HWND h){if(!control(IdDisplayInfo))return;MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi))return;UINT dpi=GetDpiForWindow(h);if(!dpi)dpi=96;auto text=L"Editor display  •  "+std::to_wstring(mi.rcMonitor.right-mi.rcMonitor.left)+L" × "+std::to_wstring(mi.rcMonitor.bottom-mi.rcMonitor.top)+L"  •  "+std::to_wstring(MulDiv(dpi,100,96))+L"% scaling";SetWindowTextW(control(IdDisplayInfo),text.c_str());}
void layoutToClient(HWND h){
    RECT client{};if(!GetClientRect(h,&client)||client.right<=0||client.bottom<=0)return;
    app.layoutX=static_cast<UINT>(std::clamp(static_cast<int>(client.right*96/BaseWidth),48,384));app.layoutY=static_cast<UINT>(std::clamp(static_cast<int>(client.bottom*96/BaseHeight),48,384));int scale=static_cast<int>(std::min(app.layoutX,app.layoutY));
    if(app.layoutDpi!=static_cast<UINT>(scale)||!app.font){app.layoutDpi=static_cast<UINT>(scale);refreshFonts();}
    app.originX=std::max(0,static_cast<int>((client.right-pxX(BaseWidth))/2));
    app.originY=std::max(0,static_cast<int>((client.bottom-pxY(BaseHeight))/2));
    HDWP group=BeginDeferWindowPos(static_cast<int>(app.layoutControls.size()));
    for(std::size_t i=0;i<app.layoutControls.size();++i){
        const auto&b=app.layoutBounds[i];HWND c=app.layoutControls[i];int l=pxX(b[0]),t=pxY(b[1]),width=pxX(b[0]+b[2])-l,height=pxY(b[1]+b[3])-t;if(group)group=DeferWindowPos(group,c,nullptr,app.originX+l,app.originY+t,width,height,SWP_NOACTIVATE|SWP_NOZORDER);
        else MoveWindow(c,app.originX+l,app.originY+t,width,height,FALSE);
    }
    if(group)EndDeferWindowPos(group);
    for(int id:{IdSearch,IdSavedSearch})if(control(id))SendMessageW(control(id),EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(std::max(15,px(18))+std::max(9,px(11)),px(6)));
    for(int id:{IdGame,IdWeapon,IdBg,IdZoom,IdLayer,IdCategory,IdSavedCategory,IdBrowseSort,IdSavedSort})if(control(id)){SendMessageW(control(id),CB_SETITEMHEIGHT,static_cast<WPARAM>(-1),pxY(28));SendMessageW(control(id),CB_SETITEMHEIGHT,0,pxY(26));}
    if(control(IdSaved)){bool compact=app.layoutX<70;SetWindowTextW(control(IdSaved),compact?L"Saved":L"Saved designs");SetWindowTextW(control(IdTabProfiles),L"3. Setup");SetWindowTextW(control(IdSlotBase+1),compact?L"Rifle":Weapons[1]);SetWindowTextW(control(IdSaveDesign),compact?L"Save":L"Save design");}updateDisplayInfo(h);InvalidateRect(h,nullptr,TRUE);if(app.preview)InvalidateRect(app.preview,nullptr,FALSE);
}
void applyLayout(HWND h,const RECT* suggested=nullptr){
    RECT original{};GetWindowRect(h,&original);
    HMONITOR monitor=suggested?MonitorFromRect(suggested,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(monitor,&mi);RECT work=mi.rcWork;
    if(work.right<=work.left||work.bottom<=work.top)work={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    app.dpi=GetDpiForWindow(h);if(!app.dpi)app.dpi=96;
    if(suggested){SetWindowPos(h,nullptr,suggested->left,suggested->top,suggested->right-suggested->left,suggested->bottom-suggested->top,SWP_NOACTIVATE|SWP_NOZORDER);layoutToClient(h);return;}
    app.layoutDpi=static_cast<UINT>(std::clamp(std::min({static_cast<int>(app.dpi),static_cast<int>((work.right-work.left-28)*96/BaseWidth),static_cast<int>((work.bottom-work.top-58)*96/BaseHeight)}),48,384));refreshFonts();
    DWORD style=static_cast<DWORD>(GetWindowLongPtrW(h,GWL_STYLE)),ex=static_cast<DWORD>(GetWindowLongPtrW(h,GWL_EXSTYLE));
    RECT frame{0,0,px(BaseWidth),px(BaseHeight)};AdjustWindowRectExForDpi(&frame,style,FALSE,ex,app.dpi);
    int W=frame.right-frame.left,H=frame.bottom-frame.top;
    int left=std::clamp(static_cast<int>(original.left),static_cast<int>(work.left),static_cast<int>(std::max(work.left,work.right-W))),top=std::clamp(static_cast<int>(original.top),static_cast<int>(work.top),static_cast<int>(std::max(work.top,work.bottom-H)));
    SetWindowPos(h,nullptr,left,top,W,H,SWP_NOACTIVATE|SWP_NOZORDER);layoutToClient(h);
}
LRESULT CALLBACK hoverSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
    const int cid=GetDlgCtrlID(h);const int base=cid>=IdPresetBase&&cid<IdPresetBase+12?IdPresetBase:cid>=IdSavedCardBase&&cid<IdSavedCardBase+12?IdSavedCardBase:cid>=IdFeaturedBase&&cid<IdFeaturedBase+4?IdFeaturedBase:0;
    if(base&&msg==WM_GETDLGCODE)return DefSubclassProc(h,msg,w,l)|DLGC_WANTARROWS;
    if(base&&msg==WM_KEYDOWN&&(w==VK_LEFT||w==VK_RIGHT||w==VK_UP||w==VK_DOWN)){int pos=cid-base,limit=base==IdFeaturedBase?4:12;int step=w==VK_LEFT?-1:w==VK_RIGHT?1:w==VK_UP?-4:4;int next=pos+step;if(next>=0&&next<limit){HWND target=GetDlgItem(app.editor,base+next);if(target&&IsWindowVisible(target)&&IsWindowEnabled(target))SetFocus(target);}return 0;}
    if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS)InvalidateRect(h,nullptr,FALSE);
    if(msg==WM_MOUSEMOVE){if(app.hovered!=h){HWND old=app.hovered;app.hovered=h;if(old&&IsWindow(old))InvalidateRect(old,nullptr,FALSE);TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0};TrackMouseEvent(&t);InvalidateRect(h,nullptr,FALSE);}}
    else if(msg==WM_MOUSELEAVE){if(app.hovered==h)app.hovered=nullptr;InvalidateRect(h,nullptr,FALSE);}
    else if(msg==WM_NCDESTROY){if(app.hovered==h)app.hovered=nullptr;RemoveWindowSubclass(h,hoverSubclass,id);}
    return DefSubclassProc(h,msg,w,l);
}
int searchMargin(){return std::max(15,px(18))+std::max(9,px(11));}
void drawSearchHint(HWND h,HDC dc,const wchar_t* hint){
 RECT rc{};GetClientRect(h,&rc);int size=std::max(13,px(17));boer_icons::draw(dc,boer_icons::Icon::Search,std::max(4,px(6)),(rc.bottom-size)/2,size,Muted);
 if(GetWindowTextLengthW(h)==0&&GetFocus()!=h){rc.left=searchMargin();auto old=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0)));SetTextColor(dc,Muted);SetBkMode(dc,TRANSPARENT);DrawTextW(dc,hint,-1,&rc,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);if(old)SelectObject(dc,old);}
}
LRESULT CALLBACK hintSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
    if(msg==WM_PAINT){LRESULT result=DefSubclassProc(h,msg,w,l);HDC dc=GetDC(h);if(dc){drawSearchHint(h,dc,reinterpret_cast<const wchar_t*>(data));ReleaseDC(h,dc);}return result;}
    if(msg==WM_PRINTCLIENT){LRESULT result=DefSubclassProc(h,msg,w,l);drawSearchHint(h,reinterpret_cast<HDC>(w),reinterpret_cast<const wchar_t*>(data));return result;}
    if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS)InvalidateRect(h,nullptr,TRUE);
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,hintSubclass,id);
    return DefSubclassProc(h,msg,w,l);
}
void drawFieldBorder(HWND h,HDC dc){RECT r{};GetWindowRect(h,&r);OffsetRect(&r,-r.left,-r.top);HBRUSH edge=CreateSolidBrush(GetFocus()==h?Accent:Edge);FrameRect(dc,&r,edge);InflateRect(&r,-1,-1);FrameRect(dc,&r,edge);DeleteObject(edge);}
LRESULT CALLBACK borderSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(msg==WM_NCPAINT){LRESULT r=DefSubclassProc(h,msg,w,l);HDC dc=GetWindowDC(h);if(dc){drawFieldBorder(h,dc);ReleaseDC(h,dc);}return r;}
    if(msg==WM_PRINT){LRESULT r=DefSubclassProc(h,msg,w,l);if(l&PRF_NONCLIENT)drawFieldBorder(h,reinterpret_cast<HDC>(w));return r;}
    if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS){LRESULT r=DefSubclassProc(h,msg,w,l);RedrawWindow(h,nullptr,nullptr,RDW_FRAME|RDW_INVALIDATE);return r;}
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,borderSubclass,id);
    return DefSubclassProc(h,msg,w,l);
}
std::wstring shortcutText(WORD key){
    std::wstring result;BYTE mods=HIBYTE(key);if(mods&HOTKEYF_CONTROL)result+=L"Ctrl + ";if(mods&HOTKEYF_SHIFT)result+=L"Shift + ";if(mods&HOTKEYF_ALT)result+=L"Alt + ";
    WORD vk=LOBYTE(key);if(vk){wchar_t name[64]{};UINT scan=MapVirtualKeyW(vk,MAPVK_VK_TO_VSC);LONG param=static_cast<LONG>(scan<<16);if(mods&HOTKEYF_EXT)param|=1<<24;
        if(GetKeyNameTextW(param,name,64)>0)result+=name;else if(vk>=L'A'&&vk<=L'Z')result+=static_cast<wchar_t>(vk);else result+=L"Key "+std::to_wstring(vk);}
    return result.empty()?L"Press a shortcut":result;
}
void drawHotkey(HWND h,HDC dc){
    RECT rc{};GetClientRect(h,&rc);FillRect(dc,&rc,app.field);auto font=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));auto old=font?SelectObject(dc,font):nullptr;
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,IsWindowEnabled(h)?Ink:Muted);auto text=shortcutText(static_cast<WORD>(SendMessageW(h,HKM_GETHOTKEY,0,0)));
    rc.left+=px(10);rc.right-=px(10);DrawTextW(dc,text.c_str(),-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);if(old)SelectObject(dc,old);
}
LRESULT CALLBACK hotkeySubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(msg==WM_PAINT){PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);drawHotkey(h,dc);EndPaint(h,&ps);return 0;}
    if(msg==WM_PRINTCLIENT){drawHotkey(h,reinterpret_cast<HDC>(w));return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN||msg==WM_KEYUP||msg==WM_SYSKEYUP||msg==HKM_SETHOTKEY||msg==WM_SETFOCUS||msg==WM_KILLFOCUS){LRESULT result=DefSubclassProc(h,msg,w,l);InvalidateRect(h,nullptr,FALSE);return result;}
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,hotkeySubclass,id);
    return DefSubclassProc(h,msg,w,l);
}
void drawComboArrow(HWND h,HDC dc){
    RECT rc{};GetClientRect(h,&rc);int width=std::max(static_cast<int>(GetSystemMetrics(SM_CXVSCROLL)),px(19));RECT arrow{rc.right-width,rc.top,rc.right,rc.bottom};FillRect(dc,&arrow,app.field);
    HBRUSH border=CreateSolidBrush(GetFocus()==h?Accent:Edge);RECT selection{rc.left,rc.top,arrow.left,rc.bottom};FrameRect(dc,&selection,border);InflateRect(&selection,-1,-1);FrameRect(dc,&selection,border);FrameRect(dc,&arrow,border);DeleteObject(border);int size=std::max(11,std::min(width-3,px(17)));boer_icons::draw(dc,boer_icons::Icon::ChevronDown,(arrow.left+arrow.right-size)/2,(arrow.top+arrow.bottom-size)/2,size,GetFocus()==h?Accent:Muted);
}
LRESULT CALLBACK comboSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(msg==WM_PAINT){LRESULT r=DefSubclassProc(h,msg,w,l);HDC dc=GetDC(h);if(dc){drawComboArrow(h,dc);ReleaseDC(h,dc);}return r;}
    if(msg==WM_PRINTCLIENT){LRESULT r=DefSubclassProc(h,msg,w,l);drawComboArrow(h,reinterpret_cast<HDC>(w));return r;}
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,comboSubclass,id);
    return DefSubclassProc(h,msg,w,l);
}
void drawCheck(HWND h,HDC dc){RECT rc{};GetClientRect(h,&rc);FillRect(dc,&rc,app.panel);bool checked=SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED,enabled=IsWindowEnabled(h)!=FALSE;
    int k=std::max(11,px(17)),cy=(rc.top+rc.bottom)/2;RECT square{2,cy-k/2,2+k,cy-k/2+k};HBRUSH b=CreateSolidBrush(checked?RGB(111,76,191):Field);HPEN p=CreatePen(PS_SOLID,1,checked||GetFocus()==h?Accent:RGB(93,88,118));auto ob=SelectObject(dc,b),op=SelectObject(dc,p);RoundRect(dc,square.left,square.top,square.right,square.bottom,px(4),px(4));SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(b);DeleteObject(p);
    if(checked){int size=std::max(9,k-1);boer_icons::draw(dc,boer_icons::Icon::Check,square.left+(k-size)/2,square.top+(k-size)/2,size,Ink);}
    rc.left=square.right+px(8);auto old=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0)));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,enabled?Ink:Muted);auto title=textOf(h,100);DrawTextW(dc,title.c_str(),-1,&rc,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);if(old)SelectObject(dc,old);if(GetFocus()==h)DrawFocusRect(dc,&rc);
}
LRESULT CALLBACK checkSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(msg==WM_PAINT){PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);drawCheck(h,dc);EndPaint(h,&ps);return 0;}
    if(msg==WM_PRINTCLIENT){drawCheck(h,reinterpret_cast<HDC>(w));return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==BM_SETCHECK||msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_KEYUP||msg==WM_SETFOCUS||msg==WM_KILLFOCUS){auto r=DefSubclassProc(h,msg,w,l);InvalidateRect(h,nullptr,FALSE);return r;}
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,checkSubclass,id);return DefSubclassProc(h,msg,w,l);
}
void drawStepper(HWND h,HDC dc){RECT r{};GetClientRect(h,&r);FillRect(dc,&r,app.field);HBRUSH edge=CreateSolidBrush(Edge);FrameRect(dc,&r,edge);int mid=r.bottom/2;RECT divider{r.left+1,mid,r.right-1,mid+1};FillRect(dc,&divider,edge);DeleteObject(edge);int size=std::max(8,std::min({static_cast<int>(r.right-r.left)-2,mid-1,px(13)}));for(int i=0;i<2;++i){int y=i?mid+(r.bottom-mid)/2:mid/2;boer_icons::draw(dc,i?boer_icons::Icon::ChevronDown:boer_icons::Icon::ChevronUp,(r.left+r.right-size)/2,y-size/2,size,IsWindowEnabled(h)?Ink:Muted);}}
LRESULT CALLBACK stepperSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(msg==WM_PAINT){PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);drawStepper(h,dc);EndPaint(h,&ps);return 0;}
    if(msg==WM_PRINTCLIENT){drawStepper(h,reinterpret_cast<HDC>(w));return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_ENABLE){auto result=DefSubclassProc(h,msg,w,l);InvalidateRect(h,nullptr,FALSE);return result;}
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,stepperSubclass,id);return DefSubclassProc(h,msg,w,l);
}
HWND make(const wchar_t*className,const wchar_t*text,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0,HFONT font=nullptr){
    HWND c=CreateWindowExW(ex,className,text,WS_CHILD|WS_VISIBLE|style,app.originX+pxX(x),app.originY+pxY(y),pxX(w),pxY(h),app.editor,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),app.instance,nullptr);
    if(c){if(wcscmp(className,UPDOWN_CLASSW)==0)SetWindowSubclass(c,stepperSubclass,7,0);if(wcscmp(className,L"EDIT")==0)SetWindowSubclass(c,borderSubclass,3,0);if(wcscmp(className,HOTKEY_CLASSW)==0){SetWindowSubclass(c,borderSubclass,3,0);SetWindowSubclass(c,hotkeySubclass,4,0);}if(wcscmp(className,WC_COMBOBOXW)==0){SetWindowSubclass(c,borderSubclass,3,0);SetWindowSubclass(c,comboSubclass,5,0);}if(wcscmp(className,L"BUTTON")==0){if((style&BS_TYPEMASK)==BS_AUTOCHECKBOX){SetWindowTheme(c,L"",L"");SetWindowSubclass(c,checkSubclass,6,0);}if((style&BS_TYPEMASK)==BS_OWNERDRAW)SetWindowSubclass(c,hoverSubclass,1,0);}SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font?font:app.font),TRUE);app.layoutControls.push_back(c);app.layoutBounds.push_back({x,y,w,h});app.layoutFonts.push_back(font==app.heading?1:font==app.smallFont?2:font==app.sectionFont?3:0);app.layoutPages.push_back(app.buildingPage);app.layoutInspect.push_back(app.buildingInspector);}return c;
}
void label(const wchar_t*t,int x,int y,int w,int h=20,HFONT f=nullptr){make(L"STATIC",t,SS_LEFT|SS_NOPREFIX,x,y,w,h,0,0,f);}
void button(const wchar_t*t,int x,int y,int w,int h,int id){make(L"BUTTON",t,WS_TABSTOP|BS_OWNERDRAW,x,y,w,h,id);}
void combo(int id,int x,int y,int w){make(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,x,y,w,300,id);}
void numeric(int i,int x,int y){
    label(Fields[i],x,y+5,130);
    auto slider=make(TRACKBAR_CLASSW,L"",WS_TABSTOP|TBS_NOTICKS|TBS_HORZ,x+134,y-1,235,32,SliderBase+i);
    SendMessageW(slider,TBM_SETRANGEMIN,FALSE,Minimum[i]);SendMessageW(slider,TBM_SETRANGEMAX,TRUE,Maximum[i]);
    make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|ES_CENTER,x+384,y,58,29,NumericBase+i,WS_EX_CLIENTEDGE);
    SendMessageW(control(NumericBase+i),EM_SETLIMITTEXT,5,0);
    auto spin=make(UPDOWN_CLASSW,L"",UDS_SETBUDDYINT|UDS_ARROWKEYS|UDS_NOTHOUSANDS,x+442,y,18,29,NumericSpinBase+i);
    SendMessageW(spin,UDM_SETBUDDY,reinterpret_cast<WPARAM>(control(NumericBase+i)),0);
    SendMessageW(spin,UDM_SETRANGE32,Minimum[i],Maximum[i]);
}
int navPage(int id){switch(id){case IdTabDesign:return 0;case IdTabGallery:return 1;case IdTabProfiles:return 2;case IdTabKeys:return 3;case IdDiscover:return 4;case IdSaved:return 5;case IdSettings:return 6;case IdOnboarding:return 7;default:return -1;}}
int kind(const Reticle&r){return r.ring?3:(r.top||r.bottom||r.left||r.right)?2:1;}
bool matchesName(const std::wstring&name,const std::wstring&query){return lower(name).find(lower(query))!=std::wstring::npos;}
void refreshGallery(){
    const auto presets=gallery();app.browseMap.fill(-1);app.savedMap.fill(-1);
    const auto q=textOf(control(IdSearch),64),sq=textOf(control(IdSavedSearch),64);
    const int category=std::max(0,static_cast<int>(SendMessageW(control(IdCategory),CB_GETCURSEL,0,0)));
    const int sc=std::max(0,static_cast<int>(SendMessageW(control(IdSavedCategory),CB_GETCURSEL,0,0)));
    std::vector<int> matches,savedMatches;
    for(int i=0;i<static_cast<int>(presets.size());++i)if(matchesName(presets[i].name,q)&&(category==0||kind(presets[i].style)==category))matches.push_back(i);
    int order=static_cast<int>(SendMessageW(control(IdBrowseSort),CB_GETCURSEL,0,0));if(order==1)std::stable_sort(matches.begin(),matches.end(),[&](int a,int b){return lower(presets[a].name)<lower(presets[b].name);});
    int browsePages=std::max(1,(static_cast<int>(matches.size())+11)/12);app.browsePage=std::clamp(app.browsePage,0,browsePages-1);
    for(int j=0;j<12&&app.browsePage*12+j<static_cast<int>(matches.size());++j)app.browseMap[j]=matches[app.browsePage*12+j];
    for(int i=0;i<static_cast<int>(app.saved.size());++i){const auto&d=app.saved[i];if(matchesName(d.name,sq)&&(sc==0||(sc==1&&d.favorite)||(sc>=2&&kind(d.style)==sc-1)))savedMatches.push_back(i);}
    int savedOrder=static_cast<int>(SendMessageW(control(IdSavedSort),CB_GETCURSEL,0,0));if(savedOrder==1)std::reverse(savedMatches.begin(),savedMatches.end());else if(savedOrder==2)std::stable_sort(savedMatches.begin(),savedMatches.end(),[&](int a,int b){return lower(app.saved[a].name)<lower(app.saved[b].name);});else if(savedOrder==3)std::stable_sort(savedMatches.begin(),savedMatches.end(),[&](int a,int b){return app.saved[a].favorite&&!app.saved[b].favorite;});
    int pages=std::max(1,(static_cast<int>(savedMatches.size())+11)/12);app.savedPage=std::clamp(app.savedPage,0,pages-1);
    for(int j=0;j<12&&app.savedPage*12+j<static_cast<int>(savedMatches.size());++j)app.savedMap[j]=savedMatches[app.savedPage*12+j];
    for(int j=0;j<12;++j){
        auto b=control(IdPresetBase+j),bs=control(IdBrowseSaveBase+j),card=control(IdSavedCardBase+j),star=control(IdSavedStarBase+j);
        if(app.browseMap[j]>=0){const auto&p=presets[app.browseMap[j]];bool already=std::any_of(app.saved.begin(),app.saved.end(),[&](const SavedDesign&d){return lower(d.name)==lower(p.name)&&sameStyle(d.style,p.style)&&!d.extra;});SetWindowTextW(b,p.name);SetWindowTextW(bs,already?L"Saved":L"Save");EnableWindow(bs,!already);}
        if(app.savedMap[j]>=0){const auto&d=app.saved[app.savedMap[j]];SetWindowTextW(card,d.name.c_str());SetWindowTextW(star,d.favorite?L"Favorited":L"Favorite");}
        ShowWindow(b,app.page==1&&app.browseMap[j]>=0?SW_SHOW:SW_HIDE);ShowWindow(bs,app.page==1&&app.browseMap[j]>=0?SW_SHOW:SW_HIDE);
        ShowWindow(card,app.page==5&&app.savedMap[j]>=0?SW_SHOW:SW_HIDE);ShowWindow(star,app.page==5&&app.savedMap[j]>=0?SW_SHOW:SW_HIDE);if(app.page==1&&app.browseMap[j]>=0)SetWindowPos(bs,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);if(app.page==5&&app.savedMap[j]>=0)SetWindowPos(star,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        InvalidateRect(b,nullptr,FALSE);InvalidateRect(card,nullptr,FALSE);
    }
    auto message=std::to_wstring(matches.size())+L" original designs  •  Page "+std::to_wstring(app.browsePage+1)+L" / "+std::to_wstring(browsePages)+L"  •  Click or Space to apply  ·  Arrow keys to browse";EnableWindow(control(IdBrowsePrev),app.browsePage>0);EnableWindow(control(IdBrowseNext),app.browsePage+1<browsePages);
    SetWindowTextW(control(IdBrowseCount),message.c_str());
    auto count=std::to_wstring(savedMatches.size())+L" designs  •  Page "+std::to_wstring(app.savedPage+1)+L" / "+std::to_wstring(pages);
    if(savedMatches.empty())count=L"No matching saved designs.";else count+=L"  •  Click or Space to apply  ·  Arrow keys to browse";
    if(control(IdBrowseEmpty))ShowWindow(control(IdBrowseEmpty),app.page==1&&matches.empty()?SW_SHOW:SW_HIDE);
    if(control(IdSavedEmpty))ShowWindow(control(IdSavedEmpty),app.page==5&&savedMatches.empty()?SW_SHOW:SW_HIDE);
    ShowWindow(control(IdBrowseClear),app.page==1&&matches.empty()?SW_SHOW:SW_HIDE);
    ShowWindow(control(IdSavedClear),app.page==5&&savedMatches.empty()&&!app.saved.empty()?SW_SHOW:SW_HIDE);
    ShowWindow(control(IdSavedBrowseCTA),app.page==5&&app.saved.empty()?SW_SHOW:SW_HIDE);ShowWindow(control(IdSavedCreateCTA),app.page==5&&app.saved.empty()?SW_SHOW:SW_HIDE);
    if(control(IdSavedEmpty))SetWindowTextW(control(IdSavedEmpty),app.saved.empty()?L"Your collection starts here. Save a preset or create your own.":L"No matches in your collection. Try a different filter.");
    SetWindowTextW(control(IdSavedCount),count.c_str());EnableWindow(control(IdSavedPrev),app.savedPage>0);EnableWindow(control(IdSavedNext),app.savedPage+1<pages);
    int favorites=static_cast<int>(std::count_if(app.saved.begin(),app.saved.end(),[](const SavedDesign&d){return d.favorite;}));
    auto originals=std::to_wstring(presets.size()),savedCount=std::to_wstring(app.saved.size()),favoriteCount=std::to_wstring(favorites);SetWindowTextW(control(IdStatOriginal),originals.c_str());SetWindowTextW(control(IdStatSaved),savedCount.c_str());SetWindowTextW(control(IdStatFavorite),favoriteCount.c_str());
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
void scaleSelected(double scale){rememberEdit();auto&r=editing();for(int i:{0,1,2,3,4,5}){auto member=Members[i];int old=r.*member;int v=static_cast<int>(std::lround(old*scale));if(v==old&&old>0)v+=scale>1?1:-1;r.*member=v;}r=clamp(r);app.dirty=true;syncEditor();refreshOverlay();setStatus(L"Selected layer size changed.");}
void moveSelected(int id){const auto&r=editing();int x=r.offsetX,y=r.offsetY;if(id==IdCenter)x=y=0;else if(id==IdPosLeft)--x;else if(id==IdPosRight)++x;else if(id==IdPosUp)--y;else if(id==IdPosDown)++y;setLayerPosition(x,y,true);setStatus(L"Selected layer position changed.");}
bool visibleStudioControl(std::size_t i,int page){
    auto h=app.layoutControls[i]; const auto id=GetDlgCtrlID(h);
    const auto &b=app.layoutBounds[i];const int p=app.layoutPages[i],ins=app.layoutInspect[i];
    if(p>=0&&(p!=page||(ins>=0&&ins!=app.inspector)))return false;
    if(id==IdWeapon||id==IdLayer)return false;
    if(id==IdTabKeys||id==IdSettings)return app.advanced;
    if(p<0&&b[0]>=552&&b[0]<940&&b[1]<100)return app.advanced;
    if(p==0){
        if(id==IdContinueSetup)return !app.advanced;
        if(id==IdSimpleHint)return !app.advanced;
        if(!app.advanced){
            if(b[0]<744&&b[1]>=607)return false;
            if(id==IdInspectShape||id==IdInspectTransform)return false;
            if(b[0]>=744&&b[1]>=388&&b[1]<430&&id!=IdSimpleHint)return false;
            if(b[0]>=744&&b[1]>=432&&b[1]<527&&id!=FlagBase+4&&id!=FlagBase+5&&id!=IdSimpleHint)return false;
            if(b[0]>=744&&b[1]>=598&&b[1]<650)return false;
        }
    }
    if(p==2){
        if(id==IdSetupCopy||id==IdSetupEnable||id==IdSetupStatus||id==IdSetupBrowse)return !app.advanced;
        if(!app.advanced&&((b[1]>=282&&b[1]<590)||id==IdRemove))return false;
    }
    return true;
}
void showPage(int page){
    if(page<0||page>7)return;
    app.page=page;
    if(!app.advanced)app.inspector=0;
    for(std::size_t i=0;i<app.layoutControls.size();++i)ShowWindow(app.layoutControls[i],visibleStudioControl(i,page)?SW_SHOW:SW_HIDE);
    SetWindowTextW(control(IdAdvanced),app.advanced?L"Simple mode":L"Advanced");
    EnableWindow(control(IdSetupCopy),app.selectedGame>0);
    SetWindowTextW(control(IdSetupStatus),app.selectedGame>0?L"Profile selected. Enable overlay, then open that permitted app.":L"Choose a permitted app first. Nothing is displayed in other windows.");
    SetWindowTextW(control(IdSetupEnable),app.enabled?L"Pause overlay":L"Enable overlay");
    EnableWindow(control(IdSetupEnable),app.games.size()>1);
    for(int id:{IdDiscover,IdTabGallery,IdSaved,IdTabDesign,IdTabProfiles,IdTabKeys,IdSettings,IdOnboarding})InvalidateRect(control(id),nullptr,FALSE);
    refreshGallery();InvalidateRect(app.editor,nullptr,TRUE);
}
void showInspector(int index){if(index<0||index>1)return;app.advanced=true;app.inspector=index;if(app.page==0)showPage(0);InvalidateRect(control(IdInspectShape),nullptr,FALSE);InvalidateRect(control(IdInspectTransform),nullptr,FALSE);InvalidateRect(app.editor,nullptr,TRUE);}
void categoryCombo(int id,int x,int y,int w,bool saved){
    combo(id,x,y,w);for(auto t:{L"All designs",L"Minimal / dots",L"Classic / lines",L"Rings"})SendMessageW(control(id),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
    if(saved)SendMessageW(control(id),CB_INSERTSTRING,1,reinterpret_cast<LPARAM>(L"Favorites"));
    SendMessageW(control(id),CB_SETCURSEL,0,0);
}
void sortCombo(int id,int x,int y,int w,bool saved){combo(id,x,y,w);if(saved){for(auto t:{L"Added order",L"Newest first",L"Name A–Z",L"Favorites first"})SendMessageW(control(id),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));}else for(auto t:{L"Original order",L"Name A–Z"})SendMessageW(control(id),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));SendMessageW(control(id),CB_SETCURSEL,0,0);}
void searchBox(int id,int x,int y,int w,const wchar_t*hint){
    auto e=make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,x,y,w,32,id,WS_EX_CLIENTEDGE);
    SendMessageW(e,EM_SETLIMITTEXT,64,0);SendMessageW(e,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(searchMargin(),px(6)));SetWindowSubclass(e,hintSubclass,2,reinterpret_cast<DWORD_PTR>(hint));
}
void addControls(){
    app.loading=true;
    // The brand lockup is drawn as one aligned vector/text group in the editor paint path.
    label(L"Library",26,107,145,20,app.smallFont);
    button(L"Start here",18,135,153,43,IdDiscover);button(L"1. Choose",18,184,153,43,IdTabGallery);button(L"Saved designs",18,233,153,43,IdSaved);
    label(L"Workspace",26,305,145,21,app.smallFont);
    button(L"2. Customize",18,334,153,43,IdTabDesign);button(L"3. Setup",18,383,153,43,IdTabProfiles);button(L"Keybinds",18,432,153,43,IdTabKeys);

    button(L"Advanced",18,484,153,43,IdAdvanced);button(L"Settings",18,532,153,43,IdSettings);button(L"Quick start",18,581,153,43,IdOnboarding);
    button(L"Current reticle · Edit",18,636,153,60,IdActiveDesign);
    label(L"v0.9 PREVIEW",26,706,145,23,app.smallFont);
    label(L"Application",202,18,330,20,app.smallFont);
    combo(IdGame,202,42,330);make(L"STATIC",L"",SS_PATHELLIPSIS,202,76,330,18,IdPath,0,app.smallFont);
    label(L"Weapon slot",552,18,370,20,app.smallFont);
    combo(IdWeapon,552,42,370);for(auto t:Weapons)SendMessageW(control(IdWeapon),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));ShowWindow(control(IdWeapon),SW_HIDE);
    for(int i=0;i<WeaponCount;++i)button(Weapons[i],552+i*94,42,89,32,IdSlotBase+i);
    make(L"STATIC",L"PAUSED • preview only",SS_LEFT,948,18,300,20,IdState,0,app.smallFont);
    button(L"Overlay paused · Enable",948,42,300,32,IdEnable);
    app.buildingPage=0;
    label(L"2. Customize",202,111,280,39,app.heading);
    button(L"Undo",486,114,116,34,IdUndo);button(L"Redo",612,114,120,34,IdRedo);
    label(L"Live canvas · Select and position",204,153,520,22,app.smallFont);
    app.preview=make(L"BoerPreview",L"",WS_TABSTOP,202,181,530,342,0);
    combo(IdBg,202,537,156);for(auto t:{L"Dark grid",L"Light",L"Neutral gray"})SendMessageW(control(IdBg),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
    SendMessageW(control(IdBg),CB_SETCURSEL,app.background,0);
    combo(IdZoom,368,537,125);for(auto t:{L"Actual 1×",L"Zoom 2×",L"Zoom 3×",L"Zoom 4×",L"Zoom 5×",L"Zoom 6×"})SendMessageW(control(IdZoom),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));SendMessageW(control(IdZoom),CB_SETCURSEL,app.zoom-1,0);
    button(L"Guides on",503,537,110,28,IdGuides);button(L"Save design",623,537,109,28,IdSaveDesign);
    make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,204,577,526,22,IdCanvasHint,0,app.smallFont);
    label(L"Layers",204,607,530,20,app.smallFont);
    app.buildingPage=-1;combo(IdLayer,202,650,250);ShowWindow(control(IdLayer),SW_HIDE);app.buildingPage=0;
    button(L"Layer 1 · Base",202,631,257,47,IdLayerBaseCard);button(L"Layer 2 · Empty",469,631,263,47,IdLayerExtraCard);
    button(L"Add layer",202,684,126,30,IdLayerAdd);button(L"Duplicate",338,684,126,30,IdLayerCopy);button(L"Remove",474,684,126,30,IdLayerRemove);button(L"Center",610,684,122,30,IdCanvasCenter);
    label(L"Crosshair controls",762,120,490,40,app.heading);
    button(L"Geometry",762,162,232,37,IdInspectShape);button(L"Transform",1004,162,232,37,IdInspectTransform);
    app.buildingInspector=0;
    for(int i=0;i<6;++i)numeric(i,762,214+i*35);
    label(L"Components",764,432,470,20,app.smallFont);
    for(int i=0;i<6;++i)make(L"BUTTON",Flags[i],WS_TABSTOP|BS_AUTOCHECKBOX,764+(i%3)*157,460+(i/3)*31,153,27,FlagBase+i);
    label(L"Color",764,530,470,20,app.smallFont);
    label(L"Fill",764,561,70);make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|ES_CENTER,820,557,106,31,ColorID,WS_EX_CLIENTEDGE);
    button(L"Choose",936,557,105,31,IdColorChoose);
    label(L"Outline",764,602,75);make(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|ES_CENTER,840,598,100,31,OutlineColorID,WS_EX_CLIENTEDGE);
    button(L"Choose",950,598,105,31,IdOutlineChoose);
    SendMessageW(control(ColorID),EM_SETLIMITTEXT,7,0);SendMessageW(control(OutlineColorID),EM_SETLIMITTEXT,7,0);
    app.buildingInspector=1;
    label(L"APPEARANCE & POSITION",764,216,470,22,app.smallFont);
    for(int i=6;i<10;++i)numeric(i,762,256+(i-6)*51);
    label(L"Position is relative to the selected layer's center.",764,479,465,40,app.smallFont);
    label(L"Zoom changes the canvas only; overlay dimensions stay exact.",764,529,465,52,app.smallFont);
    app.buildingInspector=-1;
    button(L"Reset selected layer",762,658,232,36,IdReset);
    label(L"Live changes",1011,669,224,22,app.smallFont);
    button(L"Continue to setup",202,632,530,48,IdContinueSetup);
    make(L"STATIC",L"Open Advanced for more controls.",SS_LEFT|SS_NOPREFIX,764,625,466,26,IdSimpleHint,0,app.smallFont);
    app.buildingPage=1;
    label(L"1. Choose a crosshair",202,111,1040,39,app.heading);
    searchBox(IdSearch,202,161,504,L"Search built-in designs");categoryCombo(IdCategory,716,160,244,false);sortCombo(IdBrowseSort,970,160,274,false);
    make(L"STATIC",L"",SS_LEFT,202,200,1038,22,IdBrowseCount,0,app.smallFont);
    for(int i=0;i<12;++i){int x=202+(i%4)*263,y=230+(i/4)*151;make(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW|WS_CLIPSIBLINGS,x,y,253,143,IdPresetBase+i);make(L"BUTTON",L"Save",WS_TABSTOP|BS_OWNERDRAW|WS_CLIPSIBLINGS,x+161,y+7,85,29,IdBrowseSaveBase+i);}
    make(L"STATIC",L"No presets match. Try a different name or collection.",SS_CENTER|SS_NOPREFIX,350,358,745,36,IdBrowseEmpty,0,app.font);button(L"Clear search & filters",580,408,280,42,IdBrowseClear);
    button(L"Previous page",202,690,163,28,IdBrowsePrev);button(L"Next page",375,690,163,28,IdBrowseNext);button(L"Customize selected",812,690,210,28,IdBrowseEdit);button(L"Featured designs",1032,690,212,28,IdGallery);
    app.buildingPage=2;
    label(L"3. App setup",202,111,1040,39,app.heading);
    label(L"Choose an exact executable only if its publisher and mode permit overlays.",204,164,1020,28);
    button(L"Add permitted application",202,216,510,52,IdAdd);button(L"Remove selected profile",735,216,509,52,IdRemove);
    button(L"Rename selected profile",202,282,510,45,IdRename);button(L"Duplicate to approved app",735,282,509,45,IdDuplicate);
    label(L"Import and export",204,359,1010,24,app.smallFont);
    label(L"Transfer your designs without sharing executable paths or overlay permissions.",204,396,1010,30);
    button(L"Export selected slot",202,438,510,45,IdExport);button(L"Import selected slot",735,438,509,45,IdImport);
    button(L"Export all four slots",202,497,510,45,IdProfileExport);button(L"Import all four slots",735,497,509,45,IdProfileImport);
    make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,204,295,1000,48,IdSetupStatus);
    button(L"Copy current default crosshair to app",202,355,510,50,IdSetupCopy);
    button(L"Enable overlay",735,355,509,50,IdSetupEnable);
    label(L"Switch to your permitted app. Press Ctrl+E while it is in front for the quick editor.",204,590,1010,38,app.smallFont);
    label(L"Fortnite and Call of Duty are excluded. No external overlay in unrelated windows.",204,634,1010,30,app.smallFont);
    button(L"Back to crosshairs",202,673,275,35,IdSetupBrowse);
    app.buildingPage=3;
    label(L"Keybinds",202,111,1040,39,app.heading);
    label(L"Choose a key combination, then Apply. Conflicts restore the last working set.",204,163,1030,30);
    label(L"Action",204,220,500,28,app.smallFont);make(L"STATIC",L"Keyboard shortcut",SS_CENTER|SS_NOPREFIX,735,220,509,28,0,0,app.smallFont);
    for(int i=0;i<KeyCount;++i){
        int y=255+i*43;label(HotkeyLabels[i],204,y+6,500);
        make(HOTKEY_CLASSW,L"",WS_TABSTOP,735,y,509,32,HotkeyBase+i,WS_EX_CLIENTEDGE);
        SendMessageW(control(HotkeyBase+i),HKM_SETHOTKEY,app.keys[i],0);
        SendMessageW(control(HotkeyBase+i),HKM_SETRULES,HKCOMB_NONE,MAKELPARAM(HOTKEYF_CONTROL|HOTKEYF_SHIFT,0));
    }
    button(L"Apply shortcuts",202,663,240,39,IdApplyKeys);label(L"Ctrl+E quick editor works only in an approved foreground app.",460,673,720,25,app.smallFont);
    app.buildingPage=4;
    label(L"Get started",202,111,1040,39,app.heading);
    make(L"STATIC",L"THREE SIMPLE STEPS",SS_LEFT|SS_NOPREFIX,230,164,975,24,IdHeroKicker,0,app.smallFont);
    make(L"STATIC",L"Choose. Customize. Use.",SS_LEFT|SS_NOPREFIX,230,197,975,42,IdHeroTitle,0,app.heading);
    make(L"STATIC",L"Pick a design below, change how it looks, then set it up for a permitted app.",SS_LEFT|SS_NOPREFIX,230,240,975,22,IdHeroSub);
    make(L"STATIC",L"24",SS_LEFT,244,274,266,35,IdStatOriginal,0,app.heading);label(L"Original presets",244,314,266,21,app.smallFont);
    make(L"STATIC",L"0",SS_LEFT,570,274,266,35,IdStatSaved,0,app.heading);label(L"Saved locally",570,314,266,21,app.smallFont);
    make(L"STATIC",L"0",SS_LEFT,896,274,266,35,IdStatFavorite,0,app.heading);label(L"Favorites",896,314,266,21,app.smallFont);
    button(L"1. Choose crosshair",202,382,253,44,IdDiscoverBrowse);button(L"2. Customize",465,382,253,44,IdDiscoverDesign);button(L"Your saved designs",728,382,253,44,IdDiscoverSaved);button(L"Try a random preset",991,382,253,44,IdDiscoverRandom);
    label(L"Featured originals",204,452,1038,24,app.smallFont);
    for(int i=0;i<4;++i)button(gallery()[std::array<int,4>{0,1,3,6}[i]].name,202+i*263,486,253,182,IdFeaturedBase+i);
    label(L"Local collection • No accounts or telemetry.",204,682,1023,26,app.smallFont);
    app.buildingPage=5;
    label(L"Saved designs",202,111,1040,39,app.heading);
    searchBox(IdSavedSearch,202,161,504,L"Search your collection");categoryCombo(IdSavedCategory,716,160,244,true);sortCombo(IdSavedSort,970,160,274,true);
    make(L"STATIC",L"",SS_LEFT,202,200,1038,22,IdSavedCount,0,app.smallFont);
    for(int i=0;i<12;++i){int x=202+(i%4)*263,y=230+(i/4)*151;make(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW|WS_CLIPSIBLINGS,x,y,253,143,IdSavedCardBase+i);make(L"BUTTON",L"Favorite",WS_TABSTOP|BS_OWNERDRAW|WS_CLIPSIBLINGS,x+145,y+7,101,29,IdSavedStarBase+i);}
    make(L"STATIC",L"Your collection starts here. Save a preset or create your own.",SS_CENTER|SS_NOPREFIX,350,358,745,36,IdSavedEmpty,0,app.font);button(L"Clear search & filters",580,408,280,42,IdSavedClear);button(L"Browse original presets",454,408,252,42,IdSavedBrowseCTA);button(L"Create a new design",722,408,252,42,IdSavedCreateCTA);
    button(L"Previous page",202,690,163,28,IdSavedPrev);button(L"Next page",375,690,163,28,IdSavedNext);
    button(L"Edit current reticle",548,690,254,28,IdSavedEdit);button(L"Rename selected",812,690,207,28,IdSavedRename);button(L"Delete selected",1029,690,215,28,IdSavedDelete);
    app.buildingPage=6;
    label(L"Settings",202,111,1040,39,app.heading);
    label(L"Display",204,169,1010,25,app.smallFont);
    label(L"Windowed / borderless native overlay",204,208,1010,32);make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,204,270,1025,20,IdDisplayInfo,0,app.smallFont);
    label(L"Tracks only an explicitly approved foreground app. Exclusive fullscreen is not supported.",204,242,1000,24,app.smallFont);
    make(L"STATIC",L"POSITION & SIZE / Layer 1",SS_LEFT|SS_NOPREFIX,204,316,1010,25,IdSettingsLayer,0,app.smallFont);
    label(L"Scale geometry",204,357,300,30);button(L"Smaller",480,350,110,38,IdSizeDown);button(L"Larger",610,350,110,38,IdSizeUp);make(L"STATIC",L"",SS_LEFT,740,359,500,28,IdSizeValue);
    label(L"Position X",204,409,300,30);button(L"Move left one pixel",480,402,110,38,IdPosLeft);button(L"Move right one pixel",610,402,110,38,IdPosRight);make(L"EDIT",L"0",WS_TABSTOP|ES_AUTOHSCROLL|ES_RIGHT,740,402,100,38,IdPreciseX,WS_EX_CLIENTEDGE);make(L"STATIC",L"",SS_LEFT,860,411,380,28,IdXValue);SendMessageW(control(IdPreciseX),EM_SETLIMITTEXT,5,0);
    label(L"Position Y",204,461,300,30);button(L"Move up one pixel",480,454,110,38,IdPosUp);button(L"Move down one pixel",610,454,110,38,IdPosDown);make(L"EDIT",L"0",WS_TABSTOP|ES_AUTOHSCROLL|ES_RIGHT,740,454,100,38,IdPreciseY,WS_EX_CLIENTEDGE);make(L"STATIC",L"",SS_LEFT,860,463,380,28,IdYValue);SendMessageW(control(IdPreciseY),EM_SETLIMITTEXT,5,0);
    button(L"Center selected layer",480,508,240,38,IdCenter);button(L"Apply X / Y",740,508,170,38,IdApplyPosition);label(L"−200 to 200 px",930,518,280,24,app.smallFont);
    label(L"Startup & privacy",204,583,1010,25,app.smallFont);
    label(L"Always starts paused. Preferences and designs are stored on this device; no network or capture access.",204,619,995,49,app.smallFont);
    app.buildingPage=7;
    label(L"Quick start",202,111,1040,39,app.heading);
    make(L"STATIC",L"1. Design your reticle",SS_LEFT|SS_NOPREFIX,220,170,680,38,IdHelpHeading1,0,app.sectionFont);label(L"Choose a built-in design or create your own. The designer works without a game.",220,218,1000,28);button(L"Browse presets",220,265,240,38,IdHelpBrowse);button(L"Open designer",470,265,240,38,IdHelpDesign);
    make(L"STATIC",L"2. Approve an application",SS_LEFT|SS_NOPREFIX,220,340,900,38,IdHelpHeading2,0,app.sectionFont);label(L"Only choose an exact executable and mode that explicitly permit overlays.",220,387,1000,28);label(L"Fortnite and Call of Duty are excluded. No overlay in unrelated windows.",220,417,1000,24,app.smallFont);button(L"Open profiles",220,451,240,38,IdHelpProfiles);
    make(L"STATIC",L"3. Set up shortcuts",SS_LEFT|SS_NOPREFIX,220,526,900,38,IdHelpHeading3,0,app.sectionFont);label(L"Ctrl + E opens the compact editor only while an approved app is foreground.",220,571,1000,28);button(L"Open keybinds",220,613,240,38,IdHelpKeys);
    label(L"Local settings · No game capture, injection or telemetry.",204,675,1020,26,app.smallFont);
    app.buildingPage=-1;
    make(L"STATIC",L"Paused • add an approved app; preview is always available.",SS_LEFT,202,744,750,27,IdStatus,0,app.smallFont);
    button(L"Save changes",970,735,170,37,IdSave);button(L"Exit",1150,735,92,37,IdQuit);
    populateGames();syncEditor();updateDisplayInfo(app.editor);showPage(4);
}
void rounded(HDC dc,RECT r,COLORREF fill,COLORREF border,int radius){
    HBRUSH b=CreateSolidBrush(fill);HPEN p=CreatePen(PS_SOLID,1,border);auto ob=SelectObject(dc,b),op=SelectObject(dc,p);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,std::max(2,radius),std::max(2,radius));SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);
}
COLORREF rgb24(std::uint32_t c){return RGB((c>>16)&255,(c>>8)&255,c&255);}
std::uint32_t bgr24(COLORREF c){return (static_cast<std::uint32_t>(GetRValue(c))<<16)|(static_cast<std::uint32_t>(GetGValue(c))<<8)|GetBValue(c);}
void drawDesignCard(const DRAWITEMSTRUCT&d,const std::wstring&name,const Reticle&r,const std::optional<Reticle>&extra,bool selected){
    RECT rc=d.rcItem;FillRect(d.hDC,&rc,app.dark);
    const bool hover=app.hovered==d.hwndItem,pressed=(d.itemState&ODS_SELECTED)!=0;
    const COLORREF card=pressed?RGB(50,39,75):selected?RGB(46,36,72):hover?RGB(38,37,53):Panel;
    rounded(d.hDC,rc,card,selected||pressed?Accent:hover?RGB(105,93,143):Edge,px(14));
    const int footer=px(34);
    auto extent=[](const Reticle&v){return std::max({v.length+v.gap+v.outline+v.thickness,v.ring?v.ringRadius+v.thickness+v.outline:0,v.dot?v.dotSize+v.outline:0})+std::max(std::abs(v.offsetX),std::abs(v.offsetY));};
    int dim=std::clamp(2*std::max(extent(r),extra?extent(*extra):0)+12,64,768);
    auto pixels=renderLayers(r,extra,dim,dim);const auto base=bgr24(card);for(auto&p:pixels)p=blend(p,base);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=dim;bi.bmiHeader.biHeight=-dim;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    int area=std::max(1,static_cast<int>(rc.bottom-rc.top-footer-8));int square=std::max(1,std::min(static_cast<int>(rc.right-rc.left-12),area));
    int x=(rc.left+rc.right-square)/2,y=rc.top+(area-square)/2+4;
    SetStretchBltMode(d.hDC,COLORONCOLOR);if(!pixels.empty())StretchDIBits(d.hDC,x,y,square,square,0,0,dim,dim,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
    HBRUSH line=CreateSolidBrush(Edge);RECT divider{rc.left+px(10),rc.bottom-footer,rc.right-px(10),rc.bottom-footer+1};FillRect(d.hDC,&divider,line);DeleteObject(line);
    RECT t=rc;t.top=t.bottom-footer;t.left+=px(12);t.right-=px(72);SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,Ink);
    DrawTextW(d.hDC,name.c_str(),-1,&t,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    RECT tag=rc;tag.top=tag.bottom-footer;tag.left=tag.right-px(70);tag.right-=px(12);auto old=SelectObject(d.hDC,app.smallFont);SetTextColor(d.hDC,Muted);
    DrawTextW(d.hDC,extra?L"2 LAYERS":r.ring?L"RING":(r.top||r.bottom||r.left||r.right)?L"LINE":L"DOT",-1,&tag,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);SelectObject(d.hDC,old);
}
constexpr std::array<int,4> Featured{0,1,3,6};
using boer_icons::Icon;
void drawNavIcon(HDC dc,int page,RECT r,bool active){
    Icon icon=Icon::None;switch(page){case 4:icon=Icon::Compass;break;case 1:icon=Icon::Search;break;case 5:icon=Icon::Bookmark;break;case 0:icon=Icon::PenTool;break;case 2:icon=Icon::Layers;break;case 3:icon=Icon::Keyboard;break;case 6:icon=Icon::Settings;break;case 7:icon=Icon::CircleHelp;break;}
    const int size=std::max(16,px(20));boer_icons::draw(dc,icon,r.left,static_cast<int>((r.top+r.bottom-size)/2),size,active?Accent:Muted);
}
LRESULT drawCombo(const DRAWITEMSTRUCT&d){
    RECT r=d.rcItem;auto b=CreateSolidBrush((d.itemState&ODS_SELECTED)?RGB(66,43,123):Field);FillRect(d.hDC,&r,b);DeleteObject(b);
    if(d.itemID!=static_cast<UINT>(-1)){int n=static_cast<int>(SendMessageW(d.hwndItem,CB_GETLBTEXTLEN,d.itemID,0));if(n>=0&&n<4096){std::wstring t(static_cast<std::size_t>(n)+1,L'\0');SendMessageW(d.hwndItem,CB_GETLBTEXT,d.itemID,reinterpret_cast<LPARAM>(t.data()));SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,Ink);r.left+=5;DrawTextW(d.hDC,t.c_str(),-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);}}
    if(d.itemState&ODS_FOCUS)DrawFocusRect(d.hDC,&r);return TRUE;
}
void drawLayerCard(const DRAWITEMSTRUCT&d,int index){
    RECT r=d.rcItem;FillRect(d.hDC,&r,app.dark);bool exists=index==0||extraEditing().has_value(),active=exists&&app.selectedLayer==index,hover=app.hovered==d.hwndItem;
    COLORREF background=active?RGB(54,42,85):hover?RGB(40,39,55):Panel;rounded(d.hDC,r,background,active?Accent:Edge,px(10));
    int side=std::max(12,static_cast<int>(r.bottom-r.top-px(10)));RECT icon{r.left+px(7),r.top+px(5),r.left+px(7)+side,r.top+px(5)+side};rounded(d.hDC,icon,RGB(24,24,35),Edge,px(6));
    if(exists){Reticle layer=index==0?baseEditing():*extraEditing();layer.offsetX=layer.offsetY=0;int extent=std::max({layer.top||layer.bottom||layer.left||layer.right?layer.length+layer.gap+layer.thickness+layer.outline:0,layer.ring?layer.ringRadius+layer.thickness+layer.outline:0,layer.dot?layer.dotSize+layer.outline:0,7});const int dim=std::clamp(2*extent+6,24,256);auto pixels=render(layer,dim,dim);for(auto&p:pixels)p=blend(p,0x181823);BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=dim;bi.bmiHeader.biHeight=-dim;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;SetStretchBltMode(d.hDC,COLORONCOLOR);StretchDIBits(d.hDC,icon.left+2,icon.top+2,side-4,side-4,0,0,dim,dim,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);}
    RECT title=r;title.left=icon.right+px(10);title.right-=px(8);title.top+=px(4);title.bottom=(r.top+r.bottom)/2+px(2);SetTextColor(d.hDC,exists?Ink:Muted);SetBkMode(d.hDC,TRANSPARENT);DrawTextW(d.hDC,index==0?L"Layer 1 · Base":exists?L"Layer 2 · Overlay":L"Layer 2 · Empty",-1,&title,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);RECT meta=title;meta.top=title.bottom;meta.bottom=r.bottom-px(3);auto old=SelectObject(d.hDC,app.smallFont);SetTextColor(d.hDC,active?Accent:Muted);std::wstring description=exists?(active?L"Selected  •  ":L"Edit layer  •  ")+std::to_wstring((index==0?baseEditing():*extraEditing()).opacity)+L"%":L"Add a visual layer";DrawTextW(d.hDC,description.c_str(),-1,&meta,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);SelectObject(d.hDC,old);
}
void drawIconLabel(HDC dc,RECT r,const std::wstring&title,Icon icon,COLORREF shade,int size=0){
    if(size<=0)size=std::max(13,px(17));size=std::min(size,std::max(10,static_cast<int>(r.bottom-r.top)-4));SIZE textSize{};GetTextExtentPoint32W(dc,title.c_str(),static_cast<int>(title.size()),&textSize);int gap=std::max(4,px(6));int available=r.right-r.left;
    if(icon!=Icon::None&&textSize.cx+size+gap<=available){int x=r.left+(available-textSize.cx-size-gap)/2;boer_icons::draw(dc,icon,x,(r.top+r.bottom-size)/2,size,shade);r.left=x+size+gap;r.right=r.left+textSize.cx+1;}
    std::wstring display=title;if(icon!=Icon::None&&textSize.cx+size+gap>available){if(title==L"Size")display=icon==Icon::Minus?L"Smaller":L"Larger";else if(title==L"Opacity")display=icon==Icon::Minus?L"Less":L"More";else if(title==L"1 px")display=icon==Icon::ArrowLeft?L"Left":icon==Icon::ArrowRight?L"Right":icon==Icon::ArrowUp?L"Up":L"Down";}DrawTextW(dc,display.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
}
Icon editorActionIcon(int id){switch(id){case IdUndo:return Icon::Undo2;case IdRedo:return Icon::Redo2;case IdSave:case IdSaveDesign:return Icon::Save;case IdQuit:return Icon::LogOut;case IdOnboarding:return Icon::CircleHelp;case IdLayerAdd:return Icon::Plus;case IdLayerCopy:return Icon::Copy;case IdLayerRemove:return Icon::Trash2;case IdCanvasCenter:return Icon::Crosshair;case IdAdd:return Icon::Plus;case IdRemove:return Icon::Trash2;case IdRename:case IdSavedRename:return Icon::SquarePen;case IdDuplicate:return Icon::Copy;case IdExport:case IdProfileExport:return Icon::Upload;case IdImport:case IdProfileImport:return Icon::Download;case IdSavedDelete:return Icon::Trash2;case IdGallery:case IdDiscoverBrowse:case IdHelpBrowse:return Icon::LayoutGrid;case IdHelpDesign:return Icon::PenTool;case IdHelpProfiles:return Icon::Layers;case IdHelpKeys:return Icon::Keyboard;case IdDiscoverDesign:return Icon::PenTool;case IdDiscoverSaved:return Icon::Bookmark;case IdDiscoverRandom:return Icon::Shuffle;case IdBrowseClear:case IdSavedClear:return Icon::X;case IdSavedBrowseCTA:return Icon::Search;case IdSavedCreateCTA:return Icon::Plus;case IdApplyKeys:case IdApplyPosition:return Icon::Check;case IdCenter:return Icon::Crosshair;case IdReset:return Icon::Undo2;case IdGuides:return Icon::Scan;case IdInspectShape:return Icon::LayoutGrid;case IdInspectTransform:return Icon::Move;case IdSizeDown:return Icon::Minus;case IdSizeUp:return Icon::Plus;case IdPosLeft:return Icon::ArrowLeft;case IdPosRight:return Icon::ArrowRight;case IdPosUp:return Icon::ArrowUp;case IdPosDown:return Icon::ArrowDown;case QPrev:return Icon::ChevronLeft;case QNext:return Icon::ChevronRight;case QMinus:case QOpacityDown:return Icon::Minus;case QPlus:case QOpacityUp:return Icon::Plus;case QFull:return Icon::SquarePen;case QClose:return Icon::X;default:return Icon::None;}}
LRESULT drawEditorButton(const DRAWITEMSTRUCT&d){
    int state=SaveDC(d.hDC);auto font=reinterpret_cast<HFONT>(SendMessageW(d.hwndItem,WM_GETFONT,0,0));if(font)SelectObject(d.hDC,font);
    const int id=static_cast<int>(d.CtlID);RECT r=d.rcItem;
    if(id==IdActiveDesign){
        FillRect(d.hDC,&r,app.rail);bool hover=app.hovered==d.hwndItem;
        rounded(d.hDC,r,hover?RGB(47,40,68):Panel,hover?Accent:Edge,px(10));
        int side=std::max(13,static_cast<int>(r.bottom-r.top-px(12)));RECT icon{r.left+px(6),r.top+px(6),r.left+px(6)+side,r.top+px(6)+side};rounded(d.hDC,icon,RGB(24,24,35),Edge,px(6));
        auto extent=[](const Reticle&v){return std::max({v.top||v.bottom||v.left||v.right?v.length+v.gap+v.thickness+v.outline:0,v.ring?v.ringRadius+v.thickness+v.outline:0,v.dot?v.dotSize+v.outline:0,8})+std::max(std::abs(v.offsetX),std::abs(v.offsetY));};int dim=std::clamp(2*std::max(extent(baseEditing()),extraEditing()?extent(*extraEditing()):0)+10,30,768);auto pixels=renderLayers(baseEditing(),extraEditing(),dim,dim);for(auto&p:pixels)p=blend(p,0x181823);BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=dim;bi.bmiHeader.biHeight=-dim;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;SetStretchBltMode(d.hDC,COLORONCOLOR);StretchDIBits(d.hDC,icon.left+2,icon.top+2,side-4,side-4,0,0,dim,dim,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
        RECT t{icon.right+px(6),r.top+px(6),r.right-px(3),(r.top+r.bottom)/2+px(1)};SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,Ink);auto old=SelectObject(d.hDC,app.smallFont);DrawTextW(d.hDC,L"CURRENT",-1,&t,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);t.top=t.bottom;t.bottom=r.bottom-px(3);SetTextColor(d.hDC,Accent);DrawTextW(d.hDC,L"Edit",-1,&t,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);SelectObject(d.hDC,old);
    }else if(id==IdLayerBaseCard||id==IdLayerExtraCard){drawLayerCard(d,id==IdLayerBaseCard?0:1);}
    else if((id>=IdBrowseSaveBase&&id<IdBrowseSaveBase+12)||(id>=IdSavedStarBase&&id<IdSavedStarBase+12)){
        bool disabled=(d.itemState&ODS_DISABLED)!=0,hover=app.hovered==d.hwndItem,pressed=(d.itemState&ODS_SELECTED)!=0;bool favorite=id>=IdSavedStarBase&&id<IdSavedStarBase+12&&app.savedMap[id-IdSavedStarBase]>=0&&app.saved[app.savedMap[id-IdSavedStarBase]].favorite;
        FillRect(d.hDC,&r,app.panel);rounded(d.hDC,r,disabled?RGB(34,33,48):pressed?RGB(61,43,98):hover?RGB(50,43,73):RGB(28,27,40),favorite?RGB(114,92,170):hover?Accent:RGB(53,50,68),px(8));SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,disabled?Muted:favorite?Accent:Ink);auto old=SelectObject(d.hDC,app.smallFont);auto label=textOf(d.hwndItem,50);r.left+=px(3);r.right-=px(3);Icon glyph=id>=IdSavedStarBase&&id<IdSavedStarBase+12?Icon::Star:disabled?Icon::Check:Icon::Plus;drawIconLabel(d.hDC,r,label,glyph,disabled?Muted:favorite?Accent:Ink,std::max(11,px(14)));SelectObject(d.hDC,old);
    }else if(id>=IdPresetBase&&id<IdPresetBase+12){
        int i=app.browseMap[id-IdPresetBase];if(i>=0&&i<static_cast<int>(gallery().size())){auto p=gallery()[i];drawDesignCard(d,p.name,p.style,{},sameStyle(baseEditing(),p.style)&&!extraEditing());}
    }else if(id>=IdSavedCardBase&&id<IdSavedCardBase+12){
        int i=app.savedMap[id-IdSavedCardBase];if(i>=0&&i<static_cast<int>(app.saved.size())){const auto&p=app.saved[i];drawDesignCard(d,p.name,p.style,p.extra,app.savedSelected==i);}
    }else if(id>=IdFeaturedBase&&id<IdFeaturedBase+4){
        auto p=gallery()[Featured[id-IdFeaturedBase]];drawDesignCard(d,p.name,p.style,{},false);
    }else{
        const int page=navPage(id);
        bool active=(page>=0&&page==app.page)||(id>=IdSlotBase&&id<IdSlotBase+WeaponCount&&id-IdSlotBase==app.selectedWeapon)||(id>=900&&id<900+WeaponCount&&id-900==app.selectedWeapon)||(id==IdInspectShape&&app.inspector==0)||(id==IdInspectTransform&&app.inspector==1)||(id==IdEnable&&app.enabled)||(id==IdLayerBaseCard&&app.selectedLayer==0)||(id==IdLayerExtraCard&&app.selectedLayer==1)||(id==IdGuides&&app.guides);
        bool primary=id==IdContinueSetup||id==IdSetupEnable||id==917||id==IdSave||id==IdAdd||id==IdSaveDesign||id==IdDiscoverBrowse||id==IdApplyKeys||id==IdSavedBrowseCTA||id==IdApplyPosition;
        bool disabled=(d.itemState&ODS_DISABLED)!=0,pressed=(d.itemState&ODS_SELECTED)!=0,hover=app.hovered==d.hwndItem;
        COLORREF bg=page>=0?Rail:Surface;
        if(id==IdInspectShape||id==IdInspectTransform||id==IdReset||id==IdColorChoose||id==IdOutlineChoose)bg=Panel;
        if(id==IdEnable||id==IdSave||id==IdQuit||(id>=IdSlotBase&&id<IdSlotBase+WeaponCount))bg=Header;if(id==IdOnboarding)bg=Rail;
        HBRUSH erase=CreateSolidBrush(bg);FillRect(d.hDC,&r,erase);DeleteObject(erase);
        COLORREF fill=disabled?RGB(31,31,43):pressed?RGB(49,37,80):primary?hover?RGB(117,76,201):RGB(94,64,172):active?RGB(55,40,87):hover?RGB(46,44,65):page>=0?Rail:RGB(34,34,47);
        COLORREF edge=disabled?RGB(45,44,57):active||primary?RGB(145,112,218):hover?RGB(107,94,147):page>=0?Rail:Edge;
        if(id==IdEnable&&app.enabled){fill=pressed?RGB(24,75,53):RGB(30,72,53);edge=RGB(83,170,121);}
        rounded(d.hDC,r,fill,edge,px(page>=0?12:9));
        if(page>=0&&active){HBRUSH accent=CreateSolidBrush(Accent);RECT mark{r.left+2,r.top+px(9),r.left+px(5),r.bottom-px(9)};FillRect(d.hDC,&mark,accent);DeleteObject(accent);}
        SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,disabled?RGB(123,119,144):Ink);
        auto title=textOf(d.hwndItem,100);if(id==QMinus||id==QPlus)title=L"Size";else if(id==QOpacityDown||id==QOpacityUp)title=L"Opacity";else if(id==QPrev)title=L"Prev";else if(id==QNext)title=L"Next";else if(id==QFull)title=L"Editor";else if(id==QClose)title=L"Close";else if(id==IdPosLeft||id==IdPosRight||id==IdPosUp||id==IdPosDown)title=L"1 px";r.left+=px(id>=QPrev&&id<=QClose?6:10);r.right-=px(id>=QPrev&&id<=QClose?6:10);
        if(page>=0){drawNavIcon(d.hDC,page,r,active);r.left+=px(26);}
        if(id==IdEnable){COLORREF status=app.enabled?RGB(121,231,166):Accent;int size=std::max(15,px(20));boer_icons::draw(d.hDC,app.enabled?Icon::Pause:Icon::Play,r.left,(r.top+r.bottom-size)/2,size,status);r.left+=size+std::max(6,px(8));}
        if(id==IdColorChoose||id==IdOutlineChoose||id==916){auto c=id==IdOutlineChoose?editing().outlineColor:editing().color;RECT chip{r.left+2,r.top+px(7),r.left+px(21),r.bottom-px(7)};rounded(d.hDC,chip,rgb24(c),Edge,px(5));r.left+=px(22);}
        if(page>=0||id==IdEnable)DrawTextW(d.hDC,title.c_str(),-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);else drawIconLabel(d.hDC,r,title,editorActionIcon(id),disabled?RGB(123,119,144):Ink);
    }
    if(d.itemState&ODS_FOCUS){RECT f=d.rcItem;InflateRect(&f,-2,-2);auto p=CreatePen(PS_SOLID,1,RGB(215,190,255));auto op=SelectObject(d.hDC,p),ob=SelectObject(d.hDC,GetStockObject(HOLLOW_BRUSH));RoundRect(d.hDC,f.left,f.top,f.right,f.bottom,px(8),px(8));SelectObject(d.hDC,op);SelectObject(d.hDC,ob);DeleteObject(p);}
    if(state)RestoreDC(d.hDC,state);return TRUE;
}
LRESULT sliderDraw(NMCUSTOMDRAW&d){
    if(d.dwDrawStage!=CDDS_PREPAINT)return CDRF_DODEFAULT;
    HWND h=d.hdr.hwndFrom;RECT rc{},thumb{},channel{};GetClientRect(h,&rc);SendMessageW(h,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));SendMessageW(h,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
    FillRect(d.hdc,&rc,app.panel);int cy=(thumb.top+thumb.bottom)/2,k=std::max(3,px(5)),cx=(thumb.left+thumb.right)/2;
    RECT track{channel.left,cy-px(2),channel.right,cy+px(2)+1};rounded(d.hdc,track,RGB(55,53,76),RGB(55,53,76),px(4));
    if(cx>channel.left){RECT progress{channel.left,track.top,cx,track.bottom};rounded(d.hdc,progress,RGB(146,107,233),RGB(146,107,233),px(4));}
    RECT knob{cx-k,cy-k,cx+k+1,cy+k+1};rounded(d.hdc,knob,GetFocus()==h?RGB(216,195,255):Accent,RGB(245,236,255),2*k);
    if(GetFocus()==h){InflateRect(&knob,2,2);DrawFocusRect(d.hdc,&knob);}return CDRF_SKIPDEFAULT;
}
int previewSampleOffset(int delta,int zoom){const int shifted=delta+zoom/2;return shifted>=0?shifted/zoom:-((-shifted+zoom-1)/zoom);}
LRESULT CALLBACK previewProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_ERASEBKGND)return 1;
    if(h==app.preview){
        if(msg==WM_SETCURSOR&&LOWORD(l)==HTCLIENT){SetCursor(LoadCursorW(nullptr,IDC_SIZEALL));return TRUE;}
        if(msg==WM_LBUTTONDOWN){SetFocus(h);SetCapture(h);app.dragging=true;app.dragRecorded=false;app.dragStart={GET_X_LPARAM(l),GET_Y_LPARAM(l)};app.dragOffsetX=editing().offsetX;app.dragOffsetY=editing().offsetY;return 0;}
        if(msg==WM_MOUSEMOVE&&app.dragging&&(w&MK_LBUTTON)){int z=std::max(1,app.zoom);int x=std::clamp(app.dragOffsetX+static_cast<int>(std::lround((GET_X_LPARAM(l)-app.dragStart.x)/static_cast<double>(z))),-200,200),y=std::clamp(app.dragOffsetY+static_cast<int>(std::lround((GET_Y_LPARAM(l)-app.dragStart.y)/static_cast<double>(z))),-200,200);if(x!=editing().offsetX||y!=editing().offsetY){setLayerPosition(x,y,!app.dragRecorded);app.dragRecorded=true;}return 0;}
        if(msg==WM_LBUTTONUP&&app.dragging){app.dragging=false;if(GetCapture()==h)ReleaseCapture();clearCoalesce();return 0;}
        if(msg==WM_CAPTURECHANGED){app.dragging=false;return 0;}
        if(msg==WM_MOUSEWHEEL){int change=GET_WHEEL_DELTA_WPARAM(w)>0?1:-1;app.zoom=std::clamp(app.zoom+change,1,6);SendMessageW(control(IdZoom),CB_SETCURSEL,app.zoom-1,0);app.dirty=true;InvalidateRect(h,nullptr,FALSE);return 0;}
        if(msg==WM_KEYDOWN&&(w==VK_LEFT||w==VK_RIGHT||w==VK_UP||w==VK_DOWN)){int step=(GetKeyState(VK_SHIFT)&0x8000)?5:1,x=editing().offsetX,y=editing().offsetY;if(w==VK_LEFT)x-=step;else if(w==VK_RIGHT)x+=step;else if(w==VK_UP)y-=step;else y+=step;setLayerPosition(x,y,true);return 0;}
        if(msg==WM_GETDLGCODE)return DLGC_WANTARROWS;
    }
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT rc{};GetClientRect(h,&rc);
        int W=rc.right,H=rc.bottom;
        if(W>0&&H>0&&W<=3072&&H<=3072){
            const int renderSize=768;auto src=renderLayers(baseEditing(),extraEditing(),renderSize,renderSize);std::vector<std::uint32_t> out(static_cast<std::size_t>(W)*H);
            int z=h==app.quickPreview?std::min(2,app.zoom):std::max(1,app.zoom);const int grid=std::max(12,px(24));
            for(int y=0;y<H;++y)for(int x=0;x<W;++x){
                int dx=x-W/2,dy=y-H/2;bool axis=dx==0||dy==0,major=dx%(grid*4)==0||dy%(grid*4)==0,minor=dx%grid==0||dy%grid==0;
                std::uint32_t bg=app.background==1?(axis?0xb8bcc8:minor?0xcdd0d9:0xe0e2e9):app.background==2?(axis?0x9092a0:minor?0x777b88:0x686b79):axis?0x403750:major?0x30283c:minor?0x252031:0x191722;
                int sx=previewSampleOffset(dx,z)+renderSize/2,sy=previewSampleOffset(dy,z)+renderSize/2;
                std::uint32_t p=(sx>=0&&sy>=0&&sx<renderSize&&sy<renderSize)?src[static_cast<std::size_t>(sy)*renderSize+sx]:0;
                out[static_cast<std::size_t>(y)*W+x]=blend(p,bg);
            }
            BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
            StretchDIBits(dc,0,0,W,H,0,0,W,H,out.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
            if(h==app.preview&&app.guides){const auto&r=editing();int extent=std::max({r.top||r.bottom||r.left||r.right?r.length+r.gap+r.thickness+r.outline:0,r.ring?r.ringRadius+r.thickness+r.outline:0,r.dot?r.dotSize+r.outline:0,5});int cx=W/2+r.offsetX*z,cy=H/2+r.offsetY*z,pad=std::max(px(4),extent*z+px(5));RECT box{cx-pad,cy-pad,cx+pad+1,cy+pad+1};auto pen=CreatePen(PS_DOT,1,Accent);auto op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));Rectangle(dc,box.left,box.top,box.right,box.bottom);SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);HBRUSH handle=CreateSolidBrush(Accent);int k=std::max(2,px(3));for(auto point:{POINT{box.left,box.top},POINT{box.right,box.top},POINT{box.left,box.bottom},POINT{box.right,box.bottom}}){RECT r{point.x-k,point.y-k,point.x+k,point.y+k};FillRect(dc,&r,handle);}DeleteObject(handle);}
            if(h==app.preview&&W>180&&H>100){auto old=SelectObject(dc,app.smallFont);SetTextColor(dc,Ink);SetBkMode(dc,TRANSPARENT);const auto badge=L"CANVAS  •  "+std::to_wstring(z)+L"×";RECT tag{px(12),px(12),px(154),px(39)};rounded(dc,tag,RGB(30,29,42),RGB(65,59,85),px(8));tag.left+=px(9);DrawTextW(dc,badge.c_str(),-1,&tag,DT_LEFT|DT_VCENTER|DT_SINGLELINE);RECT layers{W-px(130),px(12),W-px(12),px(39)};rounded(dc,layers,RGB(30,29,42),RGB(65,59,85),px(8));DrawTextW(dc,extraEditing()?L"2 LAYERS":L"1 LAYER",-1,&layers,DT_CENTER|DT_VCENTER|DT_SINGLELINE);SelectObject(dc,old);}
        }
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}

void syncQuick(){
    if(!app.quick)return;
    auto&r=editing();std::wstring size=r.ring?L"Ring "+std::to_wstring(r.ringRadius)+L" px":(r.top||r.bottom||r.left||r.right)?L"Arms "+std::to_wstring(r.length)+L" px":L"Dot "+std::to_wstring(r.dotSize)+L" px";std::wstring status=std::wstring(Weapons[app.selectedWeapon])+L"  •  "+size+L"  •  "+std::to_wstring(r.opacity)+L"% opacity";InvalidateRect(GetDlgItem(app.quick,QColor),nullptr,FALSE);std::wstring design=L"Custom design";if(!extraEditing()){for(const auto&p:gallery())if(sameStyle(r,p.style)){design=p.name;break;}}SetWindowTextW(GetDlgItem(app.quick,QPresetLabel),design.c_str());
    SetWindowTextW(GetDlgItem(app.quick,QInfo),status.c_str());for(int i=0;i<WeaponCount;++i)InvalidateRect(GetDlgItem(app.quick,QSlot+i),nullptr,FALSE);InvalidateRect(app.quickPreview,nullptr,FALSE);
}
LRESULT CALLBACK quickProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
    case WM_DRAWITEM:return drawEditorButton(*reinterpret_cast<DRAWITEMSTRUCT*>(l));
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
        else if(id==QMinus||id==QPlus){scaleSelected(id==QPlus?1.15:0.87);syncQuick();return 0;}
        else if(id==QOpacityDown){rememberEdit();editing().opacity-=10; }
        else if(id==QOpacityUp){rememberEdit();editing().opacity+=10; }
        else if(id==QColor){rememberEdit();constexpr std::array<std::uint32_t,7> palette{0xffffff,0x25ef83,0x62d9ff,0xffda48,0xff6679,0xc992ff,0xffa848};auto r=std::find(palette.begin(),palette.end(),editing().color);editing().color= r==palette.end()||r+1==palette.end()?palette[0]:*(r+1);}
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
    RECT frame{0,0,n(370),n(384)};AdjustWindowRectExForDpi(&frame,WS_POPUP|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW|WS_EX_TOPMOST,dpi);
    int W=frame.right-frame.left,H=frame.bottom-frame.top;
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(target,MONITOR_DEFAULTTONEAREST),&mi);
    int x=std::clamp(static_cast<int>(r.right-W-n(18)),static_cast<int>(mi.rcWork.left),static_cast<int>(std::max(mi.rcWork.left,mi.rcWork.right-W)));
    int y=std::clamp(static_cast<int>(r.top+n(50)),static_cast<int>(mi.rcWork.top),static_cast<int>(std::max(mi.rcWork.top,mi.rcWork.bottom-H)));
    app.quickTarget=target;app.selectedGame=index;app.selectedWeapon=app.games[index].active;app.selectedLayer=0;
    app.quick=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"BoerQuick",L"BOER  |  Quick editor",WS_POPUP|WS_CAPTION|WS_SYSMENU,x,y,W,H,nullptr,nullptr,app.instance,nullptr);
    if(!app.quick){app.quickTarget=nullptr;return;}darkFrame(app.quick);LOGFONTW qf{};GetObjectW(app.font,sizeof(qf),&qf);qf.lfHeight=-MulDiv(11,dpi,72);app.quickFont=CreateFontIndirectW(&qf);
    auto c=[&](const wchar_t*cls,const wchar_t*t,DWORD flags,int id,int x,int y,int w,int h){const bool btn=wcscmp(cls,L"BUTTON")==0;if(btn)flags|=BS_OWNERDRAW;HWND hWnd=CreateWindowExW(0,cls,t,WS_CHILD|WS_VISIBLE|flags,n(x),n(y),n(w),n(h),app.quick,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),app.instance,nullptr);SendMessageW(hWnd,WM_SETFONT,reinterpret_cast<WPARAM>(app.quickFont?app.quickFont:GetStockObject(DEFAULT_GUI_FONT)),TRUE);if(btn)SetWindowSubclass(hWnd,hoverSubclass,1,0);return hWnd;};
    c(L"STATIC",L"APPROVED APP  /  QUICK CONTROLS",SS_LEFT,0,14,10,342,22);
    c(L"STATIC",L"",SS_LEFT,QInfo,14,36,342,23);
    for(int i=0;i<WeaponCount;++i)c(L"BUTTON",Weapons[i],WS_TABSTOP,QSlot+i,14+i*87,65,82,32);
    app.quickPreview=c(L"BoerPreview",L"",0,0,14,106,342,122);
    c(L"BUTTON",L"Previous preset",WS_TABSTOP,QPrev,14,237,82,31);c(L"STATIC",L"",SS_CENTER|SS_CENTERIMAGE,QPresetLabel,102,237,166,31);c(L"BUTTON",L"Next preset",WS_TABSTOP,QNext,274,237,82,31);
    c(L"BUTTON",L"Decrease size",WS_TABSTOP,QMinus,14,277,82,31);c(L"BUTTON",L"Increase size",WS_TABSTOP,QPlus,101,277,82,31);
    c(L"BUTTON",L"Decrease opacity",WS_TABSTOP,QOpacityDown,188,277,82,31);c(L"BUTTON",L"Increase opacity",WS_TABSTOP,QOpacityUp,275,277,81,31);
    c(L"BUTTON",L"Color",WS_TABSTOP,QColor,14,318,111,34);c(L"BUTTON",L"Open full editor",WS_TABSTOP,QFull,130,318,111,34);c(L"BUTTON",L"Close quick editor",WS_TABSTOP,QClose,246,318,110,34);
    auto hint=shortcutText(app.keys[8])+L" or Esc to close  •  Base layer edits";c(L"STATIC",hint.c_str(),SS_CENTER,QHint,14,360,342,20);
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
    case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);int saved=SaveDC(dc);SetViewportOrgEx(dc,app.originX,app.originY,nullptr);
        RECT rail=layoutRect(0,0,183,BaseHeight),head=layoutRect(183,0,BaseWidth,100),foot=layoutRect(183,731,BaseWidth,BaseHeight);FillRect(dc,&rail,app.rail);FillRect(dc,&head,app.header);FillRect(dc,&foot,app.header);
        HBRUSH edge=CreateSolidBrush(Edge);RECT vertical=layoutRect(182,0,184,BaseHeight),top=layoutRect(183,98,BaseWidth,100),bar=layoutRect(183,730,BaseWidth,732);FillRect(dc,&vertical,edge);FillRect(dc,&top,edge);FillRect(dc,&bar,edge);DeleteObject(edge);
        RECT brand=layoutRect(18,14,171,88);int logoSize=std::max(24,px(37)),lx=brand.left,ly=(brand.top+brand.bottom-logoSize)/2;
        RECT mark{lx,ly,lx+logoSize,ly+logoSize};rounded(dc,mark,RGB(37,32,53),RGB(37,32,53),px(9));int iconSize=logoSize-std::max(4,px(7));boer_icons::draw(dc,Icon::Crosshair,lx+(logoSize-iconSize)/2,ly+(logoSize-iconSize)/2,iconSize,Accent);
        RECT title{mark.right+std::max(6,px(9)),brand.top+pxY(8),brand.right,brand.top+pxY(42)};RECT sub{title.left,title.bottom-pxY(1),brand.right,brand.bottom-pxY(7)};
        SetBkMode(dc,TRANSPARENT);auto brandOld=SelectObject(dc,app.heading);SetTextColor(dc,Ink);DrawTextW(dc,L"BOER",-1,&title,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);SelectObject(dc,app.font);SetTextColor(dc,Muted);DrawTextW(dc,L"Crosshair",-1,&sub,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);SelectObject(dc,brandOld);
        if(app.page==0){RECT props=layoutRect(744,114,1260,711);rounded(dc,props,Panel,Edge,px(14));}
        else if(app.page==4){RECT hero=layoutRect(202,153,1245,368);rounded(dc,hero,Panel,Edge,px(12));for(int i=0;i<3;++i){RECT stat=layoutRect(230+i*326,264,540+i*326,346);rounded(dc,stat,Field,Edge,px(10));}}
        else if(app.page==2||app.page==6){RECT first=layoutRect(194,156,1253,app.page==2?(app.advanced?336:278):290),second=layoutRect(194,app.page==2?(app.advanced?347:282):302,1253,app.page==2&&!app.advanced?430:567);rounded(dc,first,Panel,Edge,px(14));rounded(dc,second,Panel,Edge,px(14));}
        else if(app.page==7){for(auto card:{layoutRect(194,156,1253,316),layoutRect(194,326,1253,502),layoutRect(194,512,1253,662)})rounded(dc,card,Panel,Edge,px(12));}
        else if(app.page==3){RECT table=layoutRect(194,210,1253,651);rounded(dc,table,Panel,Edge,px(14));for(int i=0;i<9;++i){RECT row=layoutRect(204,248+i*43,1242,249+i*43);HBRUSH b=CreateSolidBrush(Edge);FillRect(dc,&row,b);DeleteObject(b);}}
        if(saved)RestoreDC(dc,saved);EndPaint(h,&ps);return 0;}
    case WM_NOTIFY:{auto*n=reinterpret_cast<NMHDR*>(l);if(n&&n->code==NM_CUSTOMDRAW&&n->idFrom>=SliderBase&&n->idFrom<SliderBase+10)return sliderDraw(*reinterpret_cast<NMCUSTOMDRAW*>(l));break;}
    case WM_MEASUREITEM:{auto*item=reinterpret_cast<MEASUREITEMSTRUCT*>(l);if(item->CtlType==ODT_COMBOBOX){item->itemHeight=px(24);return TRUE;}break;}
    case WM_DRAWITEM:{auto*d=reinterpret_cast<DRAWITEMSTRUCT*>(l);if(d->CtlType==ODT_COMBOBOX)return drawCombo(*d);return drawEditorButton(*d);}
    case WM_HSCROLL:{HWND slider=reinterpret_cast<HWND>(l);int id=GetDlgCtrlID(slider);if(!app.loading&&id>=SliderBase&&id<SliderBase+10){int value=static_cast<int>(SendMessageW(slider,TBM_GETPOS,0,0));SetDlgItemInt(app.editor,NumericBase+id-SliderBase,static_cast<UINT>(value),TRUE);readEditor(NumericBase+id-SliderBase);if(LOWORD(w)==TB_ENDTRACK)clearCoalesce();return 0;}break;}
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{HWND c=reinterpret_cast<HWND>(l);int id=GetDlgCtrlID(c);RECT rc{};GetWindowRect(c,&rc);POINT pt{rc.left,rc.top};ScreenToClient(h,&pt);int x=MulDiv(pt.x-app.originX,96,static_cast<int>(app.layoutX)),y=MulDiv(pt.y-app.originY,96,static_cast<int>(app.layoutY));COLORREF bg=Surface;HBRUSH b=app.dark;
        if(x<183){bg=Rail;b=app.rail;}else if(y<100||y>=731){bg=Header;b=app.header;}else if((app.page==0&&x>=744)||(app.page==4&&y>=153&&y<368)||(app.page==2&&(app.advanced?((y>=156&&y<336)||(y>=347&&y<567)):((y>=156&&y<278)||(y>=282&&y<430))))||(app.page==6&&((y>=156&&y<290)||(y>=302&&y<567)))||(app.page==3&&y>=210&&y<651)||(app.page==7&&((y>=156&&y<316)||(y>=326&&y<502)||(y>=512&&y<662)))){bg=Panel;b=app.panel;}
        if(app.page==4&&x>=230&&y>=264&&y<346){bg=Field;b=app.field;}
        COLORREF text=id==IdState?(app.enabled?RGB(127,230,171):Accent):id==IdHeroKicker?Muted:reinterpret_cast<HFONT>(SendMessageW(c,WM_GETFONT,0,0))==app.smallFont?Muted:Ink;
        SetTextColor(reinterpret_cast<HDC>(w),text);SetBkColor(reinterpret_cast<HDC>(w),bg);return reinterpret_cast<LRESULT>(b);}
    case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(w),Ink);SetBkColor(reinterpret_cast<HDC>(w),Field);return reinterpret_cast<LRESULT>(app.field);
    case WM_COMMAND:{
        int id=LOWORD(w),code=HIWORD(w);
        if(app.loading)break;
        if(navPage(id)>=0){if(id==IdTabKeys||id==IdSettings)app.advanced=true;showPage(navPage(id));return 0;}
        if(id==IdInspectShape||id==IdInspectTransform){showInspector(id==IdInspectTransform?1:0);return 0;}
        if(id>=IdSlotBase&&id<IdSlotBase+WeaponCount){app.selectedWeapon=id-IdSlotBase;app.games[app.selectedGame].active=app.selectedWeapon;app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();return 0;}
        if(id>=IdPresetBase&&id<IdPresetBase+12){int i=app.browseMap[id-IdPresetBase];if(i>=0){useDesign(gallery()[i].style);syncEditor();refreshOverlay();refreshGallery();setStatus(L"Preset applied. Fine-tune in Designer.");if(!app.advanced)showPage(0);}return 0;}
        if(id>=IdFeaturedBase&&id<IdFeaturedBase+4){useDesign(gallery()[Featured[id-IdFeaturedBase]].style);syncEditor();refreshOverlay();showPage(0);setStatus(L"Featured preset applied. Make it yours.");return 0;}
        if(id>=IdBrowseSaveBase&&id<IdBrowseSaveBase+12){int i=app.browseMap[id-IdBrowseSaveBase];if(i>=0){auto p=gallery()[i];storeDesign(p.name,p.style,{},true,false);}return 0;}
        if(id>=IdSavedCardBase&&id<IdSavedCardBase+12){int i=app.savedMap[id-IdSavedCardBase];if(i>=0&&i<static_cast<int>(app.saved.size())){app.savedSelected=i;const auto&d=app.saved[i];useDesign(d.style,d.extra);syncEditor();refreshOverlay();refreshGallery();setStatus(L"Saved design applied. Open Designer to refine.");if(!app.advanced)showPage(0);}return 0;}
        if(id>=IdSavedStarBase&&id<IdSavedStarBase+12){int i=app.savedMap[id-IdSavedStarBase];if(i>=0&&i<static_cast<int>(app.saved.size())){app.saved[i].favorite=!app.saved[i].favorite;app.dirty=true;setStatus(saveConfig()?L"Favorite updated.":L"Could not save favorite.");refreshGallery();}return 0;}
        if((id==IdSearch||id==IdSavedSearch)&&code==EN_CHANGE){app.savedPage=0;app.browsePage=0;refreshGallery();return 0;}
        if((id==IdCategory||id==IdSavedCategory||id==IdBrowseSort||id==IdSavedSort)&&code==CBN_SELCHANGE){app.savedPage=0;app.browsePage=0;refreshGallery();return 0;}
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
        if(id==IdZoom&&code==CBN_SELCHANGE){app.zoom=std::clamp(1+static_cast<int>(SendMessageW(control(IdZoom),CB_GETCURSEL,0,0)),1,6);app.dirty=true;InvalidateRect(app.preview,nullptr,FALSE);return 0;}
        if((id>=NumericBase&&id<NumericBase+10)||id==ColorID||id==OutlineColorID){
            if(code==EN_CHANGE){readEditor(id);return 0;}if(code==EN_KILLFOCUS){bool valid=true;if(id>=NumericBase&&id<NumericBase+10){auto v=strictInt(textOf(control(id),5));valid=v&&*v>=Minimum[id-NumericBase]&&*v<=Maximum[id-NumericBase];}else valid=parseColor(textOf(control(id),8)).has_value();readEditor(id);clearCoalesce();syncEditor();if(!valid)setStatus(L"Invalid or out-of-range entry normalized to a valid value.");return 0;}
        }
        if(id>=FlagBase&&id<FlagBase+6&&code==BN_CLICKED){readEditor(id);clearCoalesce();return 0;}
        switch(id){
            case IdAdvanced:app.advanced=!app.advanced;if(!app.advanced){app.selectedLayer=0;syncEditor();if(app.page==3||app.page==6)app.page=4;}showPage(app.page);return 0;
            case IdContinueSetup:readEditor();if(saveConfig())setStatus(L"Design saved. Now select a permitted app.");showPage(2);return 0;
            case IdSetupEnable:toggleEnabled();showPage(2);return 0;
            case IdSetupBrowse:showPage(1);return 0;
            case IdSetupCopy:if(app.selectedGame>0){
                if(MessageBoxW(app.editor,L"Replace this app's selected weapon crosshair with the matching Default designer crosshair?",L"Copy design to app",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){rememberEdit();baseEditing()=app.games[0].styles[app.selectedWeapon];extraEditing()=app.games[0].extra[app.selectedWeapon];app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();setStatus(saveConfig()?L"Crosshair copied and saved.":L"Copied, but saving failed.");}
            }return 0;
            case IdDiscoverBrowse:showPage(1);return 0;
            case IdActiveDesign:case IdBrowseEdit:case IdSavedEdit:case IdDiscoverDesign:showPage(0);return 0;
            case IdDiscoverSaved:showPage(5);return 0;
            case IdDiscoverRandom:useDesign(gallery()[static_cast<std::size_t>(GetTickCount64()%gallery().size())].style);syncEditor();refreshOverlay();showPage(0);return 0;
            case IdSaveDesign:storeDesign(L"My design",baseEditing(),extraEditing(),false,true);return 0;
            case IdBrowseClear:case IdSavedClear:app.loading=true;SetWindowTextW(control(id==IdBrowseClear?IdSearch:IdSavedSearch),L"");SendMessageW(control(id==IdBrowseClear?IdCategory:IdSavedCategory),CB_SETCURSEL,0,0);SendMessageW(control(id==IdBrowseClear?IdBrowseSort:IdSavedSort),CB_SETCURSEL,0,0);app.loading=false;app.browsePage=app.savedPage=0;refreshGallery();return 0;
            case IdSavedBrowseCTA:showPage(1);return 0;
            case IdSavedCreateCTA:showPage(0);return 0;
            case IdBrowsePrev:--app.browsePage;refreshGallery();return 0;
            case IdBrowseNext:++app.browsePage;refreshGallery();return 0;
            case IdSavedPrev:--app.savedPage;refreshGallery();return 0;
            case IdSavedNext:++app.savedPage;refreshGallery();return 0;
            case IdSavedRename:renameSaved();return 0;
            case IdSavedDelete:deleteSaved();return 0;
            case IdUndo:applyHistory(false);return 0;
            case IdRedo:applyHistory(true);return 0;
            case IdGuides:app.guides=!app.guides;app.dirty=true;syncCanvasControls();InvalidateRect(app.preview,nullptr,FALSE);return 0;
            case IdCanvasCenter:moveSelected(IdCenter);return 0;
            case IdLayerBaseCard:app.selectedLayer=0;syncEditor();return 0;
            case IdLayerExtraCard:if(extraEditing()){app.selectedLayer=1;syncEditor();}return 0;
            case IdLayerAdd:if(!extraEditing()){rememberEdit();Reticle layer{};layer.top=layer.bottom=layer.left=layer.right=false;layer.dot=true;layer.color=0xbb8cff;extraEditing()=layer;app.selectedLayer=1;app.dirty=true;syncEditor();refreshOverlay();}return 0;
            case IdLayerCopy:if(!extraEditing()){rememberEdit();extraEditing()=baseEditing();extraEditing()->color=0xbb8cff;app.selectedLayer=1;app.dirty=true;syncEditor();refreshOverlay();}return 0;
            case IdLayerRemove:if(extraEditing()){rememberEdit();extraEditing().reset();app.selectedLayer=0;app.dirty=true;syncEditor();refreshOverlay();}return 0;
            case IdApplyPosition:{auto parse=[](int field)->std::optional<int>{auto raw=textOf(control(field),5);if(raw.empty())return {};wchar_t*end=nullptr;long v=wcstol(raw.c_str(),&end,10);if(!end||end==raw.c_str()||*end||v<-200||v>200)return {};return static_cast<int>(v);};auto x=parse(IdPreciseX),y=parse(IdPreciseY);if(!x||!y){setStatus(L"Enter whole-number positions from −200 to 200 pixels.");return 0;}setLayerPosition(*x,*y,true);syncCanvasControls();setStatus(L"Exact layer position applied. Undo is available in Designer.");return 0;}
            case IdSizeDown:case IdSizeUp:scaleSelected(id==IdSizeUp?1.15:0.87);return 0;
            case IdCenter:case IdPosLeft:case IdPosRight:case IdPosUp:case IdPosDown:moveSelected(id);return 0;
            case IdAdd:chooseGame(false);showPage(2);return 0;
            case IdDuplicate:chooseGame(true);return 0;
            case IdRename:renameGame();return 0;
            case IdGallery:showPage(4);return 0;
            case IdOnboarding:showPage(7);return 0;
            case IdHelpBrowse:showPage(1);return 0;case IdHelpDesign:showPage(0);return 0;case IdHelpProfiles:showPage(2);return 0;case IdHelpKeys:showPage(3);return 0;
            case IdProfileExport:transferStyle(true,true);return 0;
            case IdProfileImport:transferStyle(false,true);return 0;
            case IdRemove:removeGame();return 0;
            case IdEnable:if(!app.enabled&&app.games.size()<=1){showPage(2);setStatus(L"Choose a permitted app to enable your crosshair.");return 0;}toggleEnabled();return 0;
            case TrayToggle:toggleEnabled();return 0;
            case IdSave:readEditor();setStatus(saveConfig()?L"Profiles saved locally.":L"Saving failed.");return 0;
            case IdReset:rememberEdit();editing()=defaults()[app.selectedWeapon];app.dirty=true;syncEditor();refreshOverlay();return 0;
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
    case WM_SIZE:if(app.editor==h&&w!=SIZE_MINIMIZED)layoutToClient(h);return 0;
    case WM_GETMINMAXINFO:{auto*info=reinterpret_cast<MINMAXINFO*>(l);MONITORINFO mi{sizeof(mi)};if(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi)){info->ptMinTrackSize.x=std::min<LONG>(850,mi.rcWork.right-mi.rcWork.left);info->ptMinTrackSize.y=std::min<LONG>(620,mi.rcWork.bottom-mi.rcWork.top);}else{info->ptMinTrackSize.x=850;info->ptMinTrackSize.y=620;}return 0;}
    case WM_DISPLAYCHANGE:if(app.editor==h)layoutToClient(h);refreshOverlay();return 0;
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
    app.dark=CreateSolidBrush(Surface);app.field=CreateSolidBrush(Field);app.panel=CreateSolidBrush(Panel);app.rail=CreateSolidBrush(Rail);app.header=CreateSolidBrush(Header);
    WNDCLASSW wc{};wc.hInstance=i;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=app.dark;wc.lpfnWndProc=editorProc;wc.lpszClassName=L"BoerCrosshairEditor";wc.hIcon=LoadIconW(i,MAKEINTRESOURCEW(102));if(!wc.hIcon)wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if(!RegisterClassW(&wc))return false;
    wc.lpfnWndProc=previewProc;wc.lpszClassName=L"BoerPreview";if(!RegisterClassW(&wc))return false;
    wc.lpfnWndProc=quickProc;wc.lpszClassName=L"BoerQuick";if(!RegisterClassW(&wc))return false;
    wc.lpfnWndProc=overlayProc;wc.lpszClassName=L"BoerCrosshairOverlay";wc.hbrBackground=nullptr;if(!RegisterClassW(&wc))return false;
    RECT rc{0,0,BaseWidth,BaseHeight};AdjustWindowRectEx(&rc,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,FALSE,0);
    app.editor=CreateWindowExW(0,L"BoerCrosshairEditor",EditorTitle,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,rc.right-rc.left,rc.bottom-rc.top,nullptr,nullptr,i,nullptr);
    if(!app.editor)return false;
    darkFrame(app.editor);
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
    ShowWindow(app.editor,SW_SHOW);UpdateWindow(app.editor);
    return true;
}
int quickFixture(HINSTANCE instance){
    HWND h=CreateWindowExW(0,L"STATIC",L"BOER synthetic permitted fixture",WS_OVERLAPPEDWINDOW|WS_VISIBLE,40,40,850,560,nullptr,nullptr,instance,nullptr);if(!h)return 42;ShowWindow(h,SW_SHOW);SetForegroundWindow(h);MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return 0;
}
int functionalSelfTest(const wchar_t* reportFile){
 wchar_t temp[MAX_PATH]{};GetTempPathW(MAX_PATH,temp);auto dir=std::filesystem::path(temp)/(L"boer-functional-"+std::to_wstring(GetCurrentProcessId()));std::error_code ec;std::filesystem::create_directories(dir,ec);if(ec)return 123;
 std::string report="Native Windows functional/import/persistence matrix\n",caseLog;int cases=0,failures=0;auto check=[&](bool ok,const std::string& name){++cases;caseLog+=std::to_string(cases)+"\t"+(ok?"PASS":"FAIL")+"\t"+name+"\n";if(!ok){++failures;if(failures<=30)report+="FAIL "+name+"\n";}};auto narrow=[](const wchar_t* p){return p?std::string(p,p+wcslen(p)):std::string("(missing)");};
 auto flush=[](const std::filesystem::path&p){WritePrivateProfileStringW(nullptr,nullptr,nullptr,p.c_str());};auto result=[&](const char* name,int n){report+=std::string(name)+": "+std::to_string(cases-n)+" cases\n";};
 app.config=dir/L"settings.ini";app.games={Game{L"",L"Default designer",defaults(),0},Game{L"C:\\QA\\PermittedFixture.exe",L"QA Fixture",defaults(),3}};app.selectedGame=1;app.selectedWeapon=3;app.background=2;app.zoom=6;app.guides=false;app.enabled=true;
 for(int g=0;g<2;++g)for(int w=0;w<WeaponCount;++w){auto&r=app.games[g].styles[w];r.color=0x123456+0x010203*(g*4+w);r.offsetX=-37+9*w;r.offsetY=25-7*w;r.opacity=75+w*5;Reticle e=r;e.angle=30+w*25;e.ring=true;e.dot=true;e.length=5+w;e.color=0xabcdef;app.games[g].extra[w]=clamp(e);}
 app.saved={{L"QA favorite",app.games[1].styles[1],app.games[1].extra[1],true},{L"QA plain",app.games[0].styles[0],{},false}};auto original=app.games;auto originalSaved=app.saved;auto originalKeys=app.keys;
 int start=cases;check(saveConfig(),"atomic settings save");flush(app.config);loadConfig();check(app.games.size()==2&&app.selectedGame==1&&app.selectedWeapon==3&&!app.enabled,"restart paused and restores selected profile/slot");check(app.background==2&&app.zoom==6&&!app.guides&&app.keys==originalKeys,"preferences and shortcuts restore");
 for(int g=0;g<2;++g)for(int w=0;w<WeaponCount;++w)check(app.games.size()==2&&sameStyle(app.games[g].styles[w],original[g].styles[w])&&sameExtra(app.games[g].extra[w],original[g].extra[w]),"settings profile "+std::to_string(g)+" slot "+std::to_string(w));for(int i=0;i<2;++i)check(app.saved.size()==2&&app.saved[i].name==originalSaved[i].name&&app.saved[i].favorite==originalSaved[i].favorite&&sameStyle(app.saved[i].style,originalSaved[i].style)&&sameExtra(app.saved[i].extra,originalSaved[i].extra),"saved design "+std::to_string(i));result("Persistence round-trip",start);
 auto baseline=dir/L"valid.ini",bad=dir/L"invalid.ini";
 start=cases;check(exportStyles(baseline,true),"full profile export");auto imported=loadStyles(baseline,true);for(int w=0;w<WeaponCount;++w)check(imported&&sameStyle((*imported)[w],original[1].styles[w])&&sameExtra(imported->extras[w],original[1].extra[w]),"full profile round-trip slot "+std::to_string(w));
 auto one=dir/L"one.ini";for(int w=0;w<WeaponCount;++w){app.selectedWeapon=w;check(exportStyles(one,false),"single slot export "+std::to_string(w));auto imported=loadStyles(one,false);check(imported&&sameStyle((*imported)[w],original[1].styles[w])&&sameExtra(imported->extras[w],original[1].extra[w]),"single slot round-trip "+std::to_string(w));}app.selectedWeapon=3;result("Import/export valid paths",start);
 auto mutation=[&](const std::wstring&section,const std::wstring&key,const wchar_t* value,const std::string& label){flush(bad);bool copied=CopyFileW(baseline.c_str(),bad.c_str(),FALSE)!=FALSE;flush(bad);bool wrote=copied&&WritePrivateProfileStringW(section.c_str(),key.c_str(),value,bad.c_str())!=FALSE;flush(bad);bool accepted=loadStyles(bad,true).has_value();bool unchanged=true;for(int w=0;w<WeaponCount;++w)unchanged=unchanged&&sameStyle(app.games[1].styles[w],original[1].styles[w])&&sameExtra(app.games[1].extra[w],original[1].extra[w]);check(wrote&&!accepted&&unchanged,label);};
 start=cases;for(int w=0;w<WeaponCount;++w)for(int layer=0;layer<2;++layer){auto section=styleFileSection(w);if(layer)section=extraSection(section);for(std::size_t k=0;k<Members.size();++k){auto low=std::to_wstring(Minimum[k]-1),high=std::to_wstring(Maximum[k]+1);const std::array<const wchar_t*,5> values{low.c_str(),high.c_str(),L"12oops",L"99999999999999999",nullptr};for(std::size_t v=0;v<values.size();++v)mutation(section,Fields[k],values[v],"numeric slot "+std::to_string(w)+" layer "+std::to_string(layer)+" field "+std::to_string(k)+" invalid "+std::to_string(v));}}result("Malformed numeric imports",start);
 start=cases;for(int w=0;w<WeaponCount;++w)for(int layer=0;layer<2;++layer){auto section=styleFileSection(w);if(layer)section=extraSection(section);for(std::size_t k=0;k<FlagMembers.size();++k){const std::array<const wchar_t*,4> values{L"2",L"-1",L"true",nullptr};for(std::size_t v=0;v<values.size();++v)mutation(section,Flags[k],values[v],"flag slot "+std::to_string(w)+" layer "+std::to_string(layer)+" field "+std::to_string(k)+" invalid "+std::to_string(v));}}result("Malformed component flags",start);
 start=cases;for(int w=0;w<WeaponCount;++w)for(int layer=0;layer<2;++layer){auto section=styleFileSection(w);if(layer)section=extraSection(section);for(auto key:{L"Color",L"OutlineColor"})for(auto value:{L"#GGGGGG",L"#12",L"0x123456",static_cast<const wchar_t*>(nullptr)})mutation(section,key,value,"malformed color slot "+std::to_string(w)+" layer "+std::to_string(layer)+" "+narrow(key)+" = "+narrow(value));}result("Malformed color imports",start);
 start=cases;for(int w=0;w<WeaponCount;++w)for(auto value:{L"2",L"true",static_cast<const wchar_t*>(nullptr)})mutation(styleFileSection(w),L"ExtraLayer",value,"invalid layer marker slot "+std::to_string(w)+" value "+narrow(value));for(auto value:{L"0",L"3",L"garbage",static_cast<const wchar_t*>(nullptr)})mutation(L"BOER",L"Version",value,"unsupported file version "+narrow(value));for(auto value:{L"Reticle",L"Invalid",static_cast<const wchar_t*>(nullptr)})mutation(L"BOER",L"Kind",value,"wrong profile kind "+narrow(value));result("Version/kind/layer validation",start);
 start=cases;flush(bad);check(CopyFileW(baseline.c_str(),bad.c_str(),FALSE)!=FALSE,"legacy fixture copy");flush(bad);iniWrite(bad,L"BOER",L"Version",1);for(int w=0;w<WeaponCount;++w)WritePrivateProfileStringW(styleFileSection(w).c_str(),L"ExtraLayer",nullptr,bad.c_str());flush(bad);auto legacy=loadStyles(bad,true);for(int w=0;w<WeaponCount;++w)check(legacy&&sameStyle((*legacy)[w],original[1].styles[w])&&!legacy->extras[w],"legacy version 1 slot "+std::to_string(w));
 check(!loadStyles(dir/L"missing.ini",true),"missing import fails cleanly");auto empty=dir/L"empty.ini";HANDLE f=CreateFileW(empty.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);check(!loadStyles(empty,true),"empty import fails cleanly");auto large=dir/L"large.ini";f=CreateFileW(large.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);bool made=false;if(f!=INVALID_HANDLE_VALUE){LARGE_INTEGER at{};at.QuadPart=65537;made=SetFilePointerEx(f,at,nullptr,FILE_BEGIN)&&SetEndOfFile(f);CloseHandle(f);}check(made&&!validImportSize(large)&&!loadStyles(large,true),"oversized import rejected");result("Legacy and file errors",start);
 start=cases;iniWrite(app.config,L"General",L"Profiles",999);iniWrite(app.config,L"Profile2",L"Path",L"C:\\QA\\Fortnite\\Fixture.exe");iniWrite(app.config,L"Profile3",L"Path",L"c:\\qa\\permittedfixture.exe");iniWrite(app.config,L"General",L"DefaultWeapon",999);iniWrite(app.config,L"General",L"PreviewZoom",999);iniWrite(app.config,L"General",L"PreviewBackground",-99);iniWrite(app.config,weaponSection(0,0),L"Arm length",999);flush(app.config);loadConfig();check(app.games.size()==2&&!app.enabled,"corrupt count/blocked path/duplicate cannot grant overlay authority");check(app.games[0].active==WeaponCount-1&&app.zoom==6&&app.background==0&&app.games[0].styles[0].length==Maximum[0],"corrupt settings clamp safely");auto notDir=dir/L"not-directory";f=CreateFileW(notDir.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);auto savedConfig=app.config;app.config=notDir/L"settings.ini";check(!saveConfig(),"inaccessible settings destination fails without exception");app.config=savedConfig;check(!exportStyles(notDir/L"export.ini",true),"inaccessible export fails without exception");check(!exportStyles(dir,true)&&std::filesystem::is_directory(dir),"directory export cannot replace directory");check(std::filesystem::exists(app.config)&&validImportSize(baseline)&&loadStyles(baseline,true).has_value(),"previous valid files remain intact");result("Corrupt settings and atomic write failures",start);
 report+="TOTAL functional file/persistence cases: "+std::to_string(cases)+"; "+std::to_string(cases-failures)+" passed; "+std::to_string(failures)+" failed\n";HANDLE out=CreateFileW(reportFile,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);DWORD written=0;bool ok=out!=INVALID_HANDLE_VALUE&&WriteFile(out,report.data(),static_cast<DWORD>(report.size()),&written,nullptr)!=FALSE;if(out!=INVALID_HANDLE_VALUE)CloseHandle(out);auto detailPath=std::wstring(reportFile)+L".cases.txt";HANDLE detail=CreateFileW(detailPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);DWORD detailCount=0;bool detailed=detail!=INVALID_HANDLE_VALUE&&WriteFile(detail,caseLog.data(),static_cast<DWORD>(caseLog.size()),&detailCount,nullptr)!=FALSE;if(detail!=INVALID_HANDLE_VALUE)CloseHandle(detail);std::filesystem::remove_all(dir,ec);return !ok||written!=report.size()||!detailed||detailCount!=caseLog.size()||failures?124:0;
}
int layoutSelfTest(const wchar_t* reportFile){
    wchar_t temp[MAX_PATH]{};GetTempPathW(MAX_PATH,temp);app.config=std::filesystem::path(temp)/(L"boer-layout-"+std::to_wstring(GetCurrentProcessId())+L".ini");
    if(!init(GetModuleHandleW(nullptr),true))return 120;
    ShowWindow(app.editor,SW_SHOW);UpdateWindow(app.editor);std::string report="Native Windows layout / preview centering matrix\n",caseLog;
    int cases=0,failures=0;auto check=[&](bool ok,const std::string& name){++cases;caseLog+=std::to_string(cases)+"\t"+(ok?"PASS":"FAIL")+"\t"+name+"\n";if(!ok){++failures;if(failures<=30)report+="FAIL "+name+"\n";}};
    for(int z=1;z<=6;++z)for(int source=-24;source<=24;++source){const int l=source*z-z/2,r=l+z-1;bool ok=previewSampleOffset(l-1,z)==source-1&&previewSampleOffset(l,z)==source&&previewSampleOffset(r,z)==source&&previewSampleOffset(r+1,z)==source+1;double center=(l+r)/2.0;check(ok&&std::abs(center-source*z)<=0.5,"preview zoom "+std::to_string(z)+" source "+std::to_string(source));}
    const std::array<std::pair<int,int>,7> sizes{{{850,620},{900,650},{950,680},{1000,710},{1024,740},{1200,800},{1400,900}}};
    std::vector<std::pair<int,int>> actualSizes;
    RECT original{};GetWindowRect(app.editor,&original);
    for(auto [width,height]:sizes){SetWindowPos(app.editor,nullptr,original.left,original.top,width,height,SWP_NOZORDER|SWP_NOACTIVATE);RECT client{};GetClientRect(app.editor,&client);std::pair<int,int> actual{client.right,client.bottom};if(std::find(actualSizes.begin(),actualSizes.end(),actual)!=actualSizes.end())continue;actualSizes.push_back(actual);int before=cases;
        for(int mode=0;mode<2;++mode)for(int page=0;page<=7;++page)for(int inspector=0;inspector<(page==0&&mode==1?2:1);++inspector){
            app.advanced=mode==1;app.inspector=inspector;showPage(page);UpdateWindow(app.editor);
            for(std::size_t i=0;i<app.layoutControls.size();++i){HWND c=app.layoutControls[i];if(!IsWindowVisible(c))continue;int lp=app.layoutPages[i],li=app.layoutInspect[i];if(lp<0&&(page!=0||inspector!=0))continue;if(page==0&&inspector==1&&li<0)continue;
                const auto&b=app.layoutBounds[i];RECT rc{};GetWindowRect(c,&rc);MapWindowPoints(nullptr,app.editor,reinterpret_cast<POINT*>(&rc),2);
                int left=app.originX+pxX(b[0]),top=app.originY+pxY(b[1]),right=app.originX+pxX(b[0]+b[2]);wchar_t cls[64]{};GetClassNameW(c,cls,64);bool combo=wcscmp(cls,WC_COMBOBOXW)==0;int bottom=app.originY+pxY(b[1]+b[3]);
                bool in=rc.left>=0&&rc.top>=0&&rc.right<=client.right+1&&rc.bottom<=client.bottom+1&&rc.right>rc.left&&rc.bottom>rc.top;
                bool aligned=std::abs(rc.left-left)<=1&&std::abs(rc.top-top)<=1&&std::abs(rc.right-right)<=1&&(combo||std::abs(rc.bottom-bottom)<=1);
                check(in&&aligned,"window "+std::to_string(actual.first)+"x"+std::to_string(actual.second)+" page "+std::to_string(page)+" inspector "+std::to_string(inspector)+" control "+std::to_string(GetDlgCtrlID(c))+" actual("+std::to_string(rc.left)+","+std::to_string(rc.top)+","+std::to_string(rc.right)+","+std::to_string(rc.bottom)+") expected("+std::to_string(left)+","+std::to_string(top)+","+std::to_string(right)+","+std::to_string(bottom)+")");
                int cid=GetDlgCtrlID(c);if(cid>=IdHelpHeading1&&cid<=IdHelpHeading3){HDC dc=GetDC(c);TEXTMETRICW m{};SIZE measured{};auto text=textOf(c,100);bool fit=false;if(dc){auto font=reinterpret_cast<HFONT>(SendMessageW(c,WM_GETFONT,0,0));auto old=SelectObject(dc,font);fit=GetTextMetricsW(dc,&m)&&GetTextExtentPoint32W(dc,text.c_str(),static_cast<int>(text.size()),&measured)&&rc.bottom-rc.top>=m.tmHeight+2&&rc.right-rc.left>=measured.cx+2;SelectObject(dc,old);ReleaseDC(c,dc);}check(fit,"native heading text fit "+std::to_string(actual.first)+"x"+std::to_string(actual.second)+" id "+std::to_string(cid));}
            }
        }
        report+="Client "+std::to_string(actual.first)+" x "+std::to_string(actual.second)+": "+std::to_string(cases-before)+" distinct visible-control placement/text-fit cases\n";
    }
    report+="Preview pixel centering: 294 distinct source/zoom tuples\n";
    report+="TOTAL native placement and centering cases: "+std::to_string(cases)+"; "+std::to_string(cases-failures)+" passed; "+std::to_string(failures)+" failed\n";
    HANDLE out=CreateFileW(reportFile,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(out==INVALID_HANDLE_VALUE)return 121;DWORD written=0;bool ok=WriteFile(out,report.data(),static_cast<DWORD>(report.size()),&written,nullptr)!=FALSE;CloseHandle(out);auto detailPath=std::wstring(reportFile)+L".cases.txt";HANDLE detail=CreateFileW(detailPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);DWORD detailCount=0;bool detailed=detail!=INVALID_HANDLE_VALUE&&WriteFile(detail,caseLog.data(),static_cast<DWORD>(caseLog.size()),&detailCount,nullptr)!=FALSE;if(detail!=INVALID_HANDLE_VALUE)CloseHandle(detail);DestroyWindow(app.editor);std::error_code ec;std::filesystem::remove(app.config,ec);return !ok||written!=report.size()||!detailed||detailCount!=caseLog.size()||failures||actualSizes.size()<3?122:0;
}
int selfTest(bool showQuick=false){
    wchar_t temp[MAX_PATH]{};GetTempPathW(MAX_PATH,temp);
    app.config=std::filesystem::path(temp)/(L"boer-crosshair-test-"+std::to_wstring(GetCurrentProcessId())+L".ini");
    std::error_code ec;std::filesystem::remove(app.config,ec);
    if(!init(GetModuleHandleW(nullptr),true))return 11;
    if(!boer_icons::verify())return 113;
    if(!control(NumericSpinBase)||!control(FlagBase+4)||!control(IdGame))return 116;
    if(textOf(control(IdAdd))!=L"Add permitted application"||editorActionIcon(IdProfileExport)!=Icon::Upload||editorActionIcon(IdApplyKeys)!=Icon::Check)return 118;
    if(editorActionIcon(IdPosLeft)!=Icon::ArrowLeft||textOf(control(IdPosLeft))!=L"Move left one pixel"||editorActionIcon(IdPosDown)!=Icon::ArrowDown)return 119;
    if(editorActionIcon(IdUndo)!=Icon::Undo2||editorActionIcon(IdRedo)!=Icon::Redo2||editorActionIcon(IdSave)!=Icon::Save||textOf(control(IdUndo)).find(L"↶")!=std::wstring::npos)return 115;
    if(!FindResourceW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(103),RT_RCDATA))return 114;
    if(app.keys[8]!=MAKEWORD('E',HOTKEYF_CONTROL))return 55;
    if(textOf(app.editor)!=EditorTitle)return 56;
    const LONG_PTR ex=GetWindowLongPtrW(app.overlay,GWL_EXSTYLE);
    if((ex&(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE))!=(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE))return 12;
    if(SendMessageW(app.overlay,WM_NCHITTEST,0,0)!=HTTRANSPARENT||SendMessageW(app.overlay,WM_MOUSEACTIVATE,0,0)!=MA_NOACTIVATE)return 13;
    if(gallery().size()!=24)return 67;
    if(!control(IdActiveDesign)||!control(IdBrowseEdit)||!control(IdSavedEdit))return 97;
    ShowWindow(app.editor,SW_SHOW);UpdateWindow(app.editor);
    if(app.page!=4||app.advanced||IsWindowVisible(control(IdTabKeys))||IsWindowVisible(control(IdSlotBase)))return 130;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdFeaturedBase,BN_CLICKED),0);
    if(app.page!=0||!IsWindowVisible(control(IdContinueSetup))||!IsWindowVisible(control(NumericBase))||IsWindowVisible(control(IdLayerAdd))||IsWindowVisible(control(IdInspectTransform))||!IsWindowVisible(control(NumericBase+3))||!IsWindowVisible(control(NumericBase+4)))return 131;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdContinueSetup,BN_CLICKED),0);
    if(app.page!=2||!IsWindowVisible(control(IdAdd))||!IsWindowVisible(control(IdSetupEnable))||IsWindowEnabled(control(IdSetupEnable))||IsWindowVisible(control(IdProfileImport)))return 132;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdAdvanced,BN_CLICKED),0);
    if(!app.advanced||!IsWindowVisible(control(IdTabKeys))||!IsWindowVisible(control(IdProfileImport))||IsWindowVisible(control(IdSetupEnable)))return 133;
    app.games[0].styles=defaults();app.games[0].extra={};app.selectedWeapon=0;app.selectedLayer=0;syncEditor();
    app.advanced=false;showPage(4);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdOnboarding,BN_CLICKED),0);if(app.page!=7||!control(IdHelpBrowse))return 127;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdHelpBrowse,BN_CLICKED),0);if(app.page!=1)return 128;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdGallery,BN_CLICKED),0);if(app.page!=4)return 129;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdActiveDesign,BN_CLICKED),0);if(app.page!=0)return 98;
    if(shortcutText(DefaultKeys[8])!=L"Ctrl + E")return 73;
    if(!control(IdGame)||!control(IdWeapon)||!control(IdEnable)||!control(IdSave)||!control(IdGallery)||!control(IdRename)||!control(IdDuplicate)||!control(IdProfileImport))return 14;
    RenameState ns{L"Test profile"};HWND rename=CreateDialogParamW(app.instance,MAKEINTRESOURCEW(100),app.editor,renameProc,reinterpret_cast<LPARAM>(&ns));
    if(!rename||textOf(GetDlgItem(rename,1001))!=L"Test profile")return 24;DestroyWindow(rename);
    GalleryState gs{};HWND galleryWindow=CreateDialogParamW(app.instance,MAKEINTRESOURCEW(101),app.editor,galleryProc,reinterpret_cast<LPARAM>(&gs));
    if(!galleryWindow||!GetDlgItem(galleryWindow,1111))return 25;
    SendMessageW(galleryWindow,WM_COMMAND,MAKEWPARAM(1107,BN_CLICKED),0);if(gs.selected!=7)return 26;DestroyWindow(galleryWindow);
    ShowWindow(app.editor,SW_SHOW);UpdateWindow(app.editor);
    if((GetWindowLongPtrW(app.editor,GWL_STYLE)&WS_THICKFRAME)==0)return 69;MINMAXINFO track{};SendMessageW(app.editor,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&track));if(track.ptMinTrackSize.x<700||track.ptMinTrackSize.y<480)return 112;
    RECT originalWindow{};GetWindowRect(app.editor,&originalWindow);SetWindowPos(app.editor,nullptr,originalWindow.left,originalWindow.top,850,620,SWP_NOZORDER|SWP_NOACTIVATE);
    RECT currentClient{},navRect{};GetClientRect(app.editor,&currentClient);GetWindowRect(control(IdDiscover),&navRect);MapWindowPoints(nullptr,app.editor,reinterpret_cast<POINT*>(&navRect),2);
    if(navRect.left<0||navRect.right>currentClient.right||navRect.bottom>currentClient.bottom)return 70;
    if(app.layoutX==app.layoutY||app.originY>10)return 82;
    SetWindowPos(app.editor,nullptr,originalWindow.left,originalWindow.top,originalWindow.right-originalWindow.left,originalWindow.bottom-originalWindow.top,SWP_NOZORDER|SWP_NOACTIVATE);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdTabDesign,BN_CLICKED),0);SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdInspectTransform,BN_CLICKED),0);
    if(!IsWindowVisible(control(NumericBase+8))||IsWindowVisible(control(NumericBase)))return 71;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdInspectShape,BN_CLICKED),0);
    if(!IsWindowVisible(control(NumericBase))||IsWindowVisible(control(NumericBase+8)))return 72;

    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSaved,BN_CLICKED),0);if(!IsWindowVisible(control(IdSavedBrowseCTA))||!IsWindowVisible(control(IdSavedCreateCTA)))return 83;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSavedBrowseCTA,BN_CLICKED),0);if(app.page!=1||!IsWindowVisible(control(IdPresetBase))||IsWindowVisible(control(NumericBase)))return 36;
    SetFocus(control(IdPresetBase));SendMessageW(control(IdPresetBase),WM_KEYDOWN,VK_RIGHT,0);if(GetFocus()!=control(IdPresetBase+1))return 99;SendMessageW(control(IdPresetBase+1),WM_KEYDOWN,VK_DOWN,0);if(GetFocus()!=control(IdPresetBase+5))return 100;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdPresetBase+3,BN_CLICKED),0);if(!sameStyle(editing(),gallery()[3].style))return 37;
    SetWindowTextW(control(IdSearch),L"no match for this query");refreshGallery();if(app.browseMap[0]!=-1||!IsWindowVisible(control(IdBrowseClear)))return 84;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseClear,BN_CLICKED),0);if(app.browseMap[0]!=0)return 85;
    SetWindowTextW(control(IdSearch),L"Ice T");refreshGallery();if(app.browseMap[0]!=3||app.browseMap[1]!=-1)return 57;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseSaveBase,BN_CLICKED),0);if(app.saved.size()!=1||app.saved[0].name!=L"Ice T"||!app.saved[0].favorite)return 58;if(IsWindowEnabled(control(IdBrowseSaveBase))||textOf(control(IdBrowseSaveBase))!=L"Saved")return 104;
    RECT cardRc{},actionRc{};GetWindowRect(control(IdPresetBase),&cardRc);GetWindowRect(control(IdBrowseSaveBase),&actionRc);if(actionRc.left<=cardRc.left||actionRc.right>=cardRc.right||actionRc.bottom>=cardRc.bottom||actionRc.top<=cardRc.top)return 105;
    SetWindowTextW(control(IdSearch),L"");refreshGallery();SendMessageW(control(IdBrowseSort),CB_SETCURSEL,1,0);SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseSort,CBN_SELCHANGE),0);if(std::wstring(gallery()[app.browseMap[0]].name)!=L"Amber circle")return 74;SendMessageW(control(IdBrowseSort),CB_SETCURSEL,0,0);SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseSort,CBN_SELCHANGE),0);SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowseNext,BN_CLICKED),0);if(app.browseMap[0]!=12)return 68;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdBrowsePrev,BN_CLICKED),0);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSaved,BN_CLICKED),0);if(app.page!=5||app.savedMap[0]!=0)return 59;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSavedCardBase,BN_CLICKED),0);if(!sameStyle(baseEditing(),app.saved[0].style))return 60;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSavedStarBase,BN_CLICKED),0);if(app.saved[0].favorite||textOf(control(IdSavedStarBase))!=L"Favorite")return 61;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdTabDesign,BN_CLICKED),0);SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdLayerAdd,BN_CLICKED),0);if(!extraEditing()||app.selectedLayer!=1)return 62;
    SetDlgItemInt(app.editor,NumericBase,34,TRUE);readEditor();if(extraEditing()->length!=34||baseEditing().length==34)return 63;
    const auto beforeDrag=baseEditing();app.zoom=3;SendMessageW(app.preview,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(100,100));SendMessageW(app.preview,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(130,115));SendMessageW(app.preview,WM_LBUTTONUP,0,MAKELPARAM(130,115));
    if(!extraEditing()||extraEditing()->offsetX!=10||extraEditing()->offsetY!=5||!sameStyle(beforeDrag,baseEditing()))return 75;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdUndo,BN_CLICKED),0);if(!extraEditing()||extraEditing()->offsetX!=0||extraEditing()->offsetY!=0)return 76;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdRedo,BN_CLICKED),0);if(extraEditing()->offsetX!=10||extraEditing()->offsetY!=5)return 77;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdUndo,BN_CLICKED),0);if(extraEditing()->offsetX!=0)return 78;
    SendMessageW(app.preview,WM_KEYDOWN,VK_RIGHT,0);if(extraEditing()->offsetX!=1)return 79;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdUndo,BN_CLICKED),0);if(extraEditing()->offsetX!=0)return 80;
    bool originalGuides=app.guides;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdGuides,BN_CLICKED),0);if(app.guides==originalGuides)return 81;SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdGuides,BN_CLICKED),0);
    
    showPage(6);SetWindowTextW(control(IdPreciseX),L"-125");SetWindowTextW(control(IdPreciseY),L"76");SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdApplyPosition,BN_CLICKED),0);if(editing().offsetX!=-125||editing().offsetY!=76)return 101;SetWindowTextW(control(IdPreciseX),L"201");SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdApplyPosition,BN_CLICKED),0);if(editing().offsetX!=-125||editing().offsetY!=76)return 102;applyHistory(false);if(editing().offsetX!=0||editing().offsetY!=0)return 103;showPage(0);
    app.saved.push_back({L"Layer test",baseEditing(),extraEditing(),true});if(!saveConfig())return 64;
    loadConfig();if(app.saved.size()!=2||!app.saved[1].extra||app.saved[1].extra->length!=34||!extraEditing()||extraEditing()->length!=34)return 65;
    syncEditor();SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdLayerRemove,BN_CLICKED),0);if(extraEditing())return 66;
    
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSlotBase+2,BN_CLICKED),0);if(app.selectedWeapon!=2)return 38;
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdSlotBase,BN_CLICKED),0);
    SendMessageW(app.editor,WM_COMMAND,MAKEWPARAM(IdTabDesign,BN_CLICKED),0);
    SendMessageW(control(SliderBase),TBM_SETPOS,TRUE,37);SendMessageW(app.editor,WM_HSCROLL,MAKEWPARAM(TB_THUMBPOSITION,0),reinterpret_cast<LPARAM>(control(SliderBase)));if(editing().length!=37)return 39;
    SetDlgItemInt(app.editor,NumericBase,37,TRUE);readEditor();if(editing().length!=37)return 15;
    SetWindowTextW(control(ColorID),L"#12ABEF");readEditor();if(editing().color!=0x12abef)return 16;
    const auto validKeys=app.keys;SendMessageW(control(HotkeyBase+1),HKM_SETHOTKEY,validKeys[0],0);applyKeys();if(app.keys!=validKeys||textOf(control(IdStatus)).find(L"same key combination")==std::wstring::npos)return 125;SendMessageW(control(HotkeyBase+1),HKM_SETHOTKEY,validKeys[1],0);SendMessageW(control(HotkeyBase),HKM_SETHOTKEY,MAKEWORD(VK_F6,0),0);applyKeys();if(app.keys!=validKeys||textOf(control(IdStatus)).find(L"modifiers")==std::wstring::npos)return 126;SendMessageW(control(HotkeyBase),HKM_SETHOTKEY,validKeys[0],0);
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
    if(!app.quickRegistered)return 106;SendMessageW(app.editor,WM_HOTKEY,HotkeyBase+8,MAKELPARAM(MOD_CONTROL,'E'));if(!app.quick||app.quickTarget!=fixture)return 49;if(textOf(GetDlgItem(app.quick,QPlus))!=L"Increase size"||textOf(GetDlgItem(app.quick,QOpacityDown))!=L"Decrease opacity"||editorActionIcon(QClose)!=Icon::X)return 117;
    SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QSlot+2,BN_CLICKED),0);if(app.selectedWeapon!=2)return 50;
    SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QNext,BN_CLICKED),0);if(!sameStyle(editing(),gallery()[app.quickPreset].style))return 51;
    const int beforeScale=editing().ringRadius;SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QPlus,BN_CLICKED),0);if(editing().ringRadius<=beforeScale)return 107;const auto colorBefore=editing().color;SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QColor,BN_CLICKED),0);if(editing().color==colorBefore)return 109;const auto nextColor=editing().color;SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QColor,BN_CLICKED),0);if(editing().color==nextColor)return 111;const auto opacityBefore=editing().opacity;SendMessageW(app.quick,WM_COMMAND,MAKEWPARAM(QOpacityDown,BN_CLICKED),0);if(editing().opacity!=std::max(0,opacityBefore-10))return 110;
    if(showQuick){const auto end=GetTickCount64()+12000;bool done=false;while(!done&&app.quick&&GetTickCount64()<end){MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.hwnd==app.quick&&m.message==WM_APP+77){done=true;break;}if(m.message!=WM_QUIT){TranslateMessage(&m);DispatchMessageW(&m);}}if(!done)Sleep(15);}if(!app.quick)return 108;}
    closeQuick(true);if(app.quick)return 52;
    SetForegroundWindow(app.editor);refreshOverlay();if(app.quickRegistered||IsWindowVisible(app.overlay))return 53;
    auto old=app.keys;SendMessageW(control(HotkeyBase+8),HKM_SETHOTKEY,old[0],0);applyKeys();if(app.keys!=old)return 54;
    hideOverlay();std::filesystem::remove(app.config,ec);DestroyWindow(app.editor);return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    int argc=0;LPWSTR*argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(argc>2&&wcscmp(argv[1],L"--functional-test")==0){std::wstring report=argv[2];LocalFree(argv);return functionalSelfTest(report.c_str());}
    if(argc>2&&wcscmp(argv[1],L"--layout-test")==0){std::wstring report=argv[2];LocalFree(argv);return layoutSelfTest(report.c_str());}
    bool fixture=argc>1&&wcscmp(argv[1],L"--quick-fixture")==0;
    bool self=argc>1&&wcscmp(argv[1],L"--self-test")==0;
    bool benchmark=argc>1&&wcscmp(argv[1],L"--benchmark")==0;bool evidence=argc>1&&wcscmp(argv[1],L"--self-test-quick-evidence")==0;
    if(argv)LocalFree(argv);
    if(fixture)return quickFixture(instance);
    if(self||evidence)return selfTest(evidence);
    if(benchmark){
        app.benchmark=true;
        if(!init(instance,false))return 30;
        if(!SetTimer(app.editor,1,2000,nullptr)||!SetTimer(app.editor,2,15000,nullptr))return 31;
        MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
        return 0;
    }
    HANDLE singleton=CreateMutexW(nullptr,TRUE,L"Local\\BOERStudio.Crosshair");
    if(!singleton)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){HWND old=FindWindowW(L"BoerCrosshairEditor",nullptr);if(old&&textOf(old)==EditorTitle){ShowWindow(old,SW_RESTORE);SetForegroundWindow(old);}else{MessageBoxW(nullptr,L"Another version of BOER Crosshair is still running.\n\nOpen its tray icon and choose Exit BOER Crosshair (or use Exit inside the editor). The regular window X only hides it. Then launch this new executable again. Your saved settings will be kept.\n\nThe currently running application has not been closed or modified.",L"BOER Crosshair 0.9.0 — close previous version",MB_OK|MB_ICONINFORMATION);}CloseHandle(singleton);return 0;}
    PWSTR local=nullptr;
    if(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)!=S_OK){CloseHandle(singleton);return 2;}
    app.config=std::filesystem::path(local)/L"BOER Crosshair"/L"profiles.ini";CoTaskMemFree(local);
    loadConfig();
    if(!init(instance,false)){MessageBoxW(nullptr,L"BOER Crosshair could not create its native Windows interface.",L"BOER Crosshair",MB_OK|MB_ICONERROR);CloseHandle(singleton);return 3;}
    MSG message{};
    while(GetMessageW(&message,nullptr,0,0)>0){if(app.quick&&(message.hwnd==app.quick||IsChild(app.quick,message.hwnd))){if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE){closeQuick(true);refreshOverlay();continue;}if(IsDialogMessageW(app.quick,&message))continue;}if(app.page==0&&GetForegroundWindow()==app.editor&&message.message==WM_KEYDOWN&&(message.wParam=='Z'||message.wParam=='Y')&&(GetKeyState(VK_CONTROL)&0x8000)){wchar_t cls[64]{};GetClassNameW(message.hwnd,cls,64);if(wcscmp(cls,L"Edit")!=0&&wcscmp(cls,HOTKEY_CLASSW)!=0){applyHistory(message.wParam=='Y');continue;}}
        if(!IsDialogMessageW(app.editor,&message)){TranslateMessage(&message);DispatchMessageW(&message);}}
    if(app.font)DeleteObject(app.font);if(app.heading)DeleteObject(app.heading);if(app.smallFont)DeleteObject(app.smallFont);if(app.sectionFont)DeleteObject(app.sectionFont);if(app.dark)DeleteObject(app.dark);if(app.field)DeleteObject(app.field);if(app.panel)DeleteObject(app.panel);if(app.rail)DeleteObject(app.rail);if(app.header)DeleteObject(app.header);
    ReleaseMutex(singleton);CloseHandle(singleton);return static_cast<int>(message.wParam);
}
