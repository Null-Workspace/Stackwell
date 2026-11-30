#ifdef _WIN32
#include <stackwell/ui/suf/desktop_window.hpp>
#include <d2d1helper.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace stackwell::suf {
namespace {
constexpr float sidebar_width=224.0f;
constexpr float title_height=42.0f;
constexpr float header_height=126.0f;
constexpr float min_width=820.0f;
constexpr float min_height=560.0f;
const auto background=D2D1::ColorF(0x0B0F14);
const auto sidebar=D2D1::ColorF(0x15171A);
const auto surface=D2D1::ColorF(0x1B1E22);
const auto hover=D2D1::ColorF(0x262A2F);
const auto border=D2D1::ColorF(0x2B2F34);
const auto primary=D2D1::ColorF(0xECEDEF);
const auto secondary=D2D1::ColorF(0x9299A2);
std::wstring widen(const std::string& value) {
 if(value.empty()) return {};
 const int n=MultiByteToWideChar(CP_UTF8,0,value.data(),static_cast<int>(value.size()),nullptr,0);
 if(n<=0) return L"(unavailable)";
 std::wstring result(static_cast<std::size_t>(n),L'\0');
 MultiByteToWideChar(CP_UTF8,0,value.data(),static_cast<int>(value.size()),result.data(),n);
 return result;
}
}
DesktopWindow::DesktopWindow(Application& app):application_(app){}
DesktopWindow::~DesktopWindow(){discard_device_resources();}

bool DesktopWindow::create(HINSTANCE instance,int show_command) {
 instance_=instance;
 WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.style=CS_HREDRAW|CS_VREDRAW;
 wc.lpfnWndProc=window_proc; wc.hInstance=instance;
 wc.hIcon=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(101),IMAGE_ICON,32,32,LR_DEFAULTCOLOR|LR_SHARED));
 wc.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(101),IMAGE_ICON,16,16,LR_DEFAULTCOLOR|LR_SHARED));
 wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)); wc.lpszClassName=L"StackwellDesktop";
 if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
 RECT r{0,0,1120,720};
 AdjustWindowRectEx(&r,WS_POPUP|WS_THICKFRAME|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_SYSMENU,FALSE,0);
 window_=CreateWindowExW(0,wc.lpszClassName,L"Stackwell",
  WS_POPUP|WS_THICKFRAME|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_SYSMENU,
  CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,
  nullptr,nullptr,instance,this);
 if(!window_) return false;
 ShowWindow(window_,show_command); SetTimer(window_,1,1000,nullptr); UpdateWindow(window_); return true;
}
int DesktopWindow::run() {
 MSG msg{}; BOOL result=FALSE;
 while((result=GetMessageW(&msg,nullptr,0,0))>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 return result==-1?1:static_cast<int>(msg.wParam);
}
LRESULT CALLBACK DesktopWindow::window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
 auto* self=reinterpret_cast<DesktopWindow*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
 if(msg==WM_NCCREATE){auto* cs=reinterpret_cast<CREATESTRUCTW*>(lp);self=static_cast<DesktopWindow*>(cs->lpCreateParams);self->window_=hwnd;SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}
 return self?self->handle_message(msg,wp,lp):DefWindowProcW(hwnd,msg,wp,lp);
}
LRESULT DesktopWindow::handle_message(UINT msg,WPARAM wp,LPARAM lp) {
 switch(msg) {
 case WM_NCCALCSIZE: if(wp) return 0; break;
 case WM_GETMINMAXINFO:{auto* m=reinterpret_cast<MINMAXINFO*>(lp);m->ptMinTrackSize={static_cast<LONG>(min_width),static_cast<LONG>(min_height)};return 0;}
 case WM_NCHITTEST:{
  POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(window_,&p);
  RECT r{};GetClientRect(window_,&r);const LONG b=7;
  if(!IsZoomed(window_)){
   bool l=p.x<b,rr=p.x>=r.right-b,t=p.y<b,bt=p.y>=r.bottom-b;
   if(t&&l)return HTTOPLEFT;if(t&&rr)return HTTOPRIGHT;if(bt&&l)return HTBOTTOMLEFT;if(bt&&rr)return HTBOTTOMRIGHT;
   if(l)return HTLEFT;if(rr)return HTRIGHT;if(t)return HTTOP;if(bt)return HTBOTTOM;
  }
  if(p.y<static_cast<LONG>(title_height)&&p.x<r.right-132)return HTCAPTION;
  return HTCLIENT;
 }
 case WM_PAINT:{PAINTSTRUCT ps{};BeginPaint(window_,&ps);render();EndPaint(window_,&ps);return 0;}
 case WM_TIMER:if(wp==1){InvalidateRect(window_,nullptr,FALSE);return 0;}break;
 case WM_SIZE:if(target_)target_->Resize(D2D1::SizeU(LOWORD(lp),HIWORD(lp)));InvalidateRect(window_,nullptr,FALSE);return 0;
 case WM_MOUSEMOVE:{
  mouse_={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
  if(!tracking_mouse_){TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,window_,0};TrackMouseEvent(&t);tracking_mouse_=true;}
  InvalidateRect(window_,nullptr,FALSE);return 0;
 }
 case WM_MOUSELEAVE:tracking_mouse_=false;mouse_={-1,-1};InvalidateRect(window_,nullptr,FALSE);return 0;
 case WM_MOUSEWHEEL:
  if(active_plugin_page()){
   plugin_scroll_offset_=std::max(0,plugin_scroll_offset_+(GET_WHEEL_DELTA_WPARAM(wp)>0?-3:3));
   InvalidateRect(window_,nullptr,FALSE);return 0;
  }
  break;
 case WM_LBUTTONUP:{
  const float x=static_cast<float>(GET_X_LPARAM(lp)),y=static_cast<float>(GET_Y_LPARAM(lp));
  RECT r{};GetClientRect(window_,&r);
  if(y<title_height){
   if(x>r.right-44)DestroyWindow(window_);
   else if(x>r.right-88)ShowWindow(window_,IsZoomed(window_)?SW_RESTORE:SW_MAXIMIZE);
   else if(x>r.right-132)ShowWindow(window_,SW_MINIMIZE);
   return 0;
  }
  if(x<sidebar_width){
   if(y>=174&&y<222)set_page(Page::Overview);
   else if(y>=222&&y<270)set_page(Page::Plugins);
   else if(y>=270&&y<318)set_page(Page::Settings);
   return 0;
  }
  if(y>=132&&y<170){
   if(x>r.right-42){plugin_tab_offset_++;InvalidateRect(window_,nullptr,FALSE);return 0;}
   if(x>r.right-82){if(plugin_tab_offset_>0)--plugin_tab_offset_;InvalidateRect(window_,nullptr,FALSE);return 0;}
   if(x>=sidebar_width+24&&x<sidebar_width+122)set_page(Page::Overview);
   else if(x>=sidebar_width+128&&x<sidebar_width+226)set_page(Page::Plugins);
   else if(x>=sidebar_width+232&&x<sidebar_width+330)set_page(Page::Settings);
   else {
    float tab_x=sidebar_width+338;
    const auto& pages=application_.get_plugin_manager().get_pages();
    const std::size_t first=std::min(plugin_tab_offset_,pages.size());
    for(std::size_t i=first;i<pages.size();++i){
     if(tab_x+144.0f>r.right-82.0f)break;
     if(x>=tab_x&&x<tab_x+144.0f){set_plugin_page(pages[i].id);break;}
     tab_x+=150.0f;
    }
   }
   return 0;
  }
  if(const auto* selected=active_plugin_page(); selected){
   if(y>=190&&y<262&&selected->on_action){
    const std::size_t row=static_cast<std::size_t>((y-190.0f)/38.0f);
    const std::size_t column=static_cast<std::size_t>(std::max(0.0f,(x-(sidebar_width+30))/112.0f));
    const std::size_t action_index=row*4+column;
    const float action_y=192.0f+static_cast<float>(row)*38.0f;
    if(column<4&&action_index<selected->actions.size()&&
       y>=action_y&&y<action_y+32.0f){
     const float action_x=sidebar_width+30+static_cast<float>(column)*112.0f;
     if(x>=action_x&&x<action_x+104.0f){
      selected->on_action(selected->actions[action_index].id.c_str());
      plugin_scroll_offset_=0;
      InvalidateRect(window_,nullptr,FALSE);
      return 0;
     }
    }
   }
   // A process row is a tab-separated record: name, PID, CPU, memory.
   // Selecting it is routed to the plugin through its existing action callback.
   constexpr float content_top=272.0f;
   constexpr float line_height=22.0f;
   if(y>=content_top&&x>=sidebar_width+30&&selected->on_action){
    const std::size_t line_index=static_cast<std::size_t>(plugin_scroll_offset_)+
     static_cast<std::size_t>((y-content_top)/line_height);
    const char* raw=nullptr;
    try{raw=selected->get_content?selected->get_content():nullptr;}catch(...){raw=nullptr;}
    if(raw){
     std::string content(raw);
     std::size_t start=0,index=0;
     while(start<=content.size()){
      const auto end=content.find('\n',start);
      if(index==line_index){
       const std::string line=content.substr(start,end==std::string::npos?std::string::npos:end-start);
       if(line.rfind("@PROC@",0)==0){
        const std::string process_line=line.substr(6);
        const auto first=process_line.find('\t');
        const auto second=first==std::string::npos?std::string::npos:process_line.find('\t',first+1);
        if(first!=std::string::npos&&second!=std::string::npos){
         const std::string pid=process_line.substr(first+1,second-first-1);
         try{
          const auto value=std::stoul(pid);
          if(value>0){
           const std::string action="select-process:"+std::to_string(value);
           selected->on_action(action.c_str());
           InvalidateRect(window_,nullptr,FALSE);
          }
         }catch(...){}
        }
       }
       break;
      }
      if(end==std::string::npos)break;
      start=end+1;++index;
     }
    }
   }
   return 0;
  }
  return 0;
 }
 case WM_ERASEBKGND:return 1;
 case WM_DESTROY:KillTimer(window_,1);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(window_,msg,wp,lp);
}
bool DesktopWindow::create_device_resources() {
 if(target_)return true;
 if(FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2d_factory_.ReleaseAndGetAddressOf())))return false;
 if(FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(write_factory_.ReleaseAndGetAddressOf())))){discard_device_resources();return false;}
 RECT r{};GetClientRect(window_,&r);
 auto size=D2D1::SizeU(static_cast<UINT32>(std::max<LONG>(1,r.right)),static_cast<UINT32>(std::max<LONG>(1,r.bottom)));
 if(FAILED(d2d_factory_->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),D2D1::HwndRenderTargetProperties(window_,size),target_.GetAddressOf()))){discard_device_resources();return false;}
 if(FAILED(target_->CreateSolidColorBrush(primary,brush_.GetAddressOf()))){discard_device_resources();return false;}
 return true;
}
void DesktopWindow::discard_device_resources(){text_formats_.clear();brush_.Reset();target_.Reset();write_factory_.Reset();d2d_factory_.Reset();}
void DesktopWindow::fill_rect(float x,float y,float w,float h,D2D1_COLOR_F c,float radius){
 if(!target_||!brush_)return;brush_->SetColor(c);
 auto rect=D2D1::RoundedRect(D2D1::RectF(x,y,x+w,y+h),radius,radius);
 target_->FillRoundedRectangle(rect,brush_.Get());
}
void DesktopWindow::draw_text(const std::wstring& text,float x,float y,float w,float h,float size,D2D1_COLOR_F color,bool bold){
 if(!target_||!brush_||text.empty())return;
 const auto key=std::make_pair(size,bold);
 auto it=text_formats_.find(key);
 if(it==text_formats_.end()){
  Microsoft::WRL::ComPtr<IDWriteTextFormat> created;
  const HRESULT hr=write_factory_->CreateTextFormat(
   L"Segoe UI",nullptr,bold?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,
   DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"en-us",created.GetAddressOf());
  if(FAILED(hr))return;
  created->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
  it=text_formats_.emplace(key,std::move(created)).first;
 }
 brush_->SetColor(color);
 target_->DrawText(text.c_str(),static_cast<UINT32>(text.size()),it->second.Get(),D2D1::RectF(x,y,x+w,y+h),brush_.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
void DesktopWindow::render() {
 if(!create_device_resources())return;
 target_->BeginDraw();target_->Clear(background);
 RECT r{};GetClientRect(window_,&r);const float w=static_cast<float>(r.right),h=static_cast<float>(r.bottom);
 fill_rect(0,0,w,title_height,background,0);
 fill_rect(0,title_height,sidebar_width,h-title_height,sidebar,0);
 brush_->SetColor(border);
 target_->DrawLine(D2D1::Point2F(sidebar_width,title_height),D2D1::Point2F(sidebar_width,h),brush_.Get(),1);
 target_->DrawLine(D2D1::Point2F(sidebar_width,title_height+header_height-title_height),D2D1::Point2F(w,title_height+header_height-title_height),brush_.Get(),1);
 // Brand wordmark: white lettering, soft cyan glow and the supplied cyan underline.
 auto draw_wordmark=[&](float x,float y,float width,float font_size){
  const auto glow=D2D1::ColorF(0x2F99C9,0.20f);
  draw_text(L"STACKWELL",x,y,width,font_size+7.0f,font_size,glow,true);
  draw_text(L"STACKWELL",x,y+0.5f,width,font_size+7.0f,font_size,D2D1::ColorF(0x2F99C9,0.32f),true);
  draw_text(L"STACKWELL",x,y,width,font_size+7.0f,font_size,primary,true);

  // Measure the actual wordmark instead of using the wider text container.
  float underline_width=font_size*5.8f;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> measure_format;
  Microsoft::WRL::ComPtr<IDWriteTextLayout> measure_layout;
  if(SUCCEEDED(write_factory_->CreateTextFormat(
      L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,font_size,L"en-us",measure_format.GetAddressOf())) &&
     SUCCEEDED(write_factory_->CreateTextLayout(
      L"STACKWELL",9,measure_format.Get(),width,font_size+7.0f,
      measure_layout.GetAddressOf()))){
   DWRITE_TEXT_METRICS metrics{};
   if(SUCCEEDED(measure_layout->GetMetrics(&metrics)))
    underline_width=std::min(width-8.0f,metrics.width);
  }
  const float underline_y=y+font_size+5.0f;
  brush_->SetColor(D2D1::ColorF(0x2F99C9,0.16f));
  target_->DrawLine(D2D1::Point2F(x,underline_y),D2D1::Point2F(x+underline_width,underline_y),brush_.Get(),5.0f);
  brush_->SetColor(D2D1::ColorF(0x2F99C9,0.55f));
  target_->DrawLine(D2D1::Point2F(x,underline_y),D2D1::Point2F(x+underline_width,underline_y),brush_.Get(),2.0f);
 };
 draw_wordmark(18,5,132,15);
 draw_text(L"PLUGIN-FIRST HOST",sidebar_width+30,13,220,18,9,secondary,true);
 const float bx=w-132;
 for(int i=0;i<3;++i){float x=bx+i*44.0f;bool over=mouse_.x>=x&&mouse_.x<x+44&&mouse_.y>=0&&mouse_.y<title_height;if(over)fill_rect(x,5,42,32,i==2?D2D1::ColorF(0x383838):hover,4);
  brush_->SetColor(primary);
  if(i==0)target_->DrawLine(D2D1::Point2F(x+15,21),D2D1::Point2F(x+29,21),brush_.Get(),1.5f);
  if(i==1)target_->DrawRectangle(D2D1::RectF(x+15,13,x+29,27),brush_.Get(),1.5f);
  if(i==2){target_->DrawLine(D2D1::Point2F(x+16,14),D2D1::Point2F(x+28,26),brush_.Get(),1.5f);target_->DrawLine(D2D1::Point2F(x+28,14),D2D1::Point2F(x+16,26),brush_.Get(),1.5f);}
 }
 draw_wordmark(40,64,154,18);
 draw_text(L"APPLICATION HOST",41,94,160,16,9,secondary,true);
 draw_text(L"WORKSPACE",25,150,170,18,9,secondary,true);

 // Compact vector icons keep the sidebar crisp at every DPI and require no image assets.
 auto draw_nav_icon=[&](int kind,float cx,float cy,D2D1_COLOR_F color){
  brush_->SetColor(color);
  if(kind==0){
   // Overview: four balanced dashboard tiles.
   target_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx-7,cy-7,cx-1,cy-1),1.5f,1.5f),brush_.Get(),1.35f);
   target_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx+1,cy-7,cx+7,cy-1),1.5f,1.5f),brush_.Get(),1.35f);
   target_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx-7,cy+1,cx-1,cy+7),1.5f,1.5f),brush_.Get(),1.35f);
   target_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx+1,cy+1,cx+7,cy+7),1.5f,1.5f),brush_.Get(),1.35f);
  }else if(kind==1){
   // Plugins: linked module blocks.
   target_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx-7,cy-6,cx+2,cy+3),2,2),brush_.Get(),1.35f);
   target_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx-1,cy-1,cx+7,cy+7),2,2),brush_.Get(),1.35f);
   target_->DrawLine(D2D1::Point2F(cx-1,cy-1),D2D1::Point2F(cx+2,cy+2),brush_.Get(),1.35f);
  }else{
   // Settings: a simple gear-like mark.
   target_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx,cy),5.2f,5.2f),brush_.Get(),1.35f);
   target_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx,cy),1.8f,1.8f),brush_.Get(),1.35f);
   for(int a=0;a<8;++a){
    const float angle=static_cast<float>(a)*0.785398163f;
    const float x1=cx+6.0f*std::cos(angle),y1=cy+6.0f*std::sin(angle);
    const float x2=cx+8.0f*std::cos(angle),y2=cy+8.0f*std::sin(angle);
    target_->DrawLine(D2D1::Point2F(x1,y1),D2D1::Point2F(x2,y2),brush_.Get(),1.35f);
   }
  }
 };
 const struct{Page page;const wchar_t* name;float y;int icon;} nav[]={
  {Page::Overview,L"Overview",182,0},
  {Page::Plugins,L"Plugins",230,1},
  {Page::Settings,L"Settings",278,2}
 };
 for(const auto& item:nav){
  const bool active=page_==item.page;
  const bool over=mouse_.x>=12&&mouse_.x<210&&mouse_.y>=item.y-7&&mouse_.y<item.y+30;
  if(active||over)fill_rect(12,item.y-7,198,38,active?D2D1::ColorF(0x252A30):surface,7);
  if(active)fill_rect(12,item.y+2,3,20,D2D1::ColorF(0x67B8DE),1.5f);
  draw_nav_icon(item.icon,34,item.y+10,active?primary:secondary);
  draw_text(item.name,57,item.y,140,22,12,active?primary:secondary,active);
 }
 // Quiet footer separates navigation from the host status without adding clutter.
 brush_->SetColor(border);
 target_->DrawLine(D2D1::Point2F(24,h-66),D2D1::Point2F(sidebar_width-24,h-66),brush_.Get(),1.0f);
 fill_rect(25,h-48,7,7,D2D1::ColorF(0x70C99A),3.5f);
 draw_text(L"HOST READY",40,h-52,140,16,9,secondary,true);
 draw_text(widen(application_.get_config().application.version),25,h-29,170,16,9,secondary);
 const auto* selected_plugin=active_plugin_page();
 const std::wstring title=selected_plugin?widen(selected_plugin->title):
  page_==Page::Plugins?L"Plugin Manager":page_==Page::Settings?L"Settings":L"Overview";
 draw_text(title,sidebar_width+30,78,500,30,20,primary,true);
 const struct{const wchar_t* label;float x;Page page;} main_tabs[]={
  {L"Overview",sidebar_width+24,Page::Overview},
  {L"Plugins",sidebar_width+128,Page::Plugins},
  {L"Settings",sidebar_width+232,Page::Settings}
 };
 for(const auto& tab:main_tabs){
  const bool active=!selected_plugin&&page_==tab.page;
  const bool over=mouse_.x>=tab.x&&mouse_.x<tab.x+98&&mouse_.y>=132&&mouse_.y<170;
  if(active||over)fill_rect(tab.x,134,96,32,active?hover:surface,5);
  draw_text(tab.label,tab.x+12,141,80,18,10,active?primary:secondary,active);
 }
 const auto& plugin_pages=application_.get_plugin_manager().get_pages();
 plugin_tab_offset_=std::min(plugin_tab_offset_,plugin_pages.empty()?std::size_t{0}:plugin_pages.size()-1);
 float tab_x=sidebar_width+338;
 for(std::size_t i=plugin_tab_offset_;i<plugin_pages.size();++i){
  if(tab_x+144.0f>w-82.0f)break;
  const auto& item=plugin_pages[i];
  const bool active=selected_plugin&&selected_plugin->id==item.id;
  const bool over=mouse_.x>=tab_x&&mouse_.x<tab_x+144&&mouse_.y>=132&&mouse_.y<170;
  if(active||over)fill_rect(tab_x,134,144,32,active?hover:surface,5);
  draw_text(widen(item.title),tab_x+10,141,124,18,10,active?primary:secondary,active);
  tab_x+=150.0f;
 }
 if(plugin_pages.size()>1){
  const float left_arrow=w-78.0f,right_arrow=w-38.0f;
  fill_rect(left_arrow,134,34,32,mouse_.x>=left_arrow&&mouse_.x<left_arrow+34&&mouse_.y>=132&&mouse_.y<170?hover:surface,5);
  fill_rect(right_arrow,134,34,32,mouse_.x>=right_arrow&&mouse_.x<right_arrow+34&&mouse_.y>=132&&mouse_.y<170?hover:surface,5);
  draw_text(L"<",left_arrow+12,141,18,18,11,primary,true);
  draw_text(L">",right_arrow+12,141,18,18,11,primary,true);
 }
 draw_page();
 const HRESULT hr=target_->EndDraw();if(hr==D2DERR_RECREATE_TARGET)discard_device_resources();
}
void DesktopWindow::draw_page() {
 RECT r{};GetClientRect(window_,&r);const float left=sidebar_width+30,top=header_height+title_height+22,avail=std::max(120.0f,static_cast<float>(r.right)-left-30);
 if(const auto* selected=active_plugin_page()){
  for(std::size_t i=0;i<selected->actions.size();++i){
   const std::size_t row=i/4,column=i%4;
   const float action_x=left+static_cast<float>(column)*112.0f;
   const float action_y=192.0f+static_cast<float>(row)*38.0f;
   const bool over=mouse_.x>=action_x&&mouse_.x<action_x+104&&
    mouse_.y>=action_y&&mouse_.y<action_y+32;
   fill_rect(action_x,action_y,104,32,over?hover:surface,5);
   draw_text(widen(selected->actions[i].label),action_x+10,action_y+8,84,18,10,primary,true);
  }
  const char* raw=nullptr;
  try{raw=selected->get_content?selected->get_content():nullptr;}catch(...){raw=nullptr;}
  const std::string content=raw?raw:"Plugin page content unavailable.";
  std::vector<std::string> lines;
  std::size_t start=0;
  while(start<=content.size()){
   const auto end=content.find('\n',start);
   lines.push_back(content.substr(start,end==std::string::npos?std::string::npos:end-start));
   if(end==std::string::npos)break;
   start=end+1;
  }
  const float content_top=272.0f;
  const float line_height=22.0f;
  const std::size_t max_visible=static_cast<std::size_t>(std::max(1.0f,(static_cast<float>(r.bottom)-content_top-24.0f)/line_height));
  const std::size_t max_offset=lines.size()>max_visible?lines.size()-max_visible:0;
  plugin_scroll_offset_=std::min(plugin_scroll_offset_,static_cast<int>(max_offset));
  float line_y=content_top;
  std::size_t index=0,drawn=0;
  for(const auto& line:lines){
   if(index++<static_cast<std::size_t>(plugin_scroll_offset_))continue;
   if(line_y>static_cast<float>(r.bottom)-20)break;
   const bool process_row=line.rfind("@PROC@",0)==0;
   const std::string display_line=process_row?line.substr(6):line;
   const auto c1=display_line.find('\t');
   if(c1!=std::string::npos){
    const auto c2=display_line.find('\t',c1+1);
    const auto c3=c2==std::string::npos?std::string::npos:display_line.find('\t',c2+1);
    if(c2!=std::string::npos&&c3!=std::string::npos){
     const bool selected_row=process_row&&display_line.rfind("> ",0)==0;
     fill_rect(left,line_y-3,avail,line_height-1,selected_row?hover:(drawn==0?surface:D2D1::ColorF(0x141619)),3);
     draw_text(widen(display_line.substr(0,c1)),left+10,line_y,avail*0.48f,18,10,drawn==0?primary:secondary,drawn==0);
     draw_text(widen(display_line.substr(c1+1,c2-c1-1)),left+avail*0.50f,line_y,avail*0.12f,18,10,secondary,drawn==0);
     draw_text(widen(display_line.substr(c2+1,c3-c2-1)),left+avail*0.64f,line_y,avail*0.14f,18,10,secondary,drawn==0);
     draw_text(widen(display_line.substr(c3+1)),left+avail*0.80f,line_y,avail*0.18f,18,10,secondary,drawn==0);
    }else draw_text(widen(display_line),left+8,line_y,avail-16,18,10,secondary);
   }else{
    draw_text(widen(display_line),left+8,line_y,avail-16,18,10,secondary);
   }
   line_y+=line_height;++drawn;
  }
  if(lines.size()>max_visible){
   const std::wstring position=L"Lines "+std::to_wstring(plugin_scroll_offset_+1)+L"-"+
    std::to_wstring(std::min(lines.size(),static_cast<std::size_t>(plugin_scroll_offset_)+max_visible))+
    L" of "+std::to_wstring(lines.size())+L"  |  Mouse wheel to scroll";
   draw_text(position,left,static_cast<float>(r.bottom)-20,420,16,9,secondary);
  }
  return;
 }
 if(page_==Page::Overview){
  draw_text(L"Welcome to Stackwell",left,top,500,34,24,primary,true);
  draw_text(L"A clean host. Functionality comes from plugins.",left,top+40,650,22,12,secondary);
  const auto& plugins=application_.get_plugin_manager().get_plugins();
  const float gap=14,card=(avail-gap*2)/3;
  const struct{const wchar_t* label;std::wstring value;const wchar_t* note;} cards[]={
   {L"PLUGIN FILES",std::to_wstring(plugins.size()),L"Discovered in plugin directory"},
   {L"INITIALIZED",std::to_wstring(application_.get_plugin_manager().get_loaded_count()),L"Running plugin modules"},
   {L"HOST VERSION",widen(application_.get_config().application.version),L"Current Stackwell build"}
  };
  for(int i=0;i<3;++i){float x=left+i*(card+gap);fill_rect(x,top+92,card,126,surface);
   draw_text(cards[i].label,x+17,top+110,card-34,18,9,secondary,true);
   draw_text(cards[i].value,x+17,top+140,card-34,38,25,primary,true);
   draw_text(cards[i].note,x+17,top+184,card-34,20,10,secondary);
  }
  fill_rect(left,top+240,avail,116,surface);
  draw_text(L"Host status",left+18,top+258,220,22,14,primary,true);
  draw_text(L"Core initialized",left+18,top+292,260,20,11,secondary);
  draw_text(L"All product features are supplied by installed plugins.",left+18,top+320,avail-36,20,11,secondary);
 } else if(page_==Page::Plugins){
  const auto& plugins=application_.get_plugin_manager().get_plugins();
  draw_text(L"Installed modules",left,top,400,28,21,primary,true);
  draw_text(L"One plugin is one native library file in the plugins directory.",left,top+36,avail,20,11,secondary);
  float y=top+76;
  if(plugins.empty()){
   fill_rect(left,y,avail,92,surface);draw_text(L"No plugins installed",left+18,y+18,320,22,14,primary,true);
   draw_text(L"Add a plugin DLL to the configured plugins directory, then restart Stackwell.",left+18,y+49,avail-36,20,11,secondary);
  }
  for(const auto& p:plugins){
   fill_rect(left,y,avail,88,surface);
   draw_text(widen(p.name.empty()?"Unknown plugin":p.name),left+18,y+12,avail-36,22,14,primary,true);
   draw_text(widen(p.description.empty()?p.path.filename().string():p.description),left+18,y+39,avail-36,18,10,secondary);
   std::string meta="v"+p.version+"  /  "+plugin_state_to_string(p.state);
   if(!p.error.empty())meta+="  /  "+p.error;
   draw_text(widen(meta),left+18,y+62,avail-36,18,9,p.state==PluginState::Failed?D2D1::ColorF(0xB0B0B0):secondary);
   y+=98;
  }

 } else {
  draw_text(L"Host configuration",left,top,420,28,21,primary,true);
  draw_text(L"Runtime settings are stored in the config file.",left,top+36,avail,20,11,secondary);
  fill_rect(left,top+76,avail,100,surface);
  draw_text(L"Configuration",left+18,top+94,220,20,13,primary,true);
  draw_text(L"resources/config/config.json",left+18,top+126,avail-36,20,11,secondary);
  fill_rect(left,top+192,avail,100,surface);
  draw_text(L"Plugin directory",left+18,top+210,220,20,13,primary,true);
  draw_text(widen(application_.get_config().plugins.directory.string()),left+18,top+242,avail-36,20,11,secondary);
 }
}
void DesktopWindow::set_page(Page page){page_=page;selected_plugin_page_id_.clear();plugin_scroll_offset_=0;InvalidateRect(window_,nullptr,FALSE);}
void DesktopWindow::set_plugin_page(const std::string& id){selected_plugin_page_id_=id;plugin_scroll_offset_=0;InvalidateRect(window_,nullptr,FALSE);}
const stackwell::PluginPageInfo* DesktopWindow::active_plugin_page() const{
 if(selected_plugin_page_id_.empty())return nullptr;
 const auto& pages=application_.get_plugin_manager().get_pages();
 const auto found=std::find_if(pages.begin(),pages.end(),[this](const auto& page){return page.id==selected_plugin_page_id_;});
 return found==pages.end()?nullptr:&*found;
}
}
#endif
