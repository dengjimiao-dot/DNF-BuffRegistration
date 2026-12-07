#pragma once
#include "RegistrationModel.h"

namespace buffreg {
enum class BuffEquipmentEventSource { Equipped, Registered };

struct BuffSupport {
    SkillKey skill;
    unsigned specialization;
    const char* name;
    bool enabled;
    BuffEquipmentEventSource eventSource=BuffEquipmentEventSource::Equipped;
};

// Developer switches. Rebuild the plugin after making a change.
inline constexpr BuffSupport BuffSupportConfig[] = {
    {{0, 38}, 1, "破极兵刃", true, BuffEquipmentEventSource::Registered}, // 剑魂
    {{0, 40}, 3, "暴走", true, BuffEquipmentEventSource::Registered}, // 狂战士
    {{0, 52}, 4, "杀意波动", true, BuffEquipmentEventSource::Registered}, // 阿修罗
    {{11, 14}, 1, "人剑合一", true, BuffEquipmentEventSource::Registered}, // 驭剑士
    {{11, 84}, 4, "五气朝元", true, BuffEquipmentEventSource::Registered}, // 流浪武士
    {{7, 36}, 1, "烈日光辉", true, BuffEquipmentEventSource::Registered}, // 气功师（男）
    {{7, 37}, 2, "强拳", true, BuffEquipmentEventSource::Registered}, // 散打（男）
    {{1, 37}, 2, "强拳", true, BuffEquipmentEventSource::Registered}, // 散打（女）
    {{1, 38}, 3, "涂毒", true, BuffEquipmentEventSource::Registered}, // 街霸（女）
    {{2, 60}, 1, "死亡左轮", true, BuffEquipmentEventSource::Registered}, // 漫游枪手（男）
    {{2, 62}, 2, "潜能爆发", true, BuffEquipmentEventSource::Registered}, // 枪炮师（男）
    {{2, 46}, 3, "机械改良", true, BuffEquipmentEventSource::Registered}, // 机械师（男）
    {{5, 60}, 1, "死亡左轮", true, BuffEquipmentEventSource::Registered}, // 漫游枪手（女）
    {{5, 62}, 2, "潜能爆发", true, BuffEquipmentEventSource::Registered}, // 枪炮师（女）
    {{5, 46}, 3, "机械改良", true, BuffEquipmentEventSource::Registered}, // 机械师（女）
    {{8, 28}, 1, "魔力燃烧", true, BuffEquipmentEventSource::Registered}, // 元素爆破师
    {{8, 31}, 2, "寒冰之境", true, BuffEquipmentEventSource::Registered}, // 冰结师
    {{3, 41}, 4, "远古魔法书", true, BuffEquipmentEventSource::Registered}, // 魔道学者
    {{4, 35}, 2, "幻影化身", true, BuffEquipmentEventSource::Registered}, // 蓝拳圣使
    {{4, 131}, 4, "堕落之魂", true, BuffEquipmentEventSource::Registered}, // 复仇者
    {{6, 101}, 4, "暗杀信条", true, BuffEquipmentEventSource::Registered}, // 影舞者
    {{12, 41}, 1, "战吼", true, BuffEquipmentEventSource::Registered}, // 精灵骑士
    {{12, 80}, 2, "思维风暴", true, BuffEquipmentEventSource::Registered}, // 混沌魔灵
    {{13, 56}, 1, "不灭战戟", true, BuffEquipmentEventSource::Registered}, // 征战者
    {{13, 11}, 2, "无双枪术", true, BuffEquipmentEventSource::Registered}, // 决战者
    {{11, 32}, 3, "唤魔 : 狂暴", true, BuffEquipmentEventSource::Registered},
    {{11, 35}, 3, "蛇腹剑 : 狂", true, BuffEquipmentEventSource::Registered},
    {{1, 30}, 1, "光之兵刃", true, BuffEquipmentEventSource::Registered},
    {{1, 31}, 1, "风之气息", true, BuffEquipmentEventSource::Registered},
    {{2, 1}, 4, "爆炎弹", true, BuffEquipmentEventSource::Registered},
    {{2, 52}, 4, "破甲弹", true, BuffEquipmentEventSource::Registered},
    {{5, 1}, 4, "爆炎弹", true, BuffEquipmentEventSource::Registered},
    {{5, 52}, 4, "破甲弹", true, BuffEquipmentEventSource::Registered},
    {{4, 47}, 3, "脉轮 : 烈焰", true, BuffEquipmentEventSource::Registered},
    {{4, 48}, 3, "脉轮 : 圣光", true, BuffEquipmentEventSource::Registered},
    {{3, 29}, 1, "元素点燃", true, BuffEquipmentEventSource::Registered},
    {{2, 2}, 4, "冰冻弹", true, BuffEquipmentEventSource::Registered},
    {{5, 2}, 4, "冰冻弹", true, BuffEquipmentEventSource::Registered},
    {{1, 36}, 1, "烈日光辉", true, BuffEquipmentEventSource::Registered},
    {{7, 31}, 1, "风之气息", true, BuffEquipmentEventSource::Registered},
    {{0,47},4,"波动刻印",true,BuffEquipmentEventSource::Registered},
};

inline constexpr BuffSupport ElementalRuneDependency{{3,33},1,"圣灵符文（点燃依赖）",true};
inline constexpr BuffSupport BulletMasteryDependency{{2,112},4,"子弹精通（装填依赖）",true};
inline constexpr BuffSupport FemaleBulletDependency{{5,31},4,"弹药改良（装填依赖）",true};
inline constexpr BuffSupport MaleBowgunDependency{{2,114},4,"手弩精通（装填依赖）",true};
inline constexpr BuffSupport FemaleBowgunDependency{{5,114},4,"手弩精通（装填依赖）",true};
inline const BuffSupport* FindAmmoLevelDependency(SkillKey key)noexcept{
 for(const auto* dependency:{&BulletMasteryDependency,&FemaleBulletDependency,&MaleBowgunDependency,&FemaleBowgunDependency})if(dependency->skill==key)return dependency;
 return nullptr;
}
inline bool IsAmmoLevelDependency(SkillKey key)noexcept{return FindAmmoLevelDependency(key)!=nullptr;}
inline constexpr BuffSupport SnakeSwordLevelDependency{{11,39},3,"强化 - 蛇腹剑（狂的附加取参依赖）",true};
inline bool IsFrozenEquipmentLevelDependency(SkillKey key)noexcept{return IsAmmoLevelDependency(key) || key==SnakeSwordLevelDependency.skill;}
inline constexpr BuffSupport DemonForceDependency{{4,123},4,"恶魔之力（堕落之魂依赖）",true};
struct BuffFeatureDependency {SkillKey target;BuffSupport dependency;};
// Current Test PVF feature-skill links; internal native level inputs only.
inline constexpr BuffFeatureDependency BuffFeatureDependencies[]={
 {{0,47},{{0,151},4,"强化 - 波动刻印",true}},
 {{0,40},{{0,149},3,"强化 - 暴走",true}},{{0,52},{{0,150},4,"强化 - 杀意波动",true}},
 {{11,84},{{11,135},4,"强化 - 五气朝元",true}},{{11,35},{{11,241},3,"强化 - 蛇腹剑狂",true}},
 {{3,41},{{3,143},4,"强化 - 远古魔法书",true}},{{3,29},{{3,157},1,"强化 - 元素点燃",true}},
 {{12,41},{{12,232},1,"强化 - 战吼",true}},
 {{2,1},{{2,162},4,"强化 - 爆炎弹",true}},{{2,52},{{2,225},4,"强化 - 破甲弹",true}},
 {{2,2},{{2,163},4,"强化 - 冰冻弹",true}},{{5,2},{{5,163},4,"强化 - 冰冻弹",true}},
 {{5,31},{{5,151},4,"弹匣扩充（装填关联）",true}},
 {{5,1},{{5,162},4,"强化 - 爆炎弹",true}},{{5,52},{{5,225},4,"强化 - 破甲弹",true}},
};
inline const BuffSupport* FindBuffFeatureDependency(SkillKey target)noexcept{
 for(const auto& link:BuffFeatureDependencies)if(link.target==target)return &link.dependency;
 return nullptr;
}
inline const BuffSupport* FindRegistrationBuff(unsigned job, unsigned grow, unsigned id=0) noexcept {
    for (const auto& buff : BuffSupportConfig) {
        if (buff.enabled && (!id || buff.skill.skillId==id) && buff.skill.jobId == job &&
            (grow == buff.specialization || grow == buff.specialization + 16 ||
             grow == buff.specialization + 32)) return &buff;
    }
    if(job==3 && (grow==1 || grow==17 || grow==33) && id==33)return &ElementalRuneDependency;
    if(grow==4 || grow==20 || grow==36)if(const auto* dependency=FindAmmoLevelDependency({job,id}))return dependency;
    if(job==11 && (grow==3 || grow==19 || grow==35) && id==39)return &SnakeSwordLevelDependency;
    if(job==4 && (grow==4 || grow==20 || grow==36) && id==123)return &DemonForceDependency;
    for(const auto& link:BuffFeatureDependencies){const auto& d=link.dependency;
        if(d.skill.jobId==job && d.skill.skillId==id && (grow==d.specialization || grow==d.specialization+16 || grow==d.specialization+32))return &d;
    }
    return nullptr;
}

// Stored plans remain readable when their compile-time switch is turned off.
inline bool RegistrationRoleSkillKnown(unsigned job,unsigned grow,unsigned id) noexcept {
    for(const auto& buff:BuffSupportConfig)
        if(buff.skill.jobId==job && buff.skill.skillId==id &&
           (grow==buff.specialization || grow==buff.specialization+16 || grow==buff.specialization+32)) return true;
    return false;
}

inline bool RegistrationRoleSkillEnabled(unsigned job, unsigned grow, unsigned id) noexcept {
    const auto* buff = FindRegistrationBuff(job, grow, id);
    return buff && buff->skill.skillId == id;
}

inline bool RegistrationSkillIdEnabled(unsigned id) noexcept {
    for (const auto& buff : BuffSupportConfig)
        if (buff.enabled && buff.skill.skillId == id) return true;
    return false;
}

inline bool UsesRegisteredEquipmentEvents(SkillKey skill) noexcept {
    for (const auto& buff : BuffSupportConfig)
        if (buff.skill == skill)
            return buff.enabled && buff.eventSource == BuffEquipmentEventSource::Registered;
    return false;
}

inline bool RegistrationSkillEnabled(SkillKey skill) noexcept {
    if(skill==ElementalRuneDependency.skill || IsFrozenEquipmentLevelDependency(skill))return true;
    for (const auto& buff : BuffSupportConfig)
        if (buff.enabled && buff.skill == skill) return true;
    return false;
}
}
