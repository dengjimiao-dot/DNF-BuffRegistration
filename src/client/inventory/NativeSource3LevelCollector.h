#pragma once
#include "NativeExtraLevelProgram.h"
#include "NativeTitleLevelProgram.h"
#include "client/NativePreparation.h"
namespace buffreg::client::inventory {
enum class Source3Stage {None,Extra,Title,Enchant};
enum class Source3LevelCode {Ready,InvalidInput,WrongThread,Closed,Disabled,AllocationFailed,StageFailed,NativeFault};
struct Source3LevelCapture {
 Source3LevelCode code=Source3LevelCode::InvalidInput;Source3Stage failedStage=Source3Stage::None;unsigned stageCode=0;
 bool skippedRemainder=false;std::vector<NativeLevelSource> sources;
};
struct Source3LevelDiagnostic {std::size_t quarantined=0,active=0;bool disabled=false,closed=false;};
// Only original source index3: extra attributes -> title rows -> enchant.
// Input retention/freeze and the remaining slot stages stay caller obligations.
class NativeSource3LevelCollector {
public:
 NativeSource3LevelCollector(NativeExtraLevelProgram,NativeTitleLevelProgram,NativeExtraLevelProgram,NativeAttributeSnapshotter&);
 ~NativeSource3LevelCollector();
 NativeSource3LevelCollector(const NativeSource3LevelCollector&)=delete;
 NativeSource3LevelCollector& operator=(const NativeSource3LevelCollector&)=delete;
 Source3LevelCapture Capture(const ExtraLevelInput&);
 bool Stop()noexcept;Source3LevelDiagnostic Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}
