#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeActorLevelStateRows.h"
namespace buffreg::client {
namespace {
bool Compatible()noexcept{
 const unsigned char consumer[]{0x8d,0x83,0x7c,0x55,0,0,0x50,0x8b,0xcb,0xe8,0x42,0x74,0xfb,0xff};
 const unsigned char writer[]{0x8d,0x8e,0x7c,0x55,0,0,0xe8,0x16,0x1e,0x81,0xff};
 const unsigned char vector[]{0x8b,0x87,0x80,0x55,0,0,0x3b,0x87,0x84,0x55,0,0};
 __try{return reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))==0x400000 &&
 !std::memcmp(reinterpret_cast<const void*>(0x1897600),consumer,sizeof(consumer)) &&
 !std::memcmp(reinterpret_cast<const void*>(0x187659f),writer,sizeof(writer)) &&
 !std::memcmp(reinterpret_cast<const void*>(0x18739b4),vector,sizeof(vector));}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
std::unique_ptr<NativeActorLevelStateRowsReader> OpenNativeActorLevelStateRowsReader(){
 if(!Compatible())return {};return std::unique_ptr<NativeActorLevelStateRowsReader>(new NativeActorLevelStateRowsReader);
}
}
