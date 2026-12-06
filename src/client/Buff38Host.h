#pragma once
#include "NativeEquipmentLevelRetry.h"
#include <filesystem>
#include <thread>
namespace buffreg::client {
struct Buff38NativeHostServices;
// Same-call borrowed final sources for native Buff dependencies; never UI state.
inline thread_local const CastEquipmentSnapshot* frozenDependencySources=nullptr;
// Shared role binding for the normal host's UI and cast paths. The callbacks
// must read the actual current role, never a sample/fixed character profile.
struct Buff38HostRole {
 CharacterKey owner;unsigned job=0,grow=0;
 std::uint64_t roleEpoch=0,readEpoch=0;unsigned targetSkillId=0;
};
using Buff38RoleReader=std::function<bool(std::uintptr_t,std::uintptr_t,Buff38HostRole&)>;
// Produces an observed baseline; it must either already be certified, or pass
// the explicit native validator after full source collection. No raw observation
// is promoted to certification by this host.
using Buff38BaselineReader=std::function<bool(std::uintptr_t,std::uintptr_t,std::uint64_t,PreparationRequest&)>;
enum class Buff38HostCode {NotPrepared,Ready,InvalidArgument,WrongThread,Reentrant,Stopped,
 RoleUnavailable,RoleChanged,SavedPlanUnavailable,NoReplacement,BaselineRejected,NativeRejected,ProviderFailure};
struct Buff38HostDiagnostic {
 Buff38HostCode code=Buff38HostCode::NotPrepared;
 StoreResult load;
 std::array<inventory::CastSlotReadDiagnostic,::buffreg::RegistrationSlotCount> reads{};
 CastEquipmentSnapshot equipment;
 NativeLevelRetryDiagnostic preparation;
};
// One composition path, using the existing file format, feature reader, native
// snapshot pools and retry implementation. External pools/readers must outlive
// this host and every returned request. No native hooks or provider registration
// occur here; normal runtime bootstrap still has to supply the real factories.
class Buff38Host {
 struct NativeComposition;std::shared_ptr<NativeComposition> nativeComposition_;
 void UnbindCastInputProvider()noexcept;
 Buff38Host(std::filesystem::path,inventory::NativeFeatureEquipmentReader&,inventory::NativeAttributeSnapshotter&,
  inventory::NativeInstanceSnapshotter&,std::shared_ptr<NativeComposition>);
 RegistrationStore store_;
 inventory::NativeFeatureEquipmentReader& reader_;
 inventory::NativeAttributeSnapshotter& attributes_;
 inventory::NativeInstanceSnapshotter& instances_;
 Buff38RoleReader role_;Buff38BaselineReader baseline_;
 NativeLevelRetryPreparer preparer_;
 const std::thread::id thread_=std::this_thread::get_id();
 bool inside_=false,stopped_=false;
 Buff38HostDiagnostic diagnostic_;
public:
 Buff38Host(std::filesystem::path,inventory::NativeFeatureEquipmentReader&,
  inventory::NativeAttributeSnapshotter&,inventory::NativeInstanceSnapshotter&,
  Buff38RoleReader,Buff38BaselineReader,NativeLevelAttemptFactory,NativeDetailedLevelCollector,NativeBaselineValidator={});
 // Concrete native path: source reading is supplied by the normal host, while
 // baseline/equipment/level/proof algorithms are the production implementations.
 Buff38Host(std::filesystem::path,inventory::NativeFeatureEquipmentReader&,inventory::NativeAttributeSnapshotter&,
  inventory::NativeInstanceSnapshotter&,Buff38RoleReader,const Buff38NativeHostServices&);
 ~Buff38Host();
 // Owner-thread binding to the existing cast-input bridge, without game hooks.
 bool BindCastInputProvider()noexcept;
 Buff38Host(const Buff38Host&)=delete;Buff38Host& operator=(const Buff38Host&)=delete;
 bool Provide(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,PreparationRequest&);
 RegistrationStore& Store()noexcept{return store_;}
 // Owner-thread only, as are Provide and Diagnostic. No arbitrary hot unload.
 bool Stop()noexcept;
 const Buff38HostDiagnostic& Diagnostic()const noexcept{return diagnostic_;}
};
}
