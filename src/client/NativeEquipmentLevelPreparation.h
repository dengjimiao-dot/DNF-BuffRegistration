#pragma once
#include "NativeEquipmentAssembly.h"
#include "NativePreparation.h"
#include <functional>
namespace buffreg::client {
// Collector must rebuild original-ordered native sources against the WHOLE final
// view, including set selection. It must not reuse a pre-fallback gear cache.
using NativeFinalLevelCollector=std::function<bool(const inventory::SavedCastEquipment&,
 std::vector<NativeLevelSource>& worn,std::vector<NativeLevelSource>& selected)>;
bool BuildAssembledPreparationRequest(PreparationRequest baseline,NativeEquipmentAssembly,
 const NativeFinalLevelCollector&,PreparationRequest& output,std::string* diagnostic=nullptr);
}
