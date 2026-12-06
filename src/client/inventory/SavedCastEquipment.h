#pragma once
#include "NativeFeatureEquipmentRead.h"
#include "core/CastEquipment.h"
#include "storage/RegistrationStore.h"
namespace buffreg::client::inventory {
struct CastSlotReadDiagnostic {
    Slot slot=Slot::Weapon;std::size_t examined=0,readFailures=0;
    FeatureReadCode lastFailure=FeatureReadCode::NoItem;
    std::optional<AttributeCaptureCode> attributeCapture,instanceCapture;
};
struct SavedCastEquipment {
    StoreResult load;
    CastEquipmentSnapshot equipment;
    std::array<CastSlotReadDiagnostic,::buffreg::RegistrationSlotCount> reads{};
    std::array<NativeAttributeSnapshot,::buffreg::RegistrationSlotCount> attributes{};
    std::array<NativeInstanceSnapshot,::buffreg::RegistrationSlotCount> instances{};
    std::array<NativeInstanceOrigin,::buffreg::RegistrationSlotCount> instanceOrigins{};
    bool attributesCaptured=false,instancesCaptured=false;
};
SavedCastEquipment ReadSavedCastEquipment(const RegistrationStore&,const CharacterKey&,SkillKey,
    NativeFeatureEquipmentReader&,std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,NativeAttributeSnapshotter* snapshots=nullptr,NativeInstanceSnapshotter* instances=nullptr,const CastEquipmentSnapshot* frozen=nullptr);
}
