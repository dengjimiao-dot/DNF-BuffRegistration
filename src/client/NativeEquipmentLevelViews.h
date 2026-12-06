#pragma once
#include "NativeEquipmentLevelRetry.h"
#include "NativeSlotCollector.h"
#include "NativeRoleCollector.h"
#include "NativeActorLevelStateRows.h"
#include "NativeLevelModeRead.h"
namespace buffreg::client {
struct NativeLevelViewInput {
 NativeSlotInput slots;NativeRoleInput role;
 // A valid owned empty vector is distinct from unknown status provenance.
 bool statusRowsCertified=false;NativeLevelSource statusRows,finalizer;
};
// Bind ONE cast-start state copy to both views. An owned empty native list is
// accepted; unknown/failed state and a different actor/skill/revision are not.
inline bool BindNativeActorLevelStateRows(const NativeActorLevelStateRows& captured,
 NativeLevelViewInput& worn,NativeLevelViewInput& selected){
 if(captured.code!=NativeActorLevelStateCode::Ready || captured.actor<0x10000 || captured.sourceSkill<0x10000 || !captured.revision || captured.rows.kind!=NativeLevelSourceKind::RowList || !captured.rows.address || !captured.rows.lease)return false;
 for(const auto* view:{&worn,&selected})if(view->slots.actor!=captured.actor || view->role.actor!=captured.actor ||
  view->slots.sourceSkill!=captured.sourceSkill || view->role.sourceSkill!=captured.sourceSkill || view->slots.revision!=captured.revision || view->role.revision!=captured.revision)return false;
 worn.statusRows=captured.rows;selected.statusRows=captured.rows;worn.statusRowsCertified=true;selected.statusRowsCertified=true;return true;
}
// Run inside the existing retry invocation boundary. Caller retains both view
// inputs and collectors through Stop; sub-collectors retain native-fault frames.
NativeLevelReadResult CollectNativeLevelViews(const NativeEquipmentAssembly&,
 NativeSlotCollector&,NativeRoleCollector&,const NativeLevelViewInput& worn,
 const NativeLevelViewInput& selected);
// Complete per-attempt level collection. Actual mode capture is required even
// when false; clones are private role-production receivers, never live skills.
NativeLevelReadResult CollectBuff38NativeLevels(const PreparationRequest&,const NativeEquipmentAssembly&,
 SkillOps&,NativeSlotCollector&,NativeRoleCollector&,const NativeModeCapture&,
 const std::vector<unsigned char>& originalFinalizer,const NativeLevelViewInput& worn,const NativeLevelViewInput& selected);

}
