#include "NativeRuntimeLog.h"
#include <cstdio>
#include <cwchar>
namespace buffreg::client {
bool WriteNativeRuntimeLog(const wchar_t* path,const char* stage,unsigned code,std::uint64_t revision,unsigned value)noexcept{
 if(!path || !stage)return false;unsigned length=0;
 for(;stage[length] && length<64;++length){const auto c=stage[length];if((c<'a' || c>'z') && (c<'0' || c>'9') && c!='_')return false;}
 if(!length || length==64)return false;
 SYSTEMTIME now{};GetSystemTime(&now);char line[256]{};
 const int count=std::snprintf(line,sizeof(line),"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ pid=%lu thread=%lu %s code=%u revision=%llu value=%u\r\n",now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,now.wMilliseconds,GetCurrentProcessId(),GetCurrentThreadId(),stage,code,static_cast<unsigned long long>(revision),value);
 if(count<=0 || static_cast<unsigned>(count)>=sizeof(line))return false;
 const auto file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(file==INVALID_HANDLE_VALUE)return false;
 DWORD written=0;const bool ok=WriteFile(file,line,static_cast<DWORD>(count),&written,nullptr)!=FALSE && written==static_cast<DWORD>(count);CloseHandle(file);return ok;
}
void NativeRuntimeLog(HMODULE module,const char* stage,unsigned code,std::uint64_t revision,unsigned value)noexcept{
 wchar_t path[MAX_PATH]{};const auto size=GetModuleFileNameW(module,path,MAX_PATH);if(!size || size>=MAX_PATH)return;
 unsigned end=size;while(end && path[end-1]!=L'\\' && path[end-1]!=L'/')--end;if(!end)return;
 constexpr wchar_t name[]=L"BuffRegistration.log";if(end+sizeof(name)/sizeof(wchar_t)>MAX_PATH)return;
 std::wmemcpy(path+end,name,sizeof(name)/sizeof(wchar_t));WriteNativeRuntimeLog(path,stage,code,revision,value);
}
}
