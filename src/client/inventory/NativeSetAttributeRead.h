#pragma once
#include "NativeAttributeSnapshot.h"
namespace buffreg::client::inventory {
enum class SetLookupCode {Found,Missing,Failure};
struct BorrowedSetAttribute {SetLookupCode code=SetLookupCode::Failure;std::uintptr_t address=0;};
class NativeSetAttributeLookup {
public:virtual ~NativeSetAttributeLookup()=default;
 // Borrow holder and returned inline attribute only for this synchronous read.
 // No lazy insertion. Caller keeps the source/context stable through capture.
 virtual BorrowedSetAttribute Find(std::uintptr_t holder,unsigned count)=0;
};
enum class SetAttributeReadCode {Ready,NoHolder,InvalidArgument,LookupFailed,CaptureFailed};
struct SetAttributeRead {
 SetAttributeReadCode code=SetAttributeReadCode::LookupFailed;
 SetLookupCode lookup=SetLookupCode::Failure;
 AttributeCaptureCode capture=AttributeCaptureCode::Disabled;
 NativeAttributeSnapshot attribute;
};
SetAttributeRead ReadNativeSetAttributes(NativeSetAttributeLookup&,NativeAttributeSnapshotter&,std::uintptr_t holder,unsigned count);
std::unique_ptr<NativeSetAttributeLookup> OpenNativeSetAttributeLookup();
}
