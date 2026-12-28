#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "arbor/core/Logger.h"
#include "resources/vanilla_ui/resource_ids.h"
#include "arbor/core/PortablePaths.h"
#include "arbor/storage/Database.h"
#include "arbor/services/BrowserService.h"
#include "arbor/services/DataServices.h"
#include "arbor/ui_api/UiApiDispatcher.h"
#include "arbor/ui_pack/UiPackManager.h"
#include "arbor/rendering/InputRoutingContracts.h"
#ifdef ARBOR_WITH_CEF
#include "arbor/cef/CefRuntime.h"
#include "include/internal/cef_types.h"
#endif
#include <windows.h>
#include <windowsx.h>
#include <imm.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <memory>
#include <string>

#ifdef CreateWindow
#undef CreateWindow
#endif

namespace {
int g_toolbarHeight=76;
HWND g_host{};
arbor::rendering::InputRoutingState g_inputRouting;
arbor::rendering::InputTarget g_pointerCaptureTarget{arbor::rendering::InputTarget::None};
UINT g_mouseButtons{};
arbor::rendering::SurfaceLayout InputLayout(int width,int height){return {{1},{2},{0.0F,0.0F,static_cast<float>(std::max(1,width)),static_cast<float>(std::max(1,height))},{0.0F,static_cast<float>(g_toolbarHeight),static_cast<float>(std::max(1,width)),static_cast<float>(std::max(1,height-g_toolbarHeight))},true,true,true};}
arbor::rendering::InputTarget HitInputTarget(int x,int y){RECT client{};GetClientRect(g_host,&client);return InputLayout(client.right,client.bottom).HitTest(static_cast<float>(x),static_cast<float>(y));}

int ScaleForDpi(int value,UINT dpi){return MulDiv(value,static_cast<int>(dpi),96);}
UINT WindowDpi(HWND hwnd){const UINT dpi=GetDpiForWindow(hwnd);return dpi?dpi:96;}constexpr int kAddressId=1001;constexpr int kGoId=1002;constexpr int kBackId=1003;constexpr int kForwardId=1004;constexpr int kReloadId=1005;
HWND g_address{};WNDPROC g_oldAddressProc{};std::unique_ptr<arbor::storage::Database> g_database;std::unique_ptr<arbor::services::BrowserService> g_browser;std::unique_ptr<arbor::services::HistoryService> g_history;std::unique_ptr<arbor::services::BookmarkService> g_bookmarks;std::unique_ptr<arbor::services::SettingsService> g_settings;std::unique_ptr<arbor::services::DownloadService> g_downloads;std::unique_ptr<arbor::services::PermissionManager> g_permissions;std::unique_ptr<arbor::ui_api::UiApiDispatcher> g_uiApi;arbor::WindowId g_activeWindowId{};arbor::TabId g_activeTabId{};
std::string WideToUtf8(const std::wstring& value){if(value.empty())return{};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0,nullptr,nullptr);if(n<=0)return{};std::string out(static_cast<std::size_t>(n),'\0');WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),out.data(),n,nullptr,nullptr);return out;}
std::wstring Utf8ToWide(const std::string& value){if(value.empty())return{};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0);if(n<=0)return L"about:blank";std::wstring out(static_cast<std::size_t>(n),L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),out.data(),n);return out;}
std::filesystem::path ExecutablePath(){std::wstring b(32768,L'\0');DWORD n=GetModuleFileNameW(nullptr,b.data(),static_cast<DWORD>(b.size()));if(!n||n>=b.size())return std::filesystem::current_path()/L"Arbor.exe";b.resize(n);return b;}
void NavigateAddress(){if(!g_address||!g_browser)return;int n=GetWindowTextLengthW(g_address);std::wstring url(static_cast<std::size_t>(n)+1,L'\0');GetWindowTextW(g_address,url.data(),n+1);url.resize(n);if(url.empty())return;if(url.find(L"://")==std::wstring::npos&&url!=L"about:blank"){if(url.find(L' ')==std::wstring::npos&&url.find(L'.')!=std::wstring::npos)url=L"https://"+url;else url=L"https://www.google.com/search?q="+url;}const auto utf8=WideToUtf8(url);if(!arbor::services::IsAllowedNavigationUrl(utf8)){MessageBeep(MB_ICONWARNING);return;}if(g_activeTabId&&g_browser->Navigate(g_activeTabId,utf8)){
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::Navigate(url);
#endif
 }}
void NavigateHistory(bool back){if(!g_browser||!g_activeTabId)return;const bool ok=back?g_browser->GoBack(g_activeTabId):g_browser->GoForward(g_activeTabId);if(!ok)return;const auto* tab=g_browser->FindTab(g_activeTabId);if(!tab)return;if(g_address)SetWindowTextW(g_address,Utf8ToWide(tab->url).c_str());
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::Navigate(Utf8ToWide(tab->url));
#endif
}

LRESULT CALLBACK AddressProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){if(msg==WM_KEYDOWN&&wp==VK_RETURN){NavigateAddress();return 0;}if(msg==WM_KEYDOWN&&wp==VK_ESCAPE&&g_browser&&g_activeTabId){if(const auto* tab=g_browser->FindTab(g_activeTabId))SetWindowTextW(hwnd,Utf8ToWide(tab->url).c_str());return 0;}return CallWindowProcW(g_oldAddressProc,hwnd,msg,wp,lp);}
void ApplyCefContentEvents(){
#ifdef ARBOR_WITH_CEF
 if(!g_browser)return;
 for(const auto& event:arbor::cef::CefRuntime::DrainContentEvents()){
  if(!g_browser->ApplyContentEvent(event))continue;
  const auto* tab=g_browser->FindTab(event.binding.tabId);
  if(!tab)continue;
  if(event.kind==arbor::rendering::ContentEventKind::AddressChanged&&event.binding.tabId==g_activeTabId&&g_address)SetWindowTextW(g_address,Utf8ToWide(tab->url).c_str());
  if(event.kind==arbor::rendering::ContentEventKind::TitleChanged&&event.binding.tabId==g_activeTabId){const std::wstring title=Utf8ToWide(tab->title)+L" - Arbor";SetWindowTextW(g_host,title.c_str());}
 }
#endif
}
std::wstring ReadImeString(HIMC context,DWORD index){
    const LONG bytes=ImmGetCompositionStringW(context,index,nullptr,0);
    if(bytes<=0||bytes%static_cast<LONG>(sizeof(wchar_t))!=0)return{};
    std::wstring value(static_cast<std::size_t>(bytes)/sizeof(wchar_t),L'\0');
    const LONG copied=ImmGetCompositionStringW(context,index,value.data(),static_cast<DWORD>(bytes));
    if(copied!=bytes)return{};
    return value;
}
int CefMouseModifiers(){
    int flags=0;
    if(GetKeyState(VK_SHIFT)&0x8000)flags|=EVENTFLAG_SHIFT_DOWN;
    if(GetKeyState(VK_CONTROL)&0x8000)flags|=EVENTFLAG_CONTROL_DOWN;
    if(GetKeyState(VK_MENU)&0x8000)flags|=EVENTFLAG_ALT_DOWN;
    if(GetKeyState(VK_LBUTTON)&0x8000)flags|=EVENTFLAG_LEFT_MOUSE_BUTTON;
    if(GetKeyState(VK_MBUTTON)&0x8000)flags|=EVENTFLAG_MIDDLE_MOUSE_BUTTON;
    if(GetKeyState(VK_RBUTTON)&0x8000)flags|=EVENTFLAG_RIGHT_MOUSE_BUTTON;
    return flags;
}
LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){switch(msg){case WM_CREATE:{g_host=hwnd;g_toolbarHeight=ScaleForDpi(76,WindowDpi(hwnd));CreateWindowExW(0,L"BUTTON",L"←",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,12,16,34,34,hwnd,reinterpret_cast<HMENU>(kBackId),GetModuleHandleW(nullptr),nullptr);CreateWindowExW(0,L"BUTTON",L"→",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,50,16,34,34,hwnd,reinterpret_cast<HMENU>(kForwardId),GetModuleHandleW(nullptr),nullptr);CreateWindowExW(0,L"BUTTON",L"↻",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,88,16,34,34,hwnd,reinterpret_cast<HMENU>(kReloadId),GetModuleHandleW(nullptr),nullptr);g_address=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"https://example.com",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,130,16,700,34,hwnd,reinterpret_cast<HMENU>(kAddressId),GetModuleHandleW(nullptr),nullptr);g_oldAddressProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(g_address,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(AddressProc)));CreateWindowExW(0,L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,842,16,60,34,hwnd,reinterpret_cast<HMENU>(kGoId),GetModuleHandleW(nullptr),nullptr);CreateWindowExW(0,L"STATIC",L"Arbor 1.0.0",WS_CHILD|WS_VISIBLE,12,52,400,18,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);return 0;}case WM_COMMAND:
 if(LOWORD(wp)==kGoId){NavigateAddress();return 0;}
 if(LOWORD(wp)==kBackId){NavigateHistory(true);return 0;}
 if(LOWORD(wp)==kForwardId){NavigateHistory(false);return 0;}
 if(LOWORD(wp)==kReloadId){
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::Reload();
#endif
 return 0;}
 break;case WM_APP+41:InvalidateRect(hwnd,nullptr,FALSE);return 0;case WM_APP+42:ApplyCefContentEvents();return 0;case WM_SIZE:{int w=LOWORD(lp),h=HIWORD(lp);if(g_address){MoveWindow(g_address,130,16,std::max(100,w-220),34,TRUE);HWND go=GetDlgItem(hwnd,kGoId);if(go)MoveWindow(go,w-76,16,64,34,TRUE);}
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::Resize(std::max(1,w),std::max(1,h-g_toolbarHeight));
#endif
 return 0;}case WM_DPICHANGED:{
 const UINT dpi=HIWORD(wp);g_toolbarHeight=ScaleForDpi(76,dpi);
 const RECT* suggested=reinterpret_cast<const RECT*>(lp);
 if(suggested)SetWindowPos(hwnd,nullptr,suggested->left,suggested->top,suggested->right-suggested->left,suggested->bottom-suggested->top,SWP_NOZORDER|SWP_NOACTIVATE);
 RECT client{};GetClientRect(hwnd,&client);
 const int left=ScaleForDpi(130,dpi),top=ScaleForDpi(16,dpi),height=ScaleForDpi(34,dpi);
 const int goWidth=ScaleForDpi(64,dpi),rightMargin=ScaleForDpi(12,dpi);
 if(g_address)MoveWindow(g_address,left,top,std::max(ScaleForDpi(100,dpi),static_cast<int>(client.right)-left-goWidth-ScaleForDpi(12,dpi)),height,TRUE);
 if(HWND go=GetDlgItem(hwnd,kGoId))MoveWindow(go,client.right-goWidth-rightMargin,top,goWidth,height,TRUE);
 if(HWND back=GetDlgItem(hwnd,kBackId))MoveWindow(back,ScaleForDpi(12,dpi),top,ScaleForDpi(34,dpi),height,TRUE);
 if(HWND forward=GetDlgItem(hwnd,kForwardId))MoveWindow(forward,ScaleForDpi(50,dpi),top,ScaleForDpi(34,dpi),height,TRUE);
 if(HWND reload=GetDlgItem(hwnd,kReloadId))MoveWindow(reload,ScaleForDpi(88,dpi),top,ScaleForDpi(34,dpi),height,TRUE);
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::SetToolbarHeight(g_toolbarHeight);
 arbor::cef::CefRuntime::Resize(std::max(1,static_cast<int>(client.right)),std::max(1,static_cast<int>(client.bottom)-g_toolbarHeight));
#endif
 InvalidateRect(hwnd,nullptr,TRUE);return 0;
 }case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);RECT r;GetClientRect(hwnd,&r);FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));RECT content{0,g_toolbarHeight,r.right,r.bottom};
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::Paint(dc,0,g_toolbarHeight,r.right,r.bottom-g_toolbarHeight);
#else
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(230,230,230));DrawTextW(dc,L"CEF SDK is not configured.\n\nPlace the CEF Standard Binary Distribution in the project-local third_party/cef folder, then build with ARBOR_ENABLE_CEF=ON.", -1,&content,DT_CENTER|DT_VCENTER|DT_WORDBREAK);
#endif
 EndPaint(hwnd,&ps);return 0;}case WM_MOUSEMOVE:
#ifdef ARBOR_WITH_CEF
 {const int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);const auto target=g_pointerCaptureTarget!=arbor::rendering::InputTarget::None?g_pointerCaptureTarget:HitInputTarget(x,y);if(target!=arbor::rendering::InputTarget::None){const int localY=target==arbor::rendering::InputTarget::WebContent?y-g_toolbarHeight:y;arbor::cef::CefRuntime::MouseMove(target,x,localY,false,CefMouseModifiers());}}
#endif
 return 0;
 case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_MBUTTONDOWN:case WM_MBUTTONUP:
#ifdef ARBOR_WITH_CEF
 {const int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);const bool down=msg==WM_LBUTTONDOWN||msg==WM_MBUTTONDOWN||msg==WM_RBUTTONDOWN;const UINT buttonMask=(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP)?MK_LBUTTON:((msg==WM_MBUTTONDOWN||msg==WM_MBUTTONUP)?MK_MBUTTON:MK_RBUTTON);const int b=buttonMask==MK_LBUTTON?1:(buttonMask==MK_MBUTTON?2:3);auto target=g_pointerCaptureTarget;if(target==arbor::rendering::InputTarget::None)target=down?g_inputRouting.RoutePointer(InputLayout([&]{RECT r{};GetClientRect(hwnd,&r);return r.right;}(),[&]{RECT r{};GetClientRect(hwnd,&r);return r.bottom;}()),static_cast<float>(x),static_cast<float>(y)).target:HitInputTarget(x,y);if(target!=arbor::rendering::InputTarget::None){if(down){g_pointerCaptureTarget=target;SetCapture(hwnd);g_mouseButtons|=buttonMask;SetFocus(hwnd);arbor::cef::CefRuntime::Focus(target,true);}const int localY=target==arbor::rendering::InputTarget::WebContent?y-g_toolbarHeight:y;arbor::cef::CefRuntime::MouseButton(target,x,localY,b,down,CefMouseModifiers());if(!down){g_mouseButtons&=~buttonMask;if(g_mouseButtons==0){g_pointerCaptureTarget=arbor::rendering::InputTarget::None;if(GetCapture()==hwnd)ReleaseCapture();}}}}
#endif
 return 0;
 case WM_CAPTURECHANGED:
    g_pointerCaptureTarget=arbor::rendering::InputTarget::None;g_mouseButtons=0;return 0;
 case WM_MOUSEWHEEL:
#ifdef ARBOR_WITH_CEF
 {POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&p);RECT r{};GetClientRect(hwnd,&r);const auto target=g_inputRouting.RouteWheel(InputLayout(r.right,r.bottom),static_cast<float>(p.x),static_cast<float>(p.y)).target;if(target!=arbor::rendering::InputTarget::None){const int localY=target==arbor::rendering::InputTarget::WebContent?p.y-g_toolbarHeight:p.y;arbor::cef::CefRuntime::MouseWheel(target,p.x,localY,GET_WHEEL_DELTA_WPARAM(wp),CefMouseModifiers());}}
#endif
 return 0;
 case WM_SETFOCUS:
 return 0;
 case WM_KILLFOCUS:
#ifdef ARBOR_WITH_CEF
 if(wp!=reinterpret_cast<WPARAM>(g_address))arbor::cef::CefRuntime::Focus(g_inputRouting.FocusedTarget(),false);
#endif
 return 0;
 case WM_IME_STARTCOMPOSITION:
 return 0;
 case WM_IME_COMPOSITION:
#ifdef ARBOR_WITH_CEF
 {const auto route=g_inputRouting.RouteFocused(arbor::rendering::InputEventKind::Ime);if(route.IsRoutable()){HIMC context=ImmGetContext(hwnd);if(context){if(lp&GCS_RESULTSTR){const auto result=ReadImeString(context,GCS_RESULTSTR);if(!result.empty())arbor::cef::CefRuntime::ImeCommitText(route.target,result);}if(lp&GCS_COMPSTR){const auto composition=ReadImeString(context,GCS_COMPSTR);arbor::cef::CefRuntime::ImeSetComposition(route.target,composition);}ImmReleaseContext(hwnd,context);}}}
#endif
 return 0;
 case WM_IME_ENDCOMPOSITION:
#ifdef ARBOR_WITH_CEF
 {const auto route=g_inputRouting.RouteFocused(arbor::rendering::InputEventKind::Ime);if(route.IsRoutable())arbor::cef::CefRuntime::ImeFinishComposingText(route.target);}
#endif
 return 0;
 case WM_KEYDOWN:case WM_KEYUP:case WM_CHAR:case WM_SYSKEYDOWN:case WM_SYSKEYUP:
 if(GetFocus()==g_address&&msg==WM_KEYDOWN&&wp==VK_RETURN){NavigateAddress();return 0;}
#ifdef ARBOR_WITH_CEF
 if(GetFocus()!=g_address){const auto route=g_inputRouting.RouteFocused(msg==WM_CHAR?arbor::rendering::InputEventKind::TextInput:arbor::rendering::InputEventKind::Keyboard);if(route.IsRoutable())arbor::cef::CefRuntime::Key(route.target,msg,wp,lp,CefMouseModifiers());}
#endif
 return 0;case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(hwnd,msg,wp,lp);}
}
int RunArborApplication(HINSTANCE instance,int show,void* sandboxInfo){
 const auto startupStarted=std::chrono::steady_clock::now();
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
#ifdef ARBOR_WITH_CEF
 const int subprocess=arbor::cef::CefRuntime::ExecuteSubprocess(instance,sandboxInfo);if(subprocess>=0)return subprocess;
#endif
 const auto paths=arbor::PortablePaths::FromExecutable(ExecutablePath());std::error_code ec;std::filesystem::create_directories(paths.dataDirectory,ec);std::filesystem::create_directories(paths.profilesDirectory,ec);std::filesystem::create_directories(paths.uiPacksDirectory,ec);std::filesystem::create_directories(paths.logsDirectory,ec);std::filesystem::create_directories(paths.temporaryDirectory,ec);
 arbor::Logger::Instance().Open(paths.logsDirectory/"arbor.log");arbor::Logger::Instance().Write(arbor::LogLevel::Info,"Arbor 1.0.0 starting in Portable Mode.");
 arbor::Logger::Instance().Write(arbor::LogLevel::Info,"startup.portable_directories_ready_ms="+std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-startupStarted).count()));
 g_database=std::make_unique<arbor::storage::Database>();if(!g_database->Open(paths.dataDirectory/"arbor.db")||!arbor::storage::InitializeSchema(*g_database)){arbor::Logger::Instance().Write(arbor::LogLevel::Error,"Database initialization failed.");MessageBoxW(nullptr,L"Arbor could not initialize its local database.",L"Arbor startup error",MB_OK|MB_ICONERROR);return 1;}
 g_browser=std::make_unique<arbor::services::BrowserService>(*g_database);g_history=std::make_unique<arbor::services::HistoryService>(*g_database);g_bookmarks=std::make_unique<arbor::services::BookmarkService>(*g_database);g_settings=std::make_unique<arbor::services::SettingsService>(*g_database);g_downloads=std::make_unique<arbor::services::DownloadService>(*g_database);g_permissions=std::make_unique<arbor::services::PermissionManager>(*g_database);if(!g_browser->Initialize()){MessageBoxW(nullptr,L"Arbor could not restore browser state.",L"Arbor startup error",MB_OK|MB_ICONERROR);return 1;}
 arbor::Logger::Instance().Write(arbor::LogLevel::Info,"startup.core_ready_ms="+std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-startupStarted).count()));g_browser->SetPrivateSessionClosedCallback([](std::uint64_t session){if(g_downloads)g_downloads->ClearPrivateSession(session);if(g_permissions)g_permissions->ClearPrivateSession(session);});g_uiApi=std::make_unique<arbor::ui_api::UiApiDispatcher>(*g_browser,*g_history,*g_bookmarks,*g_settings,*g_downloads,*g_permissions);auto profiles=g_browser->Profiles();if(profiles.empty())return 1;if(g_browser->Windows().empty()){auto w=g_browser->CreateWindow(profiles.front().id);if(w)g_browser->CreateTab(w->id,"https://example.com");}else{auto existing=g_browser->Windows().front();if(g_browser->TabsForWindow(existing.id).empty())g_browser->CreateTab(existing.id,"https://example.com");}
 WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=WindowProc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(IDI_ARBOR_ICON),IMAGE_ICON,GetSystemMetrics(SM_CXICON),GetSystemMetrics(SM_CYICON),LR_DEFAULTCOLOR));wc.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(IDI_ARBOR_ICON),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR));wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));wc.lpszClassName=L"ArborMainWindow";if(!RegisterClassExW(&wc)){MessageBoxW(nullptr,L"Could not register Arbor window class.",L"Arbor",MB_OK|MB_ICONERROR);return 1;}
 HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"Arbor 1.0.0",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1200,800,nullptr,nullptr,instance,nullptr);if(!hwnd)return 1;ShowWindow(hwnd,show);UpdateWindow(hwnd);
#ifdef ARBOR_WITH_CEF
 std::filesystem::path cache=paths.profilesDirectory/L"1"/L"cef-cache";arbor::ui_api::UiCallContext uiContext;auto windows=g_browser->Windows();std::wstring initialUrl=L"https://example.com";arbor::BrowserId initialBrowserId{};if(!windows.empty()){g_activeWindowId=windows.front().id;g_activeTabId=windows.front().activeTabId;uiContext.profileId=static_cast<std::int64_t>(windows.front().profileId);uiContext.windowId=windows.front().id;auto profile=std::find_if(profiles.begin(),profiles.end(),[&](const auto& p){return p.id==windows.front().profileId;});if(profile!=profiles.end())cache=paths.applicationDirectory/std::filesystem::path(profile->storagePath)/L"cef-cache";uiContext.privateMode=windows.front().mode==arbor::BrowsingMode::Private;uiContext.privateSessionId=windows.front().privateSessionId;auto tabs=g_browser->TabsForWindow(windows.front().id);auto active=std::find_if(tabs.begin(),tabs.end(),[&](const auto& t){return t.id==windows.front().activeTabId;});if(active!=tabs.end()){initialUrl=Utf8ToWide(active->url);initialBrowserId=active->browserId;}if(g_address)SetWindowTextW(g_address,initialUrl.c_str());}arbor::ui_pack::UiPackManager packManager(paths.uiPacksDirectory,*g_database);auto activePack=packManager.Active();std::filesystem::path uiRoot=paths.applicationDirectory/L"resources"/L"vanilla_ui";std::string uiEntry="index.html";std::filesystem::create_directories(cache,ec);if(activePack){uiRoot=activePack->directory;uiEntry=activePack->manifest.entry;uiContext.permissions=activePack->grantedPermissions;}else{uiContext.permissions={"tabs.read","tabs.create","tabs.close","tabs.reorder","navigation.control","history.read","history.clear","bookmarks.read","bookmarks.write","downloads.read","settings.read","settings.write","permissions.read","permissions.manage"};}if(!arbor::cef::CefRuntime::Initialize(instance,hwnd,cache.wstring(),initialUrl,(paths.logsDirectory/L"cef.log").wstring(),sandboxInfo,g_uiApi.get(),uiContext,uiRoot,uiEntry,g_activeTabId,initialBrowserId)){MessageBoxW(hwnd,L"CEF initialization failed. Check the bundled CEF runtime files.",L"Arbor",MB_OK|MB_ICONERROR);DestroyWindow(hwnd);return 1;}arbor::Logger::Instance().Write(arbor::LogLevel::Info,"startup.cef_initialized_ms="+std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-startupStarted).count()));RECT client;GetClientRect(hwnd,&client);arbor::cef::CefRuntime::SetToolbarHeight(g_toolbarHeight);arbor::cef::CefRuntime::Resize(client.right,client.bottom-g_toolbarHeight);
#endif
 MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
#ifdef ARBOR_WITH_CEF
 arbor::cef::CefRuntime::Shutdown();
#endif
 g_browser.reset();g_uiApi.reset();g_history.reset();g_bookmarks.reset();g_settings.reset();g_downloads.reset();g_permissions.reset();g_database.reset();arbor::Logger::Instance().Write(arbor::LogLevel::Info,"Arbor shutdown.");arbor::Logger::Instance().Close();return static_cast<int>(msg.wParam);
}

#ifdef ARBOR_WITH_CEF
#include "include/cef_sandbox_win.h"
extern "C" __declspec(dllexport) int RunWinMain(HINSTANCE instance,LPWSTR,int show,void* sandboxInfo,cef_version_info_t*){return RunArborApplication(instance,show,sandboxInfo);}
#else
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){return RunArborApplication(instance,show,nullptr);}
#endif
