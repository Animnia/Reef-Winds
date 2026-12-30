#include <vector>
const char* unit(int i){
 if(i>=19&&i<31)return "dB";
 if(i==3||i==18)return "";
 if(i==4)return "Hz";if(i==6)return "st";
 if(i==2||i==12||i==13||i==16)return "ms";
 return "%";
}
void formatVal(char*s,int i,float v){
 if(i==3){strcpy(s,v<.5?"Auto":"Manual");return;}
 float q=v*100;
 switch(i){
 case 2:q=320*v*v;break;case 4:q=3+4*v;break;case 6:q=max(1.f,roundf(v*12));break;
 case 12:q=.9f+43*v*v;break;case 13:q=3+110*v*v;break;case 16:q=50+500*v;break;case 18:q=roundf(v*10)+1;break;
 }
 if(i>=19&&i<31){if(v<.0001f){strcpy(s,"Off");return;}q=v*66-60;}
 snprintf(s,8,(i==4||i==2||i==12||i==13||i>=19)?"%.1f":"%.0f",q);
}
static wstring wide(const char* s){return wstring(s,s+strlen(s));}
static const int order[]={0,1,10,8,12,13,2,3,4,5,6,17,14,15,7,11,16,9,31,32,33,34,35,36};
static const wchar_t *titles[]={L"Breath",L"Shine",L"Glide",L"Bite",L"Rate",L"Depth",L"Bend",L"Space",L"Air",L"Level",L"Edge",L"Echo",L"Attack",L"Release",L"Width",L"Drift",L"Time",L"Scoop",L"BODY",L"BLOOM",L"TONGUE",L"MOTION",L"DOUBLE",L"VIB IN"};
void Reef::notify(int k,float value){
 p[k]=sat(value);if(host)host(this,0,k,0,nullptr,p[k]);
}
void Reef::apply(int n){
 filename.clear();
 for(int k=0;k<37;k++){
  if(host)host(this,43,k,0,nullptr,0);
  notify(k,factory[n][k]);
  if(host)host(this,44,k,0,nullptr,0);
 }
 if(host)host(this,42,0,0,nullptr,0);
}
bool storeVoice(const wchar_t* path,float values[],bool save){
 FILE*f=_wfopen(path,save?L"wb":L"rb");if(!f)return false;
 char tag[9]="REEFW400";
 bool ok=false;
 if(save)ok=fwrite(tag,1,8,f)==8&&fwrite(values,4,37,f)==37;
 else if(fread(tag,1,8,f)==8){
  if(!memcmp(tag,"REEFW400",8))ok=fread(values,4,37,f)==37;
  else if(!memcmp(tag,"REEFW201",8)&&fread(values,4,31,f)==31&&isfinite(values[18])&&values[18]>=0&&values[18]<=1){
    int id=clamp(int(values[18]*10+.5f),0,10);for(int i=31;i<37;i++)values[i]=factory[id][i];ok=true;
  }
 }
 if(fclose(f))ok=false;
 if(ok)for(int k=0;k<37;k++)if(!isfinite(values[k])||values[k]<0||values[k]>1)return false;
 return ok;
}
void Reef::file(bool save){
 wchar_t dir[MAX_PATH]={},path[2048]={};
 SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,0,dir);
 wstring loc=wstring(dir)+L"\\Reef Winds 4";CreateDirectoryW(loc.c_str(),nullptr);
 OPENFILENAMEW d={};d.lStructSize=sizeof(d);d.hwndOwner=wnd;d.lpstrFilter=L"Reef Winds (*.reef)\0*.reef\0\0";
 d.lpstrFile=path;d.nMaxFile=2048;d.lpstrDefExt=L"reef";d.lpstrInitialDir=loc.c_str();
 d.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(!(save?GetSaveFileNameW(&d):GetOpenFileNameW(&d)))return;
 float data[37];for(int i=0;i<37;i++)data[i]=p[i];
 if(!storeVoice(path,data,save)){MessageBoxW(wnd,L"Check the .reef file or select a different folder.",L"Reef Winds",MB_OK|MB_ICONWARNING);return;}
 if(!save){
  for(int k=0;k<37;k++){
   if(host)host(this,43,k,0,nullptr,0);
   notify(k,data[k]);
   if(host)host(this,44,k,0,nullptr,0);
  }
  if(host)host(this,42,0,0,nullptr,0);
 }
 filename=path+d.nFileOffset;
 if(filename.length()>5)filename.resize(filename.length()-5);
}
using namespace Gdiplus;
const DWORD bg=0xff111b23,rail=0xff15222c,panel=0xff192a35,muted=0xff9fb2bf,ice=0xffeaf5f8,sea=0xff63e3c1,gold=0xffffb674,blue=0xff8bbaff,grid=0xff304451;

// Keep the VST parameter order stable when moving controls.
constexpr int panelLeft=14, columnWidth=138;
#include "retro.h"
int hit(int x,int y){
 if(x<panelLeft||x>=panelLeft+6*columnWidth)return -1;
 if(y>=141&&y<=238&&x>=20&&x<836)return 19+(x-20)/68;
 if(y>=255&&y<619)return order[((y-255)/91)*6+(x-panelLeft)/columnWidth];
 return -1;
}
static HMENU voiceMenu(int current){
 HMENU menu=CreatePopupMenu();
 if(!menu)return nullptr;
 for(int group=0;group<6;group++){
  HMENU sub=CreatePopupMenu();
  if(!sub)continue;
  bool selected=false;
  for(int i=0;i<10;i++){
   if(wcscmp(names[i],names[group]))continue;
   wstring label=(i<9?L"0":L"")+to_wstring(i+1)+L"    "+sections[i];
   if(current==i)selected=true;
   AppendMenuW(sub,MF_STRING|(current==i?MF_CHECKED:0),101+i,label.c_str());
  }
  if(!AppendMenuW(menu,MF_POPUP|(selected?MF_CHECKED:0),reinterpret_cast<UINT_PTR>(sub),names[group]))DestroyMenu(sub);
 }
 AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
 AppendMenuW(menu,MF_STRING|(current==10?MF_CHECKED:0),111,L"Init    /    Pure Sine");
 AppendMenuW(menu,MF_STRING,112,L"Open .reef...");
 AppendMenuW(menu,MF_STRING,113,L"Save As...");
 return menu;
}
static void selectVoice(Reef* r,HWND w){
 HMENU menu=voiceMenu(r->source());
 if(!menu)return;
 POINT p={LONG(19*r->zoom),LONG(108*r->zoom)};
 ClientToScreen(w,&p);
 UINT id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN|TPM_RIGHTBUTTON,p.x,p.y,0,w,nullptr);
 DestroyMenu(menu);
 if(!IsWindow(w)||reinterpret_cast<Reef*>(GetWindowLongPtrW(w,GWLP_USERDATA))!=r)return;
 if(id>=101&&id<=111)r->apply(int(id)-101);
 if(id==112||id==113)r->file(id==113);
 InvalidateRect(w,nullptr,FALSE);
}
LRESULT CALLBACK windsProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 auto r=reinterpret_cast<Reef*>(GetWindowLongPtrW(w,GWLP_USERDATA));
 if(!r)return DefWindowProcW(w,msg,wp,lp);
 int x=int(GET_X_LPARAM(lp)/r->zoom),y=int(GET_Y_LPARAM(lp)/r->zoom);
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_TIMER:{unsigned h=0;for(auto& v:r->mon)h=31*h+v.load();for(auto& v:r->p)h=31*h+unsigned(v*10000);if(IsWindowVisible(w)&&h!=r->visual){r->visual=h;InvalidateRect(w,nullptr,FALSE);}return 0;}
 case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);r->paint(dc);EndPaint(w,&ps);return 0;}
 case WM_LBUTTONDBLCLK:
 case WM_LBUTTONDOWN:{
  if(y>=61&&y<109&&x>=14&&x<611){
   if(x>=127&&x<167)r->apply((r->source()+10)%11);
   else if(x>=171&&x<211)r->apply((r->source()+1)%11);
   else selectVoice(r,w);
   InvalidateRect(w,nullptr,FALSE);return 0;
  }
  if(y>=71&&y<102&&x>=621&&x<=843){
   if(x<681)r->apply(10);else if(x>=689)r->file(x>=762);InvalidateRect(w,nullptr,FALSE);
   return 0;
  }
  int k=hit(x,y);if(k<0)return 0;
  if(r->host)r->host(r,43,k,0,nullptr,0);
  if(msg==WM_LBUTTONDBLCLK||k==3){
   r->notify(k,msg==WM_LBUTTONDBLCLK?factory[r->source()][k]:(r->p[k]<.5f?1.f:0.f));
   if(r->host)r->host(r,44,k,0,nullptr,0);return 0;
  }
  r->drag=k;r->v0=r->p[k];r->y0=y;SetCapture(w);
  if(k>=19&&k<31&&!(wp&MK_SHIFT))r->notify(k,(219-y)/66.f);return 0;
 }
 case WM_MOUSEMOVE:{
  int k=r->drag;if(k<0)break;
  float v=r->v0+(r->y0-y)/((wp&MK_SHIFT)?770.f:134.f);
  if(k>=19&&k<31&&!(wp&MK_SHIFT))v=(219-y)/66.f;
  r->notify(k,v);InvalidateRect(w,nullptr,FALSE);return 0;
 }
 case WM_LBUTTONUP:case WM_CAPTURECHANGED:{
  int k=r->drag;r->drag=-1;if(GetCapture()==w)ReleaseCapture();
  if(k>=0&&r->host)r->host(r,44,k,0,nullptr,0);
  return 0;}
 case WM_NCDESTROY:r->wnd=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);break;
 }
 return DefWindowProcW(w,msg,wp,lp);
}
bool Reef::openUI(HWND parent){
 closeUI();if(!parent)return false;
 GdiplusStartupInput startup;if(GdiplusStartup(&gdip,&startup,nullptr)!=Ok)return false;
 WNDCLASSEXW cls={};cls.cbSize=sizeof(cls);cls.style=CS_DBLCLKS;cls.lpfnWndProc=windsProc;
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(windsProc),&cls.hInstance);
 cls.hCursor=LoadCursor(nullptr,IDC_ARROW);cls.lpszClassName=L"ReefWinds420Editor";RegisterClassExW(&cls);
 wnd=CreateWindowExW(0,cls.lpszClassName,L"Reef Winds",WS_CHILD|WS_CLIPSIBLINGS,0,0,area.right,area.bottom,parent,nullptr,cls.hInstance,nullptr);
 if(!wnd){closeUI();return false;}
 SetWindowLongPtrW(wnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
 SetTimer(wnd,1,55,nullptr);ShowWindow(wnd,SW_SHOW);return true;
}
void Reef::closeUI(){
 if(wnd){KillTimer(wnd,1);DestroyWindow(wnd);wnd=nullptr;}
 if(gdip){HINSTANCE h=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(windsProc),&h);UnregisterClassW(L"ReefWinds420Editor",h);GdiplusShutdown(gdip);gdip=0;}
}
