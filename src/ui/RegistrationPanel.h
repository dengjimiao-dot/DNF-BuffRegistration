#pragma once
#include "RegistrationPanelLayout.h"
#include <array>
#include <cstdint>
#include <string>
namespace buffreg {
struct PanelCell {
    int controlId=0;std::uint32_t templateId=0;bool selected=false;
    std::string label,stateText;
};
struct PanelSkill {int controlId=0;unsigned skillId=0;bool selected=false;std::string name;};
struct PanelFrame {
    std::uint64_t session=0;
    std::vector<PanelSkill> skills;
    std::array<PanelCell,::buffreg::RegistrationSlotCount> cells{};
    std::string skillName,statusText;bool dirty=false,saved=false,saving=false;
};
}
