#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
namespace buffreg::client {
struct NativeGameMessageResult {bool consume=false,stopped=false;};
using NativeGameMessageCallback=NativeGameMessageResult(*)(bool toggle,bool stopping)noexcept;
// Only removed messages for the selected local game window reach this function.
bool ProcessNativeGameMessage(MSG&,UINT dispatch,UINT key,bool stopping,NativeGameMessageCallback,bool* stopped=nullptr)noexcept;
// In-process thread hook only, after normal module load. The local scheduler
// posts messages; game/UI/native operations run in the selected game thread.
bool StartNativeGameMessageHost(HMODULE,UINT key,NativeGameMessageCallback,const volatile LONG* stopping,HWND preferredWindow=nullptr);
void WakeNativeGameMessageHost()noexcept;
bool NativeGameMessageHostIdle()noexcept;
}
