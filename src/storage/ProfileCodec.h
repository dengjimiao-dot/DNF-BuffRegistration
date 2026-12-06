#pragma once
#include "RegistrationStore.h"
#include <vector>
namespace buffreg::detail {
StoreResult EncodeProfile(const RegistrationProfile& profile,std::vector<std::uint8_t>& output);
StoreResult DecodeProfile(const std::vector<std::uint8_t>& input,const CharacterKey& expected,RegistrationProfile& output);
}
