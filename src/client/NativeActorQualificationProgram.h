#pragma once
#include "NativeQualificationCache.h"
#include "NativeEquipmentEventConsumer.h"
#include <functional>
#include <optional>
#include <vector>
namespace buffreg::client {
struct NativeActorQualificationSeeds {std::vector<unsigned char> qualification,condition;};
enum class NativeQualificationPhase {Preparation,EventExecution};
struct NativeActorQualificationInput {
 NativeQualificationPhase phase=NativeQualificationPhase::EventExecution;
 std::uintptr_t actor=0;std::shared_ptr<const void> actorLease;
 std::optional<std::uint32_t> generation;std::optional<unsigned char> flag;
 std::function<bool()> current;
 // The native game-thread callback keeps its actor valid until return. This
 // marker is not native ownership; delayed consumers validate native arguments.
 bool nativeCallBorrowed=false;
 // During a native event, generation/qualification flags may legitimately advance.
 // Retain actor identity; individual inventory lookups still verify the item.
 std::function<bool()> eventCurrent;
};
struct NativeActorQualificationProgram {
 PreparedActorQualification binding;
 std::uintptr_t image=0,body=0,lower=0,map=0,generation=0,flag=0,capturedFlag=0;
 explicit operator bool()const noexcept{return binding.entry && binding.lease;}
};
enum class NativeActorQualificationProgramCode {Ready,InvalidInput,StaleContext,CacheFailure,NativeFault,AllocationFailed,IncompatibleCode};
struct NativeActorQualificationCapture {NativeActorQualificationProgramCode code=NativeActorQualificationProgramCode::InvalidInput;NativeActorQualificationProgram program;inventory::AttributeCaptureCode cacheCode=inventory::AttributeCaptureCode::Disabled;};
// Fresh private qualification cache/generation and both original bodies.
// Preparation isolates the flag; EventExecution retains the original actor flag.
// Cache pool outlives program leases. No qualification/business event runs here.
NativeActorQualificationCapture BuildNativeActorQualificationProgram(const NativeActorQualificationInput&,
 const NativeActorQualificationSeeds&,NativeQualificationCachePool&,std::uintptr_t preferred=0);
}
