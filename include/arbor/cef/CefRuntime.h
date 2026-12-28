#pragma once
#ifdef ARBOR_WITH_CEF
#include <windows.h>
#include <string>
#include <filesystem>
#include <vector>
#include "arbor/rendering/ContentBrowserContracts.h"
#include "arbor/rendering/SurfaceContracts.h"
#include "arbor/ui_api/UiApiDispatcher.h"
namespace arbor::cef {
class CefRuntime final {
public:
    static int ExecuteSubprocess(HINSTANCE instance,void* sandboxInfo);
    static bool Initialize(HINSTANCE instance,HWND host,const std::wstring& cachePath,const std::wstring& initialUrl,const std::wstring& logPath,void* sandboxInfo,ui_api::UiApiDispatcher* dispatcher,const ui_api::UiCallContext& uiContext,const std::filesystem::path& uiRoot,const std::string& uiEntry,TabId initialTabId,BrowserId initialBrowserId);
    static std::vector<rendering::ContentBrowserEvent> DrainContentEvents();
    static void Shutdown();
    static bool IsInitialized();
    static void Navigate(const std::wstring& url);
    static void Reload();
    static void SetToolbarHeight(int height);
    static void Resize(int width,int height);
    static void Paint(HDC target,int x,int y,int width,int height);
    static void MouseMove(rendering::InputTarget target,int x,int y,bool leave=false,int modifiers=0);
    static void MouseButton(rendering::InputTarget target,int x,int y,int button,bool down,int modifiers=0);
    static void MouseWheel(rendering::InputTarget target,int x,int y,int delta,int modifiers=0);
    static void Focus(rendering::InputTarget target,bool focused);
    static void Key(rendering::InputTarget target,UINT message,WPARAM key,LPARAM data,int modifiers=0);
    static void ImeSetComposition(rendering::InputTarget target,const std::wstring& text);
    static void ImeCommitText(rendering::InputTarget target,const std::wstring& text);
    static void ImeFinishComposingText(rendering::InputTarget target);
};
} // namespace arbor::cef
#endif
