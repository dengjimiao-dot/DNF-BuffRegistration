#pragma once
#include <cstdint>
namespace buffreg::client {
enum class NativeBuff38StatePhase:unsigned {Entered,Leaving,Left};
// Entered: argument is the native payload vector; Leaving: next-state ID.
// Left: no argument. Callback reads only the actual local target and must not throw.
using NativeBuff38StateCallback=void(__cdecl*)(NativeBuff38StatePhase,std::uintptr_t actor,std::uintptr_t argument)noexcept;
bool InstallNativeBuff38StateHooks(NativeBuff38StateCallback);
bool StopNativeBuff38StateHooks()noexcept;
}
