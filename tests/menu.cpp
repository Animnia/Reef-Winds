#include "../src/Winds4.cpp"
#include <cassert>
#include <memory>
int main(){
 for(int i=0;i<11;++i){
  HMENU root=voiceMenu(i);
  assert(root && GetMenuItemCount(root)==10);
  int seen[10]={};
  for(int g=0;g<6;++g){
   HMENU sub=GetSubMenu(root,g);assert(sub);
   for(int j=0;j<GetMenuItemCount(sub);++j){
    int k=int(GetMenuItemID(sub,j))-101;
    assert(k>=0 && k<10 && !wcscmp(names[k],names[g]));
    ++seen[k];
    assert(bool(GetMenuState(sub,j,MF_BYPOSITION)&MF_CHECKED)==(k==i));
   }
  }
  for(int n:seen)assert(n==1);
  assert(GetMenuItemID(root,7)==111);
  assert(GetMenuItemID(root,8)==112);
  assert(GetMenuItemID(root,9)==113);
  DestroyMenu(root);
 }
 auto r=std::make_unique<Reef>();
 HWND parent=CreateWindowExW(0,L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,0,0,100,100,nullptr,nullptr,nullptr,nullptr);
 r->zoom=1; r->area={0,0,H,W};
 assert(r->openUI(parent));
 auto click=[&](int x){SendMessageW(r->wnd,WM_LBUTTONDOWN,0,MAKELPARAM(x,84));SendMessageW(r->wnd,WM_LBUTTONUP,0,MAKELPARAM(x,84));};
 for(int i=0;i<11;++i){click(188);assert(r->source()==(i+1)%11);}
 click(149);assert(r->source()==10);
 for(int i=0;i<24;++i)assert(hit(83+138*(i%6),297+91*(i/6))==order[i]);
 for(int i=0;i<12;++i)assert(hit(54+68*i,180)==19+i);
 r->closeUI();DestroyWindow(parent);
 puts("6 submenus, 10 patches, Init, Open, Save As, navigation and 36 edit targets OK");
}