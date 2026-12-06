#pragma once
#include "NativeSetCountImage.h"
namespace buffreg::client {
// Fixed native equipment parameter consumers, not an effect interpreter.
// Host keeps one frozen source view through both passes and all child calls.
// Callbacks must preserve original thiscall ABI, forward Original virtual reads,
// and hold source items/owned attributes. No lifetime/qualification is implied.
NativeSetCountImage BuildNativeEquipmentEnumerationImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t mixedGetter,std::uint32_t itemConsumer);
// A zero optional entry preserves that original virtual method load. A configured
// host must explicitly provide isolated registered conditions/set attributes.
NativeSetCountImage BuildNativeEquipmentItemImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t conditionGetter=0,std::uint32_t attributeGetter=0,std::uint32_t setGetter=0);
// Original017B2A40 event enumeration; callbacks keep thiscall ABI and must use
// a frozen, genuinely held source view. No events are dispatched by this builder.
// Host must retain original reads for non-replaced slots and isolate qualification.
NativeSetCountImage BuildNativeEquipmentEventImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t mixedGetter,std::uint32_t actorQualification,
 std::uint32_t itemConsumer=0);

}
