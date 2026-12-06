#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
namespace buffreg::client {
bool WriteNativeRuntimeLog(const wchar_t* path,const char* stage,unsigned code,std::uint64_t revision,unsigned value)noexcept;
void NativeRuntimeLog(HMODULE,const char* stage,unsigned code=0,std::uint64_t revision=0,unsigned value=0)noexcept;
}
