#include "NativeGameMessageHost.h"
#include <atomic>
#include "ui/WindowHotkey.h"
namespace buffreg::client {
bool ProcessNativeGameMessage(MSG& message,UINT dispatch,UINT key,bool stopping,NativeGameMessageCallback callback,bool* stopped)noexcept{
 if(stopped)*stopped=false;if(!callback)return false;
 const bool periodic=message.message==dispatch;
 // Windows delivers PrintScreen as key-up; use only that edge to avoid double toggles.
 const bool snapshot=key==VK_SNAPSHOT && (message.message==WM_KEYUP || message.message==WM_SYSKEYUP) && message.wParam==VK_SNAPSHOT;
 const bool toggle=snapshot || (key!=VK_SNAPSHOT && (message.message==WM_KEYDOWN || message.message==WM_SYSKEYDOWN) && ui::MatchesWindowHotkey(key,message.wParam,message.lParam) && !(message.lParam&(1u<<30)));
 if(!periodic && !toggle)return false;
 const auto result=callback(toggle,stopping);if(stopped)*stopped=result.stopped;
 if(periodic || result.consume){message.message=WM_NULL;message.wParam=0;message.lParam=0;return true;}return false;
}
namespace {
struct State {
 HMODULE module=nullptr;UINT dispatch=0,key=0;NativeGameMessageCallback callback=nullptr;const volatile LONG* stopping=nullptr;
 HANDLE finished=nullptr;std::atomic<HWND> window{nullptr};std::atomic<bool> started{false},active{false};
} state;
struct WindowChoice {HWND window=nullptr;long long area=0;};
BOOL CALLBACK Choose(HWND window,LPARAM raw){
 DWORD process=0;GetWindowThreadProcessId(window,&process);
 if(process!=GetCurrentProcessId() || !IsWindowVisible(window) || GetWindow(window,GW_OWNER))return TRUE;
 RECT rect{};if(!GetClientRect(window,&rect))return TRUE;
 const auto area=static_cast<long long>(rect.right-rect.left)*(rect.bottom-rect.top);auto& out=*reinterpret_cast<WindowChoice*>(raw);
 if(area>out.area){out.window=window;out.area=area;}return TRUE;
}
LRESULT CALLBACK Messages(int code,WPARAM removed,LPARAM raw){
 if(code>=0 && removed==PM_REMOVE && raw){
  auto& message=*reinterpret_cast<MSG*>(raw);auto window=state.window.load();
  if(window && (message.hwnd==window || IsChild(window,message.hwnd))){
   const bool periodic=message.message==state.dispatch;
   if(periodic || GetAncestor(GetForegroundWindow(),GA_ROOT)==window){
    bool done=false;ProcessNativeGameMessage(message,state.dispatch,state.key,state.stopping && *state.stopping!=0,state.callback,&done);
    if(done)SetEvent(state.finished);
   }
  }
 }
 return CallNextHookEx(nullptr,code,removed,raw);
}
DWORD WINAPI Schedule(void*){
 HHOOK hook=nullptr;
 while(WaitForSingleObject(state.finished,100)==WAIT_TIMEOUT){
  auto window=state.window.load();
  if(!window || !IsWindow(window)){
   if(hook){UnhookWindowsHookEx(hook);hook=nullptr;}WindowChoice choice;EnumWindows(&Choose,reinterpret_cast<LPARAM>(&choice));window=choice.window;state.window=window;
  }
  if(!window)continue;
  if(!hook){DWORD process=0;const auto thread=GetWindowThreadProcessId(window,&process);if(process!=GetCurrentProcessId() || !thread)continue;hook=SetWindowsHookExW(WH_GETMESSAGE,&Messages,state.module,thread);if(!hook)continue;}
  PostMessageW(window,state.dispatch,0,0);
 }
 if(hook)UnhookWindowsHookEx(hook);state.window=nullptr;state.active=false;return 0;
}
}
bool StartNativeGameMessageHost(HMODULE module,UINT key,NativeGameMessageCallback callback,const volatile LONG* stopping,HWND preferredWindow){
 bool expected=false;if(!module || !callback || !stopping || key==0 || key>0xfe || !state.started.compare_exchange_strong(expected,true))return false;
 state.module=module;state.key=key;state.callback=callback;state.stopping=stopping;
 state.dispatch=RegisterWindowMessageW(L"BuffRegistration38.NormalHost.Tick.v1");state.finished=CreateEventW(nullptr,TRUE,FALSE,nullptr);
 if(!state.dispatch || !state.finished){if(state.finished)CloseHandle(state.finished);state.finished=nullptr;state.started=false;return false;}
 state.window=preferredWindow;state.active=true;
 auto worker=CreateThread(nullptr,0,&Schedule,nullptr,0,nullptr);if(!worker){state.active=false;CloseHandle(state.finished);state.finished=nullptr;state.started=false;return false;}CloseHandle(worker);return true;
}
bool NativeGameMessageHostIdle()noexcept{return !state.active.load();}
void WakeNativeGameMessageHost()noexcept{if(auto window=state.window.load())PostMessageW(window,state.dispatch,0,0);}
}
