#include "reticle.hpp"
#include <cassert>
#include <iostream>
#include <numeric>
int main() {
  using namespace boer;
  auto r=defaults();
  auto first=render(r[General],128,128), rifle=render(r[Rifle],128,128);
  assert(first.size()==16384&&first!=rifle);
  for(int y=0;y<128;++y)for(int x=0;x<128;++x)
    assert(first[y*128+x]==first[(127-y)*128+127-x]);
  assert(first[64*128+64]==0);
  auto dot=render(r[Sniper],64,64), ring=render(r[Shotgun],64,64);
  assert(dot[32*64+32]>>24>0&&ring[32*64+32]==0);
  r[General].opacity=0;auto hidden=render(r[General],64,64);
  assert(std::all_of(hidden.begin(),hidden.end(),[](auto v){return v==0;}));
  r[General].opacity=200;r[General].length=-1;r[General].offsetY=999;
  auto safe=clamp(r[General]);assert(safe.opacity==100&&safe.length==1&&safe.offsetY==200);
  Reticle rotated;rotated.angle=45; const auto p=render(rotated,128,128);
  assert(p!=first);
  for(auto v:p){auto a=v>>24;assert(((v>>16)&255)<=a&&((v>>8)&255)<=a&&(v&255)<=a);}
  Reticle empty;empty.top=empty.bottom=empty.left=empty.right=false;
  auto e=render(empty,32,32);assert(std::all_of(e.begin(),e.end(),[](auto v){return v==0;}));
  assert(render(empty,0,1).empty());assert(render(empty,2048,2048).empty());
  assert(blocked(L"C:\\Games\\Fortnite\\FortniteClient-Win64-Shipping.exe"));
  assert(blocked(L"C:\\games\\Call of Duty HQ\\game.exe"));
  assert(blocked(L"C:\\Games\\COD.EXE"));
  assert(!approved(L"C:\\Tools\\Preview.exe",L""));
  assert(approved(L"C:\\Tools\\Preview.exe",L"c:\\tools\\preview.exe"));
  assert(!approved(L"C:\\Other\\Preview.exe",L"C:\\Tools\\Preview.exe"));
  assert(!approved(L"C:\\Games\\Fortnite\\game.exe",L"C:\\Games\\Fortnite\\game.exe"));
  assert(blend(0x00000000,0x112233)==0xff112233);
  assert(blend(0xff765432,0x112233)==0xff765432);
  auto galleryStyles=gallery();
  std::vector<std::vector<std::uint32_t>> sample;
  for(const auto&p:galleryStyles){
    assert(p.name&&*p.name);
    auto bitmap=render(p.style,96,96);
    assert(std::any_of(bitmap.begin(),bitmap.end(),[](auto v){return v!=0;}));
    assert(std::find(sample.begin(),sample.end(),bitmap)==sample.end());
    sample.push_back(std::move(bitmap));
  }
  assert(cleanProfileName(L"   Arcade Test  ")==L"Arcade Test");
  assert(cleanProfileName(L"\r\n\t ").empty());
  assert(cleanProfileName(std::wstring(60,L'x')).size()==48);
  // Layers remain transparent, retain their own positions, and alpha-composite in stack order.
  Reticle lower=defaults()[Sniper];lower.dotSize=8;lower.outline=0;lower.color=0xff0000;lower.opacity=50;
  Reticle upper=lower;upper.color=0x0000ff;upper.opacity=50;
  auto layered=renderLayers(lower,upper,64,64);
  assert(layered[32*64+32]==0xc0400080u);
  assert(renderLayers(lower,std::nullopt,64,64)==render(lower,64,64));
  assert(renderLayers(lower,std::nullopt,63,65)==render(lower,63,65));
  upper.offsetX=10;upper.offsetY=-7;upper.opacity=100;
  auto shifted=renderLayers(lower,upper,64,64);
  assert(shifted[32*64+32]==0x80800000u);
  assert(shifted[25*64+42]==0xff0000ffu);
  for(auto v:shifted){auto a=v>>24;assert(((v>>16)&255)<=a&&((v>>8)&255)<=a&&(v&255)<=a);}
  upper.offsetX=200;upper.offsetY=200;
  assert(renderLayers(lower,upper,64,64)==renderLayers(lower,std::nullopt,64,64));
  upper.offsetX=32;upper.offsetY=0;
  auto clipped=renderLayers(lower,upper,64,64);
  assert(clipped[32*64+63]==0xff0000ffu);
  assert(clipped[32*64+0]==0);
  assert(renderLayers(lower,upper,0,64).empty());
  assert(renderLayers(lower,upper,1025,64).empty());
  std::cout<<"Core geometry, masking, opacity, premultiplication, presets and policy tests passed.\n";
}

