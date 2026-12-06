#pragma once
#include "NativeActorQualificationProgram.h"
#include "inventory/NativeReadValidation.h"
namespace buffreg::client {
enum class NativeActorQualificationReadCode {Ready,InvalidInput,UnownedActor,WrongThread,StaleContext,UnsupportedObject,NativeFailure,ChangedDuringRead};
struct NativeActorQualificationRead {NativeActorQualificationReadCode code=NativeActorQualificationReadCode::InvalidInput;NativeActorQualificationInput input;};
class NativeActorQualificationReader {
public:
 struct State;explicit NativeActorQualificationReader(std::shared_ptr<State>);
 NativeActorQualificationRead Read(std::uintptr_t actor,std::shared_ptr<const void> actorLease,std::uint64_t roleEpoch,std::uint64_t readEpoch);
 // Only inside the original game-thread callback; creates no actor lease.
 NativeActorQualificationRead ReadNativeCall(std::uintptr_t,std::uint64_t roleEpoch,std::uint64_t readEpoch);
private:
 NativeActorQualificationRead ReadImpl(std::uintptr_t,std::shared_ptr<const void>,std::uint64_t,std::uint64_t,bool);
 std::shared_ptr<State> state_;
};
std::unique_ptr<NativeActorQualificationReader> OpenNativeActorQualificationReader(inventory::NativeReadValidation);
}
