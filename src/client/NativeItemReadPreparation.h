#pragma once
#include "Win32NativeParameterProgram.h"
#include <functional>
namespace buffreg::client {
struct NativeItemReadInput {
 ClientEquipmentCandidate selected;
 std::uintptr_t item=0,actor=0;
 std::shared_ptr<const void> itemLease,actorLease;
 // Same actor/thread/read cycle, supplied by the existing native reader host.
 std::function<bool()> current;
 std::optional<inventory::NativeWornItemSnapshot> worn;bool nativeCallBorrowed=false;
};
struct NativeItemReadSeeds {std::vector<unsigned char> condition,count,sets;};
enum class NativeItemPrepareCode {Ready,InvalidInput,UnownedSource,StaleContext,UnsupportedSource,SetCaptureFailed,IncompatibleCode,PreparationFailed};
struct NativeItemPreparation {NativeItemPrepareCode code=NativeItemPrepareCode::InvalidInput;HeldParameterItem item;inventory::SetBankCode setCode=inventory::SetBankCode::LookupFailed;unsigned failedCount=0;};
// Concrete preparation only; nativeCallBorrowed is the ordinary native getter
// call contract, not a lifetime extension. It never acquires ownership from a raw pointer,
// runs native eligibility/events, or creates a copy of a whole game item.
NativeItemPreparation PrepareNativeItemRead(const NativeItemReadInput&,const NativeItemReadSeeds&,
 std::uint32_t nativeGeneration,const NativeParameterCalls&,inventory::NativeSetAttributeLookup&,inventory::NativeAttributeSnapshotter&);
}
