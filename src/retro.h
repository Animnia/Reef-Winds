void Reef::paint(HDC dc){
 Bitmap image(area.right,area.bottom,PixelFormat32bppPARGB);Graphics g(&image);g.ScaleTransform(zoom,zoom);g.SetSmoothingMode(SmoothingModeAntiAlias);
 g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 const DWORD cream=0xffe2dece,ink=0xff242730,dark=0xff16191e,amber=0xffffb349,red=0xffe54d36,teal=0xff61d5bf,silver=0xffb9c0bd;
 FontFamily ar(L"Arial"),mono(L"Consolas"),jp(L"Meiryo"),boldtype(L"Arial Narrow"),cn(L"Microsoft YaHei UI");
 auto box=[&](int x,int y,int w,int h,DWORD c){SolidBrush b{Color(c)};if(w>0&&h>0)g.FillRectangle(&b,x,y,w,h);};
 auto grad=[&](int x,int y,int w,int h,DWORD a,DWORD b){
  LinearGradientBrush bsh(Rect(x,y,w,h),Color(a),Color(b),LinearGradientModeVertical);
  g.FillRectangle(&bsh,x,y,w,h);};
 auto line=[&](float x,float y,float u,float v,float width,DWORD c){Pen pen(Color(c),width);g.DrawLine(&pen,x,y,u,v);};
 auto disc=[&](int x,int y,int r,DWORD a,DWORD b){
  LinearGradientBrush brush(Rect(x-r,y-r,r*2,r*2),Color(a),Color(b),LinearGradientModeVertical);
  g.FillEllipse(&brush,x-r,y-r,r*2,r*2);};
 auto text=[&](const wstring&t,int x,int y,float size,DWORD c,int font=0,bool center=false){
  FontFamily* family=font==1?&mono:font==2?&jp:font==3?&boldtype:font==5?&cn:&ar;
  Font f(family,size,font==4?FontStyleBoldItalic:font==2?FontStyleRegular:FontStyleBold,UnitPixel);
  SolidBrush b{Color(c)};StringFormat fmt;fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);fmt.SetLineAlignment(StringAlignmentCenter);
  g.DrawString(t.c_str(),-1,&f,PointF(x,y),&fmt,&b);};
 auto cap=[](wstring s){for(auto& ch:s)if(ch>=97&&ch<=122)ch-=32;return s;};
 auto id=[](int i){return i<9?L"0"+to_wstring(i+1):to_wstring(i+1);};
 auto screw=[&](int x,int y){disc(x,y,4,0xff6a6b65,0xffefefdf);disc(x,y,3,0xffbbb9ab,0xff82817c);line(x-2,y+1,x+2,y-1,1.25f,0xff525454);};
 auto key=[&](int x,int y,int w,int h,DWORD a,DWORD b){box(x-1,y-1,w+2,h+3,0xff5a5a56);box(x,y,w,h+1,0xff818078);grad(x,y,w,h-2,a,b);box(x+1,y,w-2,1,0x99ffffff);box(x+1,y+h-2,w-2,1,0x50000000);};
 grad(0,0,W,H,0xffeeeada,0xffc7c4b9);
 for(int y=0;y<H;y+=3)box(0,y,W,1,0x07000000);
 box(0,0,W,2,0xfffefded);box(0,H-3,W,3,0xff87867e);box(217,5,1,49,0xffafaca1);box(218,5,1,49,0xfff6f4e9);
 // A miniature silk-screened sunset over a bay.
 disc(39,30,22,0xffffb53f,0xffed3d53);
 for(int y=26;y<53;y+=5)box(15,y,49,(y-22)/8+1,0xffebe7d9);
 Point cape[]={{12,45},{23,38},{31,41},{47,32},{54,36},{66,30},{66,44},{12,44}};
 SolidBrush kbrush{Color(ink)};g.FillPolygon(&kbrush,cape,7);
 for(int i=0;i<4;i++)box(13+i*3,46+i*3,50-i*7,2,0xff247e80);
 text(L"REEF",68,22,22,ink,4);text(L"WINDS",136,22,18,ink,4);
 text(L"RW-86",71,46,16,0xffb43324,4);text(L"ウインドシンセ",129,47,10.5f,ink,2);
 int chosen=source();bool modified=false;for(int i=0;i<37;i++)if(abs(p[i]-factory[chosen][i])>.0001f)modified=true;
 static const wchar_t *jpnames[]={L"コパカバーナ",L"宝島",L"オーメンズ・オブ・ラヴ",L"サムライ・メトロポリス",L"トゥルース",L"ノー・エンド・ラン",L"オーメンズ・オブ・ラヴ",L"サムライ・メトロポリス",L"ノー・エンド・ラン",L"コパカバーナ",L"初期音色"};
 box(229,10,614,43,0xff797870);grad(230,11,612,40,0xff22272a,0xff0d1417);
 const wchar_t* meters[]={L"BREATH",L"BITE",L"BEND",L"OUTPUT"};
 for(int i=0;i<4;i++){
  int x=241+153*i,n=mon[i];if(i==1)n=n?min(127,n+16):0;
  text(meters[i],x,22,10.5f,cream);text(to_wstring(n)+(i>=2?L"%":L""),x+88,22,12,amber,1);
  for(int j=0;j<21;j++){
   bool on=i==2?(j>=10+min(n,0)/10&&j<=10+max(n,0)/10):j<(float(n)/(i==3?100:127)*21);
   DWORD col=i==2?amber:j>=19?0xffff6039:j>=16?amber:teal;
   box(x+j*6,34,4,8,on?col:0xff334042);
  }
 }
 auto button=[&](int x,int w,const wchar_t* l,int mode){
  key(x,70,w,30,mode==1?0xff7adaC7:mode==2?0xffff8661:0xff515359,mode==1?0xff52bfa9:mode==2?0xfff0603a:0xff303038);
  text(l,x+w/2-(x==15?7:0),84,12,mode?ink:cream,0,true);
 };
 button(15,103,L"PRESETS",0);
 for(int i=0;i<3;++i)box(99,81+i*3,9-i*3,2,teal);
 button(128,38,L"<",0);button(172,38,L">",0);
 box(224,61,387,48,0xff817e73);grad(225,62,385,45,0xff302d27,0xff151718);
 text(chosen==10?L"--":id(chosen),238,85,29,amber,1);box(280,69,1,32,0xff6e563a);
 wstring title=filename.empty()?cap(names[chosen]):filename.substr(0,21);
 if(modified&&filename.empty())title+=L" *";
 text(title,289,76,title.length()>19?11:16,amber,filename.empty()?1:5);
 text(jpnames[chosen],290,95,11,0xffffc981,2);
 text(cap(sections[chosen]),493,95,11,teal,1);
 button(622,57,L"INIT",0);button(689,64,L"OPEN",1);button(762,80,L"SAVE AS",2);
 box(13,115,830,131,0xff98958b);grad(14,116,828,128,0xff252828,0xff12161c);
 text(L"HARMONIC  LEVEL",27,128,11,cream);text(L"倍音",151,128,10.5f,silver,2);text(L"dB",807,127,11,silver,1);
 for(int i=0;i<12;i++){
  int x=29+i*68;float v=p[i+19];int height=int(66*v+.5f);
  box(x-2,152,54,69,0xff14171b);
  for(int j=0;j<22;j++){
   bool on=j*3<height;
   box(x,217-j*3,50,2,on?(j>19?0xffff6e42:amber):0xff40382b);
  }
  box(x,218-height,50,2,drag==i+19?teal:0xffffda84);
  char val[10];formatVal(val,i+19,v);text(wide(val),x+25,144,12,amber,1,true);
  text(L"H"+to_wstring(i+1),x+25,232,11.5f,cream,1,true);
 }
 for(int row=0;row<4;row++){
  int y=255+row*91;DWORD col=row==0?teal:row==1?0xffff975a:row==2?0xff95bff6:0xffffcd6c;
  box(13,y-2,830,88,0xff8c8b86);grad(14,y-1,828,85,0xff383c43,0xff262931);
  box(14,y-1,6,85,col);box(20,y,821,1,0xff5e6167);
  for(int ix=0;ix<6;ix++){
   int k=order[row*6+ix],x=panelLeft+columnWidth*ix+columnWidth/2;float v=p[k];if(k==3)v=v<.5?0:1;
   if(ix>0){box(x-69,y+9,1,65,0xff22242b);box(x-68,y+9,1,65,0xff45474e);}
   text(cap(titles[k>=31?k-13:k]),x,y+11,11.5f,0xfff5efdc,0,true);
   for(int j=0;j<=16;j++){
    float a=(135+270*j/16.f)*tau/360,cs=cosf(a),sn=sinf(a);
    float r=j%4?23:25;
    line(x+21*cs,y+42+21*sn,x+r*cs,y+42+r*sn,j%4?1:1.6f,j<=16*v?col:0xff9a9c96);
   }
   disc(x+1,y+45,19,0xff101115,0xff202228);disc(x,y+42,19,0xff131419,0xff121316);
   disc(x,y+42,18,0xff75787a,0xff24262b);disc(x,y+42,16,0xff262a2c,0xff54595d);
   disc(x,y+42,14,0xff55595a,0xff292c32);
   float angle=(135+270*v)*tau/360;
   line(x+4.f*cosf(angle),y+42+4.f*sinf(angle),x+16.f*cosf(angle),y+42+16.f*sinf(angle),3.1f,col);
   char txt[10];formatVal(txt,k,p[k]);text(wide(txt)+L" "+wide(unit(k)),x,y+73,12.5f,col,1,true);
  }
 }
 static const wchar_t* modes[]={L"AIR REED",L"GLASS / FM",L"LOW STACK",L"PULSE",L"SILK",L"OPEN",L"HIGH STACK",L"PULSE SOLO",L"FORMANT",L"AIR REED",L"INIT"};
 box(14,624,7,12,0xff218980);
 text(modes[chosen],27,631,12,ink,1);
 text(L"SHIFT + DRAG   /   FINE      DOUBLE CLICK   /   RESET",208,631,11,ink,1);
 text(L"REV. 4.2",653,631,11,ink,1);
 text(mon[4]?L"MIDI  "+to_wstring(mon[4]-1):L"STANDBY",766,631,11,ink,1);
 screw(13,12);screw(851,11);screw(851,631);
 Graphics target(dc);target.DrawImage(&image,0,0,int(area.right),int(area.bottom));
}

