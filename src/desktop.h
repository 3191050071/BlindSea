#pragma once
#include "movie.h"
#include <windowsx.h>
#include <dwmapi.h>
#pragma comment(lib,"dwmapi.lib")
// A per-window timer avoids the coarse scheduler tick on laptops. A pending
// input message can wake the wait immediately. No global timer settings change.
struct FramePacer {
 HANDLE h=CreateWaitableTimerExW(nullptr,nullptr,0x00000002,TIMER_MODIFY_STATE|SYNCHRONIZE);
 ~FramePacer(){if(h)CloseHandle(h);}
 void until(double time,bool input=true){
    double wait=time-seconds();
    if(wait<.00025)return;
    LARGE_INTEGER due;due.QuadPart=-(LONGLONG)(wait*10000000.);
    if(h&&SetWaitableTimer(h,&due,0,nullptr,nullptr,FALSE)){
       if(input)MsgWaitForMultipleObjects(1,&h,FALSE,200,QS_ALLINPUT);
       else WaitForSingleObject(h,200);
    }else MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(max(1.,wait*1000.-.5)),QS_ALLINPUT);
 }
};
struct App{
 HWND window=nullptr;HINSTANCE instance=nullptr;
 Renderer g;UI ui;Dive d;sound::Device audio;movie::Export exp;movie::Photo photo;
 WINDOWPLACEMENT restore{sizeof(WINDOWPLACEMENT)};
 bool fullscreen=false,minimized=false,resize=false,dragging=false,active=true,right=false,mouseDown=false;
 int cw=0,ch=0,originX=0,originY=0,lastX=0,lastY=0,clicked=0,focus=0;
 int exporting=0;
 bool smoke=false,quiet=false,launched=false;
 float holdCursor=0;
 std::ofstream* harness=nullptr;
 static LRESULT CALLBACK proc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    App* app=(App*)GetWindowLongPtrW(win,GWLP_USERDATA);
    if(msg==WM_NCCREATE){
       app=(App*)((CREATESTRUCTW*)lp)->lpCreateParams;
       SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)app);app->window=win;
    }
    if(app)return app->events(win,msg,wp,lp);
    return DefWindowProcW(win,msg,wp,lp);
 }
 void handleKey(int key){
    if(exporting){if(key==VK_ESCAPE||key==VK_RETURN&&exporting==2)closeExport();return;}
    if(key==VK_ESCAPE){d.act(A_BACK);return;}
    if(key==VK_F1){d.act(A_HELP);return;}
    if(key==VK_F11){d.act(A_FULL);return;}
    if(key=='M'){d.act(A_VOL);return;}
    if(key==VK_ADD||key==VK_OEM_PLUS){d.act(A_VOLUP);return;}
    if(key==VK_SUBTRACT||key==VK_OEM_MINUS){d.act(A_VOLDN);return;}
    if(d.help){if(key==VK_SPACE||key==VK_RETURN)d.act(A_HELP);return;}
    if(d.paused&&!d.watching()){if(key==VK_SPACE||key==VK_RETURN)d.act(A_CONTINUE);else if(key=='R')d.act(A_REPEAT);else if(key==VK_BACK)d.act(A_HOME);return;}
    if(d.mode==Mode::Letter){
       if(d.writing()){
          if(key==VK_RETURN||key==VK_SPACE)d.act(A_DELIVER);
          if(key=='Z'||key==VK_BACK)d.act(A_UNDO);
          if(key==VK_DELETE)d.act(A_ERASE);
          if(key=='X'&&!d.draft.count)d.act(A_EXAMPLE);
       }else{
          if(key==VK_SPACE||key==VK_RETURN)d.act(d.watching()?A_DONE:A_DELIVER);
          if(key=='P')d.act(A_SNAP);
          if(key=='G'||key=='S')d.act(A_STAMP);
          if(key=='R'){d.paused=false;d.act(A_DELIVER);}
          if(key=='E')d.act(A_EDIT);
          if(key=='H')d.act(A_HIDE);
       }
       return;
    }
    if((d.mode==Mode::Title||d.mode==Mode::End)&&key=='L'){d.act(A_MAIL);return;}
    if(d.mode==Mode::Title){
       if(key==VK_UP||key==VK_DOWN||key==VK_TAB){
          ui.focus=(ui.focus+(key==VK_UP?3:1))%4;ui.mx=ui.my=-120;d.play("press",.078f);
       }
       if(key==VK_RETURN)d.act(array<int,4>{A_START,A_FREE,A_MOVIE,A_MAIL}[ui.focus]);
       if(key==VK_SPACE)d.act(A_START);
       if(key=='F')d.act(A_FREE);
       if(key=='V')d.act(A_MOVIE);
       return;
    }
    if(d.mode==Mode::End){
       if(key=='S')d.act(A_EXPORT);
       if(key=='R'||key=='V')d.act(A_REPLAY);
       if(key==VK_SPACE||key=='F'||key==VK_RETURN)d.act(A_FREE);
       return;
    }
    if(key=='P'){d.act(A_SNAP);return;}
    if(key=='H'){d.act(A_HIDE);return;}
    if(key==VK_SPACE||key==VK_RETURN){d.act(A_PING);return;}
    if(key>=VK_NUMPAD1&&key<=VK_NUMPAD7)key=key-VK_NUMPAD1+'1';
    if(key>='1'&&key<='7'){d.act(A_KEY0+key-'1');return;}
    if(d.mode==Mode::Swim){
       if(d.frozen&&(key==VK_LEFT||key==VK_RIGHT)){
          d.seek(d.rewind+(key==VK_LEFT?.025f:-.025f));return;
       }
       switch(key){
          case VK_TAB:case VK_RIGHT:d.act(A_SITE);break;
          case VK_LEFT:d.location(d.site-1);break;
          case 'B':d.act(A_FADE);break;
          case 'R':d.act(A_RESET);break;
          case 'T':d.act(A_TOGGLE);break;
          case 'O':d.act(A_WHALE);break;
          case 'J':d.act(A_SLOW);break;
          case 'G':d.act(A_CAPTURE);break;
       }
    }else if(d.filmMode()&&key=='R')d.start(d.mode);
 }
 void fullscreenSwitch(){
    d.toggleWindow=false;
    if(!fullscreen){
       GetWindowPlacement(window,&restore);MONITORINFO mi{sizeof(mi)};
       GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&mi);
       auto rc=mi.rcMonitor;
       SetWindowLongPtrW(window,GWL_STYLE,WS_POPUP|WS_VISIBLE);
       SetWindowPos(window,HWND_TOP,rc.left,rc.top,rc.right-rc.left,rc.bottom-rc.top,SWP_FRAMECHANGED);
    }else{
       SetWindowLongPtrW(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
       SetWindowPlacement(window,&restore);
       SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);
    }
    fullscreen=!fullscreen;ui.fullscreen=fullscreen;
 }
 void cursor(){
    bool hideCursor=(d.atSea()||d.watching())&&!d.help&&!d.paused&&!exporting&&d.waiting<0&&d.clock>holdCursor&&!mouseDown;
    LPCWSTR id=dragging?IDC_SIZEALL:ui.hit()?IDC_HAND:d.writing()&&!d.help&&!exporting?IDC_CROSS:IDC_ARROW;
    SetCursor(hideCursor?nullptr:LoadCursorW(nullptr,id));
 }
 void action(int id){
    if(exporting){
       if(id==A_BACK)closeExport();
       if(id==A_EXPORT&&exporting==2&&exp.error.empty()){
          ShellExecuteW(window,L"open",exp.dest.parent_path().c_str(),nullptr,nullptr,SW_SHOWNORMAL);
       }
       return;
    }
    d.act(id);
 }
 LRESULT events(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_GETMINMAXINFO: {
       auto* m=(MINMAXINFO*)lp;m->ptMinTrackSize={848,540};return 0;
    }
    case WM_CLOSE: d.closing=true;return 0;
    case WM_DESTROY: PostQuitMessage(0);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_DPICHANGED:{
       if(!fullscreen){auto r=*(RECT*)lp;SetWindowPos(win,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);}return 0;
    }
    case WM_SIZE:{
       minimized=wp==SIZE_MINIMIZED;
       if(!minimized){cw=LOWORD(lp);ch=HIWORD(lp);resize=true;}
       return 0;
    }
    case WM_ACTIVATEAPP:
       active=wp!=0;if(!active){d.keys.fill(false);mouseDown=dragging=d.penDown=false;ReleaseCapture();}
       return 0;
    case WM_CAPTURECHANGED:
       if(mouseDown){mouseDown=dragging=d.penDown=false;clicked=0;}return 0;
    case WM_SETCURSOR:
       if(LOWORD(lp)==HTCLIENT){cursor();return TRUE;}break;
    case WM_SYSKEYDOWN:if(wp==VK_RETURN){d.act(A_FULL);return 0;}break;
    case WM_KEYDOWN:
       if(wp<256)d.keys[wp]=true;
       if(!(lp&(1<<30))||wp==VK_OEM_PLUS||wp==VK_OEM_MINUS||d.frozen&&(wp==VK_LEFT||wp==VK_RIGHT))handleKey((int)wp);
       return 0;
    case WM_KEYUP:if(wp<256)d.keys[wp]=false;return 0;
    case WM_MOUSEWHEEL:if(!d.paused&&!d.help&&!exporting)d.wheel(GET_WHEEL_DELTA_WPARAM(wp)/120.f);return 0;
    case WM_MOUSEMOVE:{
       int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
       ui.mouse(x,y);
       if(abs(x-lastX)+abs(y-lastY)>1){
          holdCursor=d.clock+2.32f;
          if(d.filmMode()||d.watching())d.topUntil=d.clock+2.61f;
       }
       if(mouseDown&&d.penDown){
          V p=mail::Draft::cursor(ui.mx,ui.my,ui.W,ui.H);
          p.x=clamp(p.x,-1.f,1.f);p.y=clamp(p.y,-.5f,.5f);
          d.stylus(p,false);
       }
       if(mouseDown&&clicked==A_SCRUB)d.seek((1-sat((ui.mx-ui.W*.5f+298)/596))*d.available());
       if(mouseDown&&!clicked&&d.atSea()&&!d.paused&&!d.help&&!exporting){
          if(sq(float(x-originX))+sq(float(y-originY))>=25)dragging=true;
          if(dragging)d.changeOrbit((x-lastX)/ui.scale,(y-lastY)/ui.scale,right);
       }
       lastX=x;lastY=y;
       cursor();return 0;
    }
    case WM_RBUTTONDOWN:case WM_LBUTTONDOWN:{
       if(mouseDown)return 0;
       lastX=originX=GET_X_LPARAM(lp);lastY=originY=GET_Y_LPARAM(lp);ui.mouse(lastX,lastY);
       mouseDown=true;dragging=false;right=msg==WM_RBUTTONDOWN;clicked=ui.hit();
       if(!clicked&&!d.help&&!exporting&&d.writing()&&!right){
          V p=mail::Draft::cursor(ui.mx,ui.my,ui.W,ui.H);
          if(abs(p.x)<=1&&abs(p.y)<=.5f)d.stylus(p,true);
       }
       if(clicked==A_SCRUB)d.seek((1-sat((ui.mx-ui.W*.5f+298)/596))*d.available());
       SetCapture(win);return 0;
    }
    case WM_RBUTTONUP:case WM_LBUTTONUP:{
       if(!mouseDown)return 0;
       bool drawing=d.penDown;
       if(drawing&&d.writing()){
          V p=mail::Draft::cursor(GET_X_LPARAM(lp)/ui.scale,GET_Y_LPARAM(lp)/ui.scale,ui.W,ui.H);
          d.stylus({clamp(p.x,-1.f,1.f),clamp(p.y,-.5f,.5f),0},false);
       }
       d.penDown=mouseDown=false;ReleaseCapture();
       if(drawing)return 0;
       if(!dragging&&!right){
          ui.mouse(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));int id=ui.hit();
          if(clicked&&id==clicked)action(id);
          else if(!clicked&&!id&&d.atSea()&&!d.help&&!d.paused&&!exporting)d.act(A_PING);
       }
       dragging=false;clicked=0;return 0;
    }
    }
    return DefWindowProcW(win,msg,wp,lp);
 }
 void open(HINSTANCE h,bool hidden){
    instance=h;
    WNDCLASSEXW wc{sizeof(wc)};wc.style=CS_OWNDC|CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=proc;wc.hInstance=h;wc.lpszClassName=L"BlindSea.Soundings";
    wc.hIcon=LoadIconW(h,MAKEINTRESOURCEW(1));
    wc.hIconSm=(HICON)LoadImageW(h,MAKEINTRESOURCEW(1),IMAGE_ICON,32,32,LR_DEFAULTCOLOR);
    wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    if(!RegisterClassExW(&wc))throw std::runtime_error("Window class");
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=max(844,min({1920,int(.82f*(work.right-work.left)),int(.83f*(work.bottom-work.top)*16.f/9)}));
    w-=w%16;if(hidden)w=1280;
    int height=w*9/16;
    RECT wr{0,0,w,height};AdjustWindowRectExForDpi(&wr,WS_OVERLAPPEDWINDOW,FALSE,0,GetDpiForSystem());
    int a=wr.right-wr.left,b=wr.bottom-wr.top;
    if(!CreateWindowExW(0,wc.lpszClassName,L"盲海   ·   SOUNDINGS",WS_OVERLAPPEDWINDOW,
       (work.left+work.right-a)/2,(work.top+work.bottom-b)/2,a,b,nullptr,nullptr,h,this))throw std::runtime_error("Window initialization");
    BOOL dark=TRUE;DwmSetWindowAttribute(window,20,&dark,sizeof(dark));
    RECT rc{};GetClientRect(window,&rc);cw=rc.right;ch=rc.bottom;
    g.init(window,cw,ch);resize=false;
    ui.setup(g);g.load();audio.init(!quiet);
    d.boundaries=&g.boundaries;d.audioOut=audio.available();d.sound=&audio;d.start(Mode::Title);
    if(!hidden){ShowWindow(window,SW_SHOWNORMAL);UpdateWindow(window);active=true;}
    launched=true;
 }
 void closeExport(){
    if(exporting==1){exp.cancel();return;}
    if(exporting==2){exporting=0;exp.join();d.note(exp.error.empty()?L"短片已保存":L"导出失败");}
 }
 void progress(){
    ui.begin();
    float x=ui.W*.5f,y=ui.H*.5f;
    ui.box(0,0,ui.W,ui.H,baseInk,.85f);
    ui.sigil(x,y-126,41,d.clock);
    if(exporting==1){
       float t=sat(float(exp.frame.load())/max(1,exp.total));
       ui.text(exp.stop?L"正在取消":d.mode==Mode::Swim?L"保存潜航片段":d.mode==Mode::Letter?L"保存写给海的信":L"保存这次相遇",x,y-46,34,paper,1,Serif,Centre,3);
       ui.box(x-241,y+21,482,3,dim,.28f);
       ui.box(x-241,y+21,482*t,3,glint);
       ui.text(std::format(L"1080p    ·    {:d}%",int(t*100)),x,y+62,18,dim,1,Mono,Centre);
       if(!exp.stop)ui.button(A_BACK,L"取消",x-85,y+135,170,48);
    }else{
       bool ok=exp.error.empty();
       ui.text(ok?L"短片已保存":L"导出失败",x,y-38,38,paper,1,Serif,Centre,3);
       ui.text(ok?exp.dest.wstring():wide(exp.error),x,y+40,18,dim,1,Sans,Centre);
       if(ok)ui.button(A_EXPORT,L"打开文件夹",x-210,y+134,196,54,true);
       ui.button(A_BACK,L"返回",ok?x+14:x-98,y+134,196,54);
    }
    ui.finish();
 }
 void paint(){
    if(resize&&cw>=32&&ch>=32){
       resize=false;ui.release();g.resize(cw,ch);ui.setup(g);
    }
    Scene s=d.scene();
    if(d.mode==Mode::Swim&&!d.paused&&!d.help&&!exporting){
       audio.listen(s.cam,d.site);
       d.reel.add(d.elapsed,s,d.site);
    }
    if(d.seal){
       d.seal=false;
       try{exp.launchLetter(d.letter);exporting=1;}catch(...){d.note(L"无法写入视频目录");}
    }
    if(d.record){
       d.record=false;
       try{exp.launchReel(d.reel);exporting=1;}catch(...){d.note(L"无法写入视频目录");}
    }
    // Preserve the film's composition on tall displays.
    float aspect=g.W/float(g.H);
    if(aspect<1.76f)s.cam.fov=2*atanf(tanf(rad(s.cam.fov)*.5f)*1.76f/aspect)*180/pi;
    g.render(s);
    if(d.capture){
       d.capture=false;
       try{if(photo.shoot(s,aspect,smoke?fs::path(L"checks")/L"Photo.png":fs::path{}))d.note(L"正在冲印 4K 照片…",1.07f);}
       catch(...){d.note(L"保存失败，请检查图片目录");}
    }
    if(photo.pending&&photo.done){
       photo.pending=false;
       d.note(photo.error.empty()?L"已保存到「图片 / BlindSea」":L"照片保存失败，请检查图片目录",3.03f);
    }
    if(d.saveFilm){
       d.saveFilm=false;
       try{exp.launch(d.phrase);exporting=1;}
       catch(...){d.note(L"无法写入视频目录");}
    }
    if(exporting==1&&exp.done){
       exp.join();exporting=exp.stop?0:2;if(exp.stop)d.note(L"已取消导出");
    }
    if(exporting)progress();else ui.draw(d);
    g.present(!smoke);
    if(!smoke){
       POINT p;GetCursorPos(&p);
       if(WindowFromPoint(p)==window){ScreenToClient(window,&p);if(p.x>=0&&p.x<cw&&p.y>=0&&p.y<ch)cursor();}
    }
 }
 int go(){
    FramePacer pacer;
    double last=seconds();MSG msg{};
    while(!d.closing){
       while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
          if(msg.message==WM_QUIT){d.closing=true;break;}
          TranslateMessage(&msg);DispatchMessageW(&msg);
       }
       if(d.closing)break;
       if(d.toggleWindow)fullscreenSwitch();
       double now=seconds();float dt=float(now-last);last=now;
       d.step(dt,!minimized&&active&&!exporting);
       if(minimized){MsgWaitForMultipleObjects(0,nullptr,FALSE,120,QS_ALLINPUT);continue;}
       paint();
       pacer.until(now+(exporting?.056:!active?.125:.0128));
    }
    exp.cancel();exp.join();audio.close();ui.release();DestroyWindow(window);
    return 0;
 }
};
