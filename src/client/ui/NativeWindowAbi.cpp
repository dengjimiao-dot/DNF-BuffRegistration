#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "NativeWindowAbi.h"
namespace buffreg::client::ui {
// Keep C++ destructors out of the foreign SEH frame. Returning outside __except
// preserves the actual pointer rather than accidentally returning the filter value.
void* GuardedWindowBuild(WindowBuilder builder,void* manager,int id,bool& fault) noexcept{
 void* volatile result=nullptr;fault=true;
 if(!builder)return nullptr;
 __try{result=builder(manager,id);fault=false;}
 __except(EXCEPTION_EXECUTE_HANDLER){result=nullptr;fault=true;}
 return result;
}
}