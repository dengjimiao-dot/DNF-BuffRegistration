#pragma once
#include <array>
#include <cstdint>
namespace buffreg::client::inventory {
struct NativeEquipmentConsumer {std::uint32_t slot,address;};
// Validated common CItem read/calculation/event entries for equipment, the two
// registered costume slots and pet. Each actual object must still match them.
// The owner SETTER is absent: real bag items stay unbound.
inline constexpr std::array<NativeEquipmentConsumer,7> EquipmentConsumers{{
 {0x148,0x0166f010},{0x150,0x0166e880},{0x158,0x0169be40},
 {0x188,0x0166f300},{0x1bc,0x016a9280},{0x1c0,0x016aa830},{0x238,0x016d09f0}
}};
}
