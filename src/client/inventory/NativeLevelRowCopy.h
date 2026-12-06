#pragma once
#include "NativeAttributeSnapshot.h"
#include <limits>
namespace buffreg::client::inventory {
// Callbacks must guard native faults. No row is decoded or copied as raw bytes.
struct NativeLevelRowCopyApi {
    bool (*readPointer)(std::uintptr_t,std::uintptr_t&)noexcept=nullptr;
    AttributeCall (*append)(std::uintptr_t targetVector,std::uintptr_t sourceRow)=nullptr;
};
inline AttributeCall CopyNativeLevelRows(const NativeLevelRowCopyApi& api,std::uintptr_t targetVector,std::uintptr_t sourceVector){
    constexpr std::uintptr_t stride=20;
    if(!api.readPointer || !api.append || !targetVector || !sourceVector ||
       sourceVector>std::numeric_limits<std::uintptr_t>::max()-12)return AttributeCall::UnsupportedSource;
    std::uintptr_t begin=0,end=0,capacity=0;
    if(!api.readPointer(sourceVector+4,begin) || !api.readPointer(sourceVector+8,end) ||
       !api.readPointer(sourceVector+12,capacity))return AttributeCall::UnsupportedSource;
    if(begin>end || end>capacity || (end-begin)%stride || (capacity-begin)%stride ||
       (!begin && capacity))return AttributeCall::UnsupportedSource;
    // The caller holds the native source on its owner thread until this returns.
    // Append performs the original protected-value copy and native vector growth.
    for(auto row=begin;row<end;row+=stride){
        const auto code=api.append(targetVector,row);
        if(code!=AttributeCall::Ok)return code;
    }
    return AttributeCall::Ok;
}
}
