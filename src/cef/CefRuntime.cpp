#include "arbor/cef/CefRuntime.h"
#ifdef ARBOR_WITH_CEF
#include "include/cef_app.h"
#include "include/cef_client.h"
#include "include/cef_display_handler.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_render_handler.h"
#include "include/cef_request_context.h"
#include "include/cef_scheme.h"
#include "include/cef_resource_handler.h"
#include "include/cef_request.h"
#include "include/cef_response.h"
#include "include/cef_parser.h"
#include "resources/vanilla_ui/resource_ids.h"
#include "include/cef_task.h"
#include "include/cef_request_handler.h"
#include "include/cef_render_process_handler.h"
#include "include/wrapper/cef_message_router.h"
#include "include/cef_v8.h"
#include "include/cef_browser.h"
#include <d3d11_1.h>
#include <wrl/client.h>
#include <iterator>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <mutex>
#include <vector>
#include <fstream>
#include <filesystem>
#include <optional>
#include <string_view>
#include <cctype>
#include <cwctype>
#include <functional>
#include <memory>

namespace arbor::cef { namespace {
constexpr UINT kPaintMessage=WM_APP+41;
class Runtime;
Runtime* g_runtime=nullptr;

class LambdaTask final:public CefTask{public:explicit LambdaTask(std::function<void()> fn):fn_(std::move(fn)){}void Execute()override{fn_();}private:std::function<void()> fn_;IMPLEMENT_REFCOUNTING(LambdaTask);};
void PostToCefUi(std::function<void()> fn){CefPostTask(TID_UI,new LambdaTask(std::move(fn)));}



std::optional<std::string> EmbeddedVanilla(std::string_view path){int id=0;if(path=="index.html")id=IDR_VANILLA_INDEX;else if(path=="styles/shell.css")id=IDR_VANILLA_CSS;else if(path=="scripts/shell.js")id=IDR_VANILLA_JS;else if(path=="manifest.json")id=IDR_VANILLA_MANIFEST;else return{};HMODULE module=GetModuleHandleW(L"Arbor.dll");if(!module)module=GetModuleHandleW(nullptr);HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);if(!resource)return{};HGLOBAL loaded=LoadResource(module,resource);if(!loaded)return{};const DWORD size=SizeofResource(module,resource);const void* bytes=LockResource(loaded);if(!bytes&&size)return{};return std::string(static_cast<const char*>(bytes),size);}
bool IsUiOriginUrl(std::string_view url){return url=="arbor-ui://app"||url.starts_with("arbor-ui://app/");}
std::string MimeType(const std::filesystem::path& path){auto e=path.extension().wstring();std::transform(e.begin(),e.end(),e.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});if(e==L".html"||e==L".htm")return "text/html; charset=utf-8";if(e==L".js")return "text/javascript; charset=utf-8";if(e==L".css")return "text/css; charset=utf-8";if(e==L".json")return "application/json; charset=utf-8";if(e==L".svg")return "image/svg+xml";if(e==L".png")return "image/png";if(e==L".jpg"||e==L".jpeg")return "image/jpeg";if(e==L".woff2")return "font/woff2";return "application/octet-stream";}
class UiResourceHandler final:public CefResourceHandler{
public:explicit UiResourceHandler(std::filesystem::path root,std::string entry):root_(std::move(root)),entry_(std::move(entry)){}
 bool ProcessRequest(CefRefPtr<CefRequest> request,CefRefPtr<CefCallback> callback)override{CefURLParts parts;if(!CefParseURL(request->GetURL(),parts)){status_=404;callback->Continue();return true;}std::string path=CefString(&parts.path).ToString();if(path.empty()||path=="/")path="/"+entry_;if(path.front()=='/')path.erase(path.begin());std::string decoded;for(std::size_t i=0;i<path.size();++i){if(path[i]=='%'&&i+2<path.size()){auto hex=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;};int a=hex(path[i+1]),b=hex(path[i+2]);if(a<0||b<0){status_=400;callback->Continue();return true;}decoded.push_back(static_cast<char>((a<<4)|b));i+=2;}else decoded.push_back(path[i]);}if(decoded.find('\0')!=std::string::npos||decoded.find('\\')!=std::string::npos){status_=400;callback->Continue();return true;}std::u8string encoded;encoded.reserve(decoded.size());for(unsigned char c:decoded)encoded.push_back(static_cast<char8_t>(c));std::filesystem::path rel(encoded);if(rel.is_absolute()||rel.has_root_name()||rel.has_root_directory()||decoded.find(':')!=std::string::npos){status_=400;callback->Continue();return true;}for(const auto& part:rel)if(part==".."||part=="."){status_=400;callback->Continue();return true;}std::error_code rootError,fileError;auto canonicalRoot=std::filesystem::weakly_canonical(root_,rootError);auto file=std::filesystem::weakly_canonical(root_/rel,fileError);auto relative=file.lexically_relative(canonicalRoot);if(rootError||fileError||relative.empty()||relative.is_absolute()||*relative.begin()==".."){status_=404;callback->Continue();return true;}filePath_=file;if(std::filesystem::is_regular_file(filePath_)){std::error_code sizeError;const auto fileSize=std::filesystem::file_size(filePath_,sizeError);if(sizeError||fileSize>16*1024*1024){status_=413;callback->Continue();return true;}std::ifstream f(filePath_,std::ios::binary);if(!f){status_=404;callback->Continue();return true;}body_.assign(std::istreambuf_iterator<char>(f),{});}else{auto embedded=EmbeddedVanilla(decoded);if(embedded)body_=std::move(*embedded);}if(body_.empty()){status_=404;}else if(body_.size()>16*1024*1024){body_.clear();status_=413;}else status_=200;callback->Continue();return true;}
 void GetResponseHeaders(CefRefPtr<CefResponse> response,std::int64_t& length,CefString&)override{response->SetStatus(status_);response->SetMimeType(status_==200?MimeType(filePath_):"text/plain; charset=utf-8");response->SetHeaderByName("X-Content-Type-Options","nosniff",true);response->SetHeaderByName("Content-Security-Policy","default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self' data:; font-src 'self'; connect-src 'none'; object-src 'none'; base-uri 'none'; form-action 'none'; frame-src https: http:",true);length=static_cast<std::int64_t>(body_.size());}
 bool ReadResponse(void* data,int bytes,int& read,CefRefPtr<CefCallback>)override{read=0;if(offset_>=body_.size()||bytes<=0)return false;auto n=std::min<std::size_t>(static_cast<std::size_t>(bytes),body_.size()-offset_);std::memcpy(data,body_.data()+offset_,n);offset_+=n;read=static_cast<int>(n);return true;}
 void Cancel()override{body_.clear();offset_=0;}
private:std::filesystem::path root_,filePath_;std::string entry_,body_;std::size_t offset_{};int status_{404};IMPLEMENT_REFCOUNTING(UiResourceHandler);
};
class UiSchemeFactory final:public CefSchemeHandlerFactory{public:UiSchemeFactory(std::filesystem::path root,std::string entry):root_(std::move(root)),entry_(std::move(entry)){}CefRefPtr<CefResourceHandler> Create(CefRefPtr<CefBrowser>,CefRefPtr<CefFrame>,const CefString&,CefRefPtr<CefRequest>)override{return new UiResourceHandler(root_,entry_);}private:std::filesystem::path root_;std::string entry_;IMPLEMENT_REFCOUNTING(UiSchemeFactory);};

class UiQueryHandler final:public CefMessageRouterBrowserSide::Handler{public:explicit UiQueryHandler(Runtime* runtime):runtime_(runtime){}bool OnQuery(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,int64_t queryId,const CefString& request,bool persistent,CefRefPtr<Callback> callback)override;private:Runtime* runtime_;};
class ArborClient final:public CefClient,public CefLifeSpanHandler,public CefLoadHandler,public CefDisplayHandler,public CefRenderHandler,public CefRequestHandler {
public: explicit ArborClient(Runtime* runtime):runtime_(runtime){}
 CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler()override{return this;} CefRefPtr<CefLoadHandler> GetLoadHandler()override{return this;} CefRefPtr<CefDisplayHandler> GetDisplayHandler()override{return this;} CefRefPtr<CefRenderHandler> GetRenderHandler()override{return this;} CefRefPtr<CefRequestHandler> GetRequestHandler()override{return this;}
 void OnAfterCreated(CefRefPtr<CefBrowser> browser)override; void OnBeforeClose(CefRefPtr<CefBrowser> browser)override;
 void OnLoadEnd(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,int statusCode)override;
 void OnTitleChange(CefRefPtr<CefBrowser> browser,const CefString& title)override;
 void GetViewRect(CefRefPtr<CefBrowser> browser,CefRect& rect)override;
 void OnPaint(CefRefPtr<CefBrowser> browser,PaintElementType type,const RectList& dirtyRects,const void* buffer,int width,int height)override;
 void OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,PaintElementType type,const RectList& dirtyRects,const CefAcceleratedPaintInfo& info)override;
 bool OnBeforeBrowse(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefRefPtr<CefRequest> request,bool userGesture,bool isRedirect)override;
 bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefProcessId sourceProcess,CefRefPtr<CefProcessMessage> message)override;
 void OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser,TerminationStatus status,int errorCode,const CefString& errorString)override;
private:Runtime* runtime_;IMPLEMENT_REFCOUNTING(ArborClient);
};
class ArborApp final:public CefApp,public CefBrowserProcessHandler,public CefRenderProcessHandler {
public:explicit ArborApp(Runtime* r):runtime_(r){CefMessageRouterConfig config;rendererRouter_=CefMessageRouterRendererSide::Create(config);} CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler()override{return this;} CefRefPtr<CefRenderProcessHandler> GetRenderProcessHandler()override{return this;}void OnContextInitialized()override;void OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar)override;
 void OnContextCreated(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefRefPtr<CefV8Context> context)override;void OnContextReleased(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefRefPtr<CefV8Context> context)override;bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefProcessId sourceProcess,CefRefPtr<CefProcessMessage> message)override;
private:Runtime* runtime_;CefRefPtr<CefMessageRouterRendererSide> rendererRouter_;IMPLEMENT_REFCOUNTING(ArborApp);
};
class Runtime {
public:
 HWND host{};Microsoft::WRL::ComPtr<ID3D11Device> d3dDevice;Microsoft::WRL::ComPtr<ID3D11Device1> d3dDevice1;Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3dContext;Microsoft::WRL::ComPtr<ID3D11Texture2D> ownedTexture;Microsoft::WRL::ComPtr<ID3D11Texture2D> stagingTexture;bool acceleratedAvailable{};CefRefPtr<CefBrowser> browser;CefRefPtr<ArborClient> client;CefRefPtr<CefRequestContext> requestContext;std::mutex mutex;std::condition_variable closedCv;std::vector<unsigned char> pixels;int viewWidth{},viewHeight{},paintWidth{},paintHeight{};bool initialized{},closed{false};std::wstring startUrl;std::wstring cachePath;std::wstring logPath;std::filesystem::path uiRoot;std::string uiEntry{"index.html"};ui_api::UiApiDispatcher* dispatcher{};ui_api::UiCallContext uiContext;CefRefPtr<CefMessageRouterBrowserSide> messageRouter;std::unique_ptr<UiQueryHandler> messageHandler;
 bool InitializeD3D(){D3D_FEATURE_LEVEL obtained{};const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};const HRESULT hr=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,static_cast<UINT>(std::size(levels)),D3D11_SDK_VERSION,&d3dDevice,&obtained,&d3dContext);if(FAILED(hr)||FAILED(d3dDevice.As(&d3dDevice1))){d3dContext.Reset();d3dDevice1.Reset();d3dDevice.Reset();return false;}return true;}
 void SetAcceleratedPaint(HANDLE sharedHandle){if(!sharedHandle||!acceleratedAvailable)return;bool notify=false;{std::scoped_lock l(mutex);Microsoft::WRL::ComPtr<ID3D11Texture2D> source;if(FAILED(d3dDevice1->OpenSharedResource1(sharedHandle,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(source.GetAddressOf()))))return;D3D11_TEXTURE2D_DESC desc{};source->GetDesc(&desc);if(desc.Width==0||desc.Height==0||static_cast<std::uint64_t>(desc.Width)*desc.Height>100000000ULL)return;if(desc.Format!=DXGI_FORMAT_B8G8R8A8_UNORM&&desc.Format!=DXGI_FORMAT_B8G8R8A8_UNORM_SRGB&&desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM&&desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)return;D3D11_TEXTURE2D_DESC ownedDesc=desc;ownedDesc.Usage=D3D11_USAGE_DEFAULT;ownedDesc.BindFlags=0;ownedDesc.CPUAccessFlags=0;ownedDesc.MiscFlags=0;if(!ownedTexture){if(FAILED(d3dDevice->CreateTexture2D(&ownedDesc,nullptr,&ownedTexture)))return;}else{D3D11_TEXTURE2D_DESC current{};ownedTexture->GetDesc(&current);if(current.Width!=desc.Width||current.Height!=desc.Height||current.Format!=desc.Format){ownedTexture.Reset();stagingTexture.Reset();if(FAILED(d3dDevice->CreateTexture2D(&ownedDesc,nullptr,&ownedTexture)))return;}}D3D11_TEXTURE2D_DESC readbackDesc=desc;readbackDesc.Usage=D3D11_USAGE_STAGING;readbackDesc.BindFlags=0;readbackDesc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;readbackDesc.MiscFlags=0;if(!stagingTexture){if(FAILED(d3dDevice->CreateTexture2D(&readbackDesc,nullptr,&stagingTexture)))return;}else{D3D11_TEXTURE2D_DESC current{};stagingTexture->GetDesc(&current);if(current.Width!=desc.Width||current.Height!=desc.Height||current.Format!=desc.Format){stagingTexture.Reset();if(FAILED(d3dDevice->CreateTexture2D(&readbackDesc,nullptr,&stagingTexture)))return;}}d3dContext->CopyResource(ownedTexture.Get(),source.Get());d3dContext->CopyResource(stagingTexture.Get(),ownedTexture.Get());D3D11_MAPPED_SUBRESOURCE mapped{};if(FAILED(d3dContext->Map(stagingTexture.Get(),0,D3D11_MAP_READ,0,&mapped)))return;const std::size_t rowBytes=static_cast<std::size_t>(desc.Width)*4;pixels.resize(rowBytes*desc.Height);for(UINT y=0;y<desc.Height;++y){const auto* row=static_cast<const unsigned char*>(mapped.pData)+static_cast<std::size_t>(y)*mapped.RowPitch;auto* dst=pixels.data()+static_cast<std::size_t>(y)*rowBytes;if(desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM||desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB){for(UINT x=0;x<desc.Width;++x){dst[x*4]=row[x*4+2];dst[x*4+1]=row[x*4+1];dst[x*4+2]=row[x*4];dst[x*4+3]=row[x*4+3];}}else std::memcpy(dst,row,rowBytes);}d3dContext->Unmap(stagingTexture.Get(),0);paintWidth=static_cast<int>(desc.Width);paintHeight=static_cast<int>(desc.Height);notify=true;}if(notify)PostMessageW(host,kPaintMessage,0,0);}
 void CreateBrowser(){CefWindowInfo wi;wi.SetAsWindowless(host);wi.shared_texture_enabled=acceleratedAvailable?1:0;CefBrowserSettings bs;bs.windowless_frame_rate=60;CefRequestContextSettings rs;if(!uiContext.privateMode)CefString(&rs.cache_path)=cachePath;requestContext=CefRequestContext::CreateContext(rs,nullptr);client=new ArborClient(this);CefBrowserHost::CreateBrowser(wi,client,CefString(startUrl),bs,nullptr,requestContext);}
 void OnCreated(CefRefPtr<CefBrowser> b){std::scoped_lock l(mutex);browser=b;closed=false;}
 void OnClosed(){std::scoped_lock l(mutex);browser=nullptr;closed=true;closedCv.notify_all();}
 void SetPaint(const void* data,int w,int h){if(w<=0||h<=0||static_cast<std::uint64_t>(w)*static_cast<std::uint64_t>(h)>100000000)return;{std::scoped_lock l(mutex);paintWidth=w;paintHeight=h;pixels.resize(static_cast<std::size_t>(w)*static_cast<std::size_t>(h)*4);std::memcpy(pixels.data(),data,pixels.size());}PostMessageW(host,kPaintMessage,0,0);}
 void Draw(HDC dc,int x,int y,int w,int h){std::scoped_lock l(mutex);if(pixels.empty()||paintWidth<=0||paintHeight<=0)return;BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=paintWidth;bmi.bmiHeader.biHeight=-paintHeight;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;StretchDIBits(dc,x,y,w,h,0,0,paintWidth,paintHeight,pixels.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);}
};
void ArborClient::OnAfterCreated(CefRefPtr<CefBrowser> b){runtime_->OnCreated(b);CefMessageRouterConfig config;runtime_->messageRouter=CefMessageRouterBrowserSide::Create(config);runtime_->messageHandler=std::make_unique<UiQueryHandler>(runtime_);runtime_->messageRouter->AddHandler(runtime_->messageHandler.get(),true);}
void ArborClient::OnBeforeClose(CefRefPtr<CefBrowser> b){if(runtime_->messageRouter){runtime_->messageRouter->OnBeforeClose(b);runtime_->messageRouter->RemoveHandler(runtime_->messageHandler.get());runtime_->messageHandler.reset();runtime_->messageRouter=nullptr;}runtime_->OnClosed();}
void ArborClient::OnLoadEnd(CefRefPtr<CefBrowser>,CefRefPtr<CefFrame>,int){}void ArborClient::OnTitleChange(CefRefPtr<CefBrowser>,const CefString&){}
void ArborClient::GetViewRect(CefRefPtr<CefBrowser>,CefRect& r){std::scoped_lock l(runtime_->mutex);r=CefRect(0,0,std::max(1,runtime_->viewWidth),std::max(1,runtime_->viewHeight));}
void ArborClient::OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList&,const void* buffer,int w,int h){if(type==PET_VIEW)runtime_->SetPaint(buffer,w,h);}
void ArborClient::OnAcceleratedPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList&,const CefAcceleratedPaintInfo& info){if(type==PET_VIEW)runtime_->SetAcceleratedPaint(info.shared_texture_handle);}
bool ArborClient::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefRefPtr<CefRequest>,bool,bool){if(runtime_->messageRouter)runtime_->messageRouter->OnBeforeBrowse(browser,frame);return false;}
bool ArborClient::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefProcessId source,CefRefPtr<CefProcessMessage> message){return runtime_->messageRouter&&runtime_->messageRouter->OnProcessMessageReceived(browser,frame,source,message);}
void ArborClient::OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser,TerminationStatus,int,const CefString&){if(runtime_->messageRouter)runtime_->messageRouter->OnRenderProcessTerminated(browser);}
bool UiQueryHandler::OnQuery(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,int64_t,const CefString& request,bool persistent,CefRefPtr<Callback> callback){if(persistent){callback->Failure(400,"Persistent UI API queries are not supported");return true;}const auto url=frame->GetURL().ToString();if(!frame->IsMain()||browser->GetMainFrame()->GetIdentifier()!=frame->GetIdentifier()||!IsUiOriginUrl(url))return false;if(!runtime_->dispatcher){callback->Failure(500,"Arbor UI API is unavailable");return true;}auto context=runtime_->uiContext;context.trustedUiFrame=true;context.mainFrame=true;context.origin="arbor-ui://app";const auto response=runtime_->dispatcher->Dispatch(request.ToString(),context);callback->Success(response);auto responseParsed=json::Parse(response);if(!responseParsed||!responseParsed.value.Get("ok").AsBool())return true;auto parsed=json::Parse(request.ToString());if(parsed){const auto type=parsed.value.Get("type").AsString();std::string event;if(type.starts_with("tabs."))event="tabs.changed";else if(type.starts_with("navigation."))event="navigation.changed";if(!event.empty()){const auto js="window.dispatchEvent(new CustomEvent('arbor:event',{detail:{type:'"+event+"',payload:{}}}));";frame->ExecuteJavaScript(js,frame->GetURL(),0);}}return true;}
void ArborApp::OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar){registrar->AddCustomScheme("arbor-ui",CEF_SCHEME_OPTION_STANDARD|CEF_SCHEME_OPTION_SECURE|CEF_SCHEME_OPTION_CORS_ENABLED|CEF_SCHEME_OPTION_FETCH_ENABLED|CEF_SCHEME_OPTION_DISPLAY_ISOLATED);}
void ArborApp::OnContextInitialized(){CefRegisterSchemeHandlerFactory("arbor-ui","app",new UiSchemeFactory(runtime_->uiRoot,runtime_->uiEntry));runtime_->CreateBrowser();}
void ArborApp::OnContextCreated(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefRefPtr<CefV8Context> context){rendererRouter_->OnContextCreated(browser,frame,context);const auto url=frame->GetURL().ToString();if(!frame->IsMain()||!IsUiOriginUrl(url))return;const std::string script=R"JS((()=>{let next=0;const listeners=new Map();const request=(type,payload={})=>new Promise((resolve,reject)=>{const requestId=String(++next);window.cefQuery({request:JSON.stringify({type,requestId,payload}),persistent:false,onSuccess:raw=>{try{const result=JSON.parse(raw);if(result.ok)resolve(result.data);else{const error=new Error(result.error?.message||'Arbor API error');error.code=result.error?.code;reject(error);}}catch(e){reject(e);}},onFailure:(code,message)=>{const error=new Error(message);error.code=code;reject(error);}});});window.arbor={request,on:(name,fn)=>{if(!listeners.has(name))listeners.set(name,new Set());listeners.get(name).add(fn);return()=>listeners.get(name)?.delete(fn);},currentWindowId:async()=> (await request('window.current')).windowId,getWindowMode:async()=> (await request('window.current')).mode};window.addEventListener('arbor:event',event=>{for(const fn of listeners.get(event.detail?.type)||[])fn(event.detail.payload);});})();)JS";frame->ExecuteJavaScript(script,frame->GetURL(),0);}
void ArborApp::OnContextReleased(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefRefPtr<CefV8Context> context){rendererRouter_->OnContextReleased(browser,frame,context);}
bool ArborApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,CefRefPtr<CefFrame> frame,CefProcessId source,CefRefPtr<CefProcessMessage> message){return rendererRouter_->OnProcessMessageReceived(browser,frame,source,message);}
Runtime& R(){static Runtime r;return r;}
}
int CefRuntime::ExecuteSubprocess(HINSTANCE instance,void* sandboxInfo){CefMainArgs args(instance);CefRefPtr<ArborApp> app=new ArborApp(&R());return CefExecuteProcess(args,app,sandboxInfo);}
bool CefRuntime::Initialize(HINSTANCE instance,HWND host,const std::wstring& cachePath,const std::wstring& initialUrl,const std::wstring& logPath,void* sandboxInfo,ui_api::UiApiDispatcher* dispatcher,const ui_api::UiCallContext& uiContext,const std::filesystem::path& uiRoot,const std::string& uiEntry){auto& r=R();r.host=host;r.cachePath=cachePath;r.logPath=logPath;r.startUrl=initialUrl;r.dispatcher=dispatcher;r.uiContext=uiContext;r.uiRoot=uiRoot;r.uiEntry=uiEntry;r.acceleratedAvailable=r.InitializeD3D();CefMainArgs args(instance);CefSettings settings;settings.multi_threaded_message_loop=true;settings.windowless_rendering_enabled=true;settings.no_sandbox=false;settings.external_message_pump=false;CefString(&settings.browser_subprocess_path)=L"";if(!uiContext.privateMode&&!logPath.empty())CefString(&settings.log_file)=logPath;else settings.log_severity=LOGSEVERITY_DISABLE;CefRefPtr<ArborApp> app=new ArborApp(&r);r.initialized=CefInitialize(args,settings,app,sandboxInfo);return r.initialized;}
void CefRuntime::Shutdown(){auto& r=R();if(!r.initialized)return;CefRefPtr<CefBrowser> b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b){PostToCefUi([b]{b->GetHost()->CloseBrowser(true);});std::unique_lock l(r.mutex);r.closedCv.wait_for(l,std::chrono::seconds(10),[&]{return r.closed;});}CefShutdown();r.initialized=false;}
bool CefRuntime::IsInitialized(){return R().initialized;}
void CefRuntime::Navigate(const std::wstring& url){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b)PostToCefUi([b,url]{b->GetMainFrame()->LoadURL(url);});}
void CefRuntime::Reload(){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b)PostToCefUi([b]{b->Reload();});}
void CefRuntime::Resize(int w,int h){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);r.viewWidth=std::max(1,w);r.viewHeight=std::max(1,h);b=r.browser;}if(b)PostToCefUi([b]{b->GetHost()->WasResized();});}
void CefRuntime::Paint(HDC dc,int x,int y,int w,int h){R().Draw(dc,x,y,w,h);}
void CefRuntime::MouseMove(int x,int y,bool leave){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b)PostToCefUi([b,x,y,leave]{CefMouseEvent e;e.x=x;e.y=y;b->GetHost()->SendMouseMoveEvent(e,leave);});}
void CefRuntime::MouseButton(int x,int y,int button,bool down,int modifiers){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b)PostToCefUi([b,x,y,button,down,modifiers]{CefMouseEvent e;e.x=x;e.y=y;e.modifiers=modifiers;CefBrowserHost::MouseButtonType t=button==2?MBT_MIDDLE:(button==3?MBT_RIGHT:MBT_LEFT);b->GetHost()->SendMouseClickEvent(e,t,!down,1);});}
void CefRuntime::MouseWheel(int x,int y,int delta,int modifiers){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b)PostToCefUi([b,x,y,delta,modifiers]{CefMouseEvent e;e.x=x;e.y=y;e.modifiers=modifiers;b->GetHost()->SendMouseWheelEvent(e,0,delta);});}
void CefRuntime::Focus(bool focused){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(b)PostToCefUi([b,focused]{b->GetHost()->SetFocus(focused);});}
void CefRuntime::Key(UINT message,WPARAM key,LPARAM data){auto& r=R();CefRefPtr<CefBrowser>b;{std::scoped_lock l(r.mutex);b=r.browser;}if(!b)return;PostToCefUi([b,message,key,data]{CefKeyEvent e;e.windows_key_code=static_cast<int>(key);e.native_key_code=static_cast<int>(data);e.type=message==WM_KEYDOWN||message==WM_SYSKEYDOWN?KEYEVENT_RAWKEYDOWN:(message==WM_KEYUP||message==WM_SYSKEYUP?KEYEVENT_KEYUP:KEYEVENT_CHAR);if(message==WM_CHAR){e.character=static_cast<char16_t>(key);e.unmodified_character=e.character;}b->GetHost()->SendKeyEvent(e);});}
}
#endif
