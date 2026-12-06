#pragma once
#include "NativeReadValidation.h"
#include "NativeAttributeSnapshot.h"
#include "NativeInstanceSnapshot.h"
#include "core/ClientEquipmentSelection.h"
#include <memory>
namespace buffreg::client::inventory {
enum class FeatureReadCode { Observed, NoItem, OtherTemplate, Unavailable, UnsupportedSlot, UnsupportedObject,
    InvalidArgument, WrongThread, StaleContext, InconsistentTemplate, WrongSlot, NativeFailure, ChangedDuringRead };
// Read-only registration availability check for the selected item only.
// Stateful native calculation qualification (actor +744) belongs to the mixed
// construction flow and must not be run here, then run again in calculation.
// No check means no approval. Do not use wear/move/event APIs here.
using NativeEquipmentUsability=std::function<bool(std::uintptr_t actor,std::uintptr_t item,Slot)>;
// Detached source observations and construction fields; never a lifetime lease for the real item.
struct NativeInstanceOrigin {
 std::uintptr_t item=0,record=0;
 // Captured alongside the instance copy, not re-read when constructing a clone.
 std::array<unsigned char,8> supplement{};unsigned char infoFlag5c=0;
 bool constructionFieldsCaptured=false;
 std::array<unsigned,2> emblemIds{};bool emblemsCaptured=false;
};
// Original native positions include clothing and other sources which are not
// registration slots. Preserve that position and the caller's original getter.
using NativeWornItemGetter=std::function<std::uintptr_t(std::uintptr_t,unsigned)>;
struct NativeWornItemSnapshot {
 unsigned position=0,itemSlot=0;std::uint32_t templateId=0;std::int32_t qualitySeed=0;
 NativeAttributeSnapshot attributes;NativeInstanceSnapshot instance;NativeInstanceOrigin origin;
};
struct NativeWornEquipmentSnapshot {
 ClientEquipmentCandidate item;
 NativeAttributeSnapshot attributes;NativeInstanceSnapshot instance;NativeInstanceOrigin origin;
};
class NativeFeatureEquipmentReader {
public:
    struct Impl;explicit NativeFeatureEquipmentReader(std::unique_ptr<Impl>);~NativeFeatureEquipmentReader();
    bool Supports(Slot) const noexcept;
    bool IsCurrent(std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch) const noexcept;
    // Feature scan only: eligible means structurally suitable for matching.
    // The selected candidate MUST pass ConfirmSelected before publication.
    FeatureReadCode Read(Slot,std::uint32_t expectedTemplate,unsigned list,unsigned position,std::uintptr_t actor,
        std::uint64_t roleEpoch,std::uint64_t readEpoch,ClientEquipmentCandidate&);
    // Read an actual native equipped slot, independent of the saved plan.
    FeatureReadCode SnapshotNativeWorn(unsigned nativePosition,std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,
        NativeAttributeSnapshotter&,NativeInstanceSnapshotter&,const NativeWornItemGetter&,NativeWornItemSnapshot&);
    FeatureReadCode ReadWorn(Slot,std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,ClientEquipmentCandidate&);
    FeatureReadCode SnapshotWorn(Slot,std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,
        NativeAttributeSnapshotter&,NativeInstanceSnapshotter&,NativeWornEquipmentSnapshot&);
    FeatureReadCode ConfirmSelected(const ClientEquipmentCandidate&,std::uintptr_t actor,
        std::uint64_t roleEpoch,std::uint64_t readEpoch,ClientEquipmentCandidate&);
    FeatureReadCode SnapshotSelectedAttributes(const ClientEquipmentCandidate&,NativeAttributeSnapshotter&,
        std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,NativeAttributeSnapshot&,std::optional<AttributeCaptureCode>* captureCode=nullptr);
    FeatureReadCode SnapshotSelectedInstance(const ClientEquipmentCandidate&,NativeInstanceSnapshotter&,
        std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,NativeInstanceSnapshot&,std::optional<AttributeCaptureCode>* captureCode=nullptr,NativeInstanceOrigin* origin=nullptr);
private:
    FeatureReadCode Observe(Slot,std::uint32_t,unsigned,unsigned,std::uintptr_t,
        std::uint64_t,std::uint64_t,const ClientEquipmentCandidate*,ClientEquipmentCandidate&);
    std::unique_ptr<Impl> impl_;
};
std::unique_ptr<NativeFeatureEquipmentReader> OpenNativeFeatureEquipmentReader(NativeReadValidation,NativeEquipmentUsability);
}
