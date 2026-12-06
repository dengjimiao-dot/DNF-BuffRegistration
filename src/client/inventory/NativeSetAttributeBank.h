#pragma once
#include "NativeSetAttributeRead.h"
#include <array>
#include <utility>
namespace buffreg::client::inventory {
class NativeSetAttributeBank;
enum class SetBankCode {Ready,LookupFailed,CaptureFailed};
struct SetBankResult {SetBankCode code=SetBankCode::LookupFailed;unsigned failedCount=0;std::shared_ptr<const NativeSetAttributeBank> bank;};
// Frozen raw native attribute values indexed by the ORIGINAL native count.
// Not an effect parser or a set-eligibility decision. No lazy source insertion.
class NativeSetAttributeBank {
 const std::uintptr_t holder_;const std::array<NativeAttributeSnapshot,33> values_;
 NativeSetAttributeBank(std::uintptr_t holder,std::array<NativeAttributeSnapshot,33> values):holder_(holder),values_(std::move(values)){}
 friend SetBankResult CaptureNativeSetAttributeBank(NativeSetAttributeLookup&,NativeAttributeSnapshotter&,std::uintptr_t);
public:
 std::uintptr_t Holder()const noexcept{return holder_;}
 std::uintptr_t Read(std::uintptr_t holder,unsigned count)const;
};
SetBankResult CaptureNativeSetAttributeBank(NativeSetAttributeLookup&,NativeAttributeSnapshotter&,std::uintptr_t holder);
}
