#include "NativeAttributeCopy.h"
#include <array>
#include <limits>
#include <utility>
namespace buffreg::client::inventory {
namespace {
constexpr std::uintptr_t ChildOffset=0x874;
using Path=std::array<std::uintptr_t,64>;
template<class F,class... A> AttributeCall Call(F fn,A&&... args)noexcept {
    try{return fn(std::forward<A>(args)...);}catch(...){return AttributeCall::CppFailure;}
}
AttributeCall Dispose(const AttributeCopyApi& api,std::uintptr_t child)noexcept {
    if(!child)return AttributeCall::Ok;
    if(Call(api.destroy,child)!=AttributeCall::Ok)return AttributeCall::NativeFault;
    return Call(api.release,child)==AttributeCall::Ok?AttributeCall::Ok:AttributeCall::NativeFault;
}
AttributeCall CopyNode(const AttributeCopyApi& api,std::uintptr_t target,const Path& path,std::size_t count,std::size_t index)noexcept {
    std::uintptr_t owned=0;
    if(index+1<count) {
        const auto allocation=Call(api.allocate,NativeAttributeBytes,owned);
        if(allocation!=AttributeCall::Ok)return allocation;
        if(!owned)return AttributeCall::CppFailure;
        const auto constructed=Call(api.construct,owned);
        if(constructed!=AttributeCall::Ok) {
            if(constructed==AttributeCall::NativeFault)return constructed;
            return Call(api.release,owned)==AttributeCall::Ok?constructed:AttributeCall::NativeFault;
        }
        const auto copied=CopyNode(api,owned,path,count,index+1);
        if(copied!=AttributeCall::Ok) {
            if(copied==AttributeCall::NativeFault)return copied;
            return Dispose(api,owned)==AttributeCall::Ok?copied:AttributeCall::NativeFault;
        }
    }
    const auto copied=Call(api.copy,target,path[index]);
    // Faulted memory may have invalid containers. Never run its destructor.
    if(copied==AttributeCall::NativeFault)return copied;
    std::uintptr_t alias=0;
    if(!api.readPointer(target+ChildOffset,alias) || !api.writePointer(target+ChildOffset,0))return AttributeCall::NativeFault;
    const auto expected=index+1<count?path[index+1]:0;
    if(copied!=AttributeCall::Ok || alias!=expected) {
        if(Dispose(api,owned)!=AttributeCall::Ok)return AttributeCall::NativeFault;
        return copied!=AttributeCall::Ok?copied:AttributeCall::UnsupportedSource;
    }
    if(!api.writePointer(target+ChildOffset,owned))return AttributeCall::NativeFault;
    return AttributeCall::Ok;
}
}
AttributeCall CopyOwnedAttribute(const AttributeCopyApi& api,std::uintptr_t target,std::uintptr_t source)noexcept {
    if(!api.construct || !api.copy || !api.destroy || !api.allocate || !api.release ||
        !api.readPointer || !api.writePointer || !target || !source || target==source)return AttributeCall::UnsupportedSource;
    std::uintptr_t child=0;
    if(target>std::numeric_limits<std::uintptr_t>::max()-ChildOffset || !api.readPointer(target+ChildOffset,child) || child)
        return AttributeCall::NativeFault;
    Path path{};std::size_t count=0;auto next=source;
    while(next) {
        if(count==path.size() || next>std::numeric_limits<std::uintptr_t>::max()-ChildOffset)return AttributeCall::UnsupportedSource;
        for(std::size_t i=0;i<count;++i)if(path[i]==next)return AttributeCall::UnsupportedSource;
        path[count++]=next;
        if(!api.readPointer(next+ChildOffset,next))return AttributeCall::UnsupportedSource;
    }
    return CopyNode(api,target,path,count,0);
}
AttributeCall CopyModeAdjustedAttribute(const AttributeCopyApi& api,NativeAttributeTransform transform,
    std::uintptr_t target,std::uintptr_t source,std::uintptr_t item,unsigned tag)noexcept {
    if(!transform || !item || tag>0xffff)return AttributeCall::UnsupportedSource;
    const auto copied=CopyOwnedAttribute(api,target,source);
    if(copied!=AttributeCall::Ok)return copied;
    std::uintptr_t before=0,after=0;
    if(!api.readPointer(target+ChildOffset,before))return AttributeCall::NativeFault;
    const auto transformed=Call(transform,item,target,tag);
    if(transformed==AttributeCall::NativeFault)return transformed;
    if(!api.readPointer(target+ChildOffset,after))return AttributeCall::NativeFault;
    if(after!=before){
        if(after)return AttributeCall::NativeFault;
        if(Dispose(api,before)!=AttributeCall::Ok)return AttributeCall::NativeFault;
    }
    return transformed;
}
}
