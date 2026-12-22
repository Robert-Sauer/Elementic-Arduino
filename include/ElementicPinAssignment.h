#pragma once
#include <stdint.h>

// ABI1 reserves the existing byte value 255, without a second validity field.
// Legacy V1/V2 builds retain zero as unassigned.
static const uint8_t ELEMENTIC_PIN_NONE = ELEMENTIC_PIN_ASSIGNMENT_VERSION == 1 ? 255U : 0U;
enum ElementicPinRole : uint8_t { ELEMENTIC_PIN_INPUT, ELEMENTIC_PIN_OUTPUT, ELEMENTIC_PIN_RELAY };
bool elementicPinSupported(uint16_t pin, ElementicPinRole role);
uint8_t elementicGpioZeroRoles();
bool elementicInputPinAssigned(uint16_t item);
bool elementicOutputPinAssigned(uint16_t item);
bool elementicRelayPinAssigned(uint16_t item);
bool elementicSetInputPin(uint16_t item, uint16_t pin);
bool elementicSetOutputPin(uint16_t item, uint16_t pin);
bool elementicSetRelayPin(uint16_t item, uint16_t pin);
void elementicResetPinAssignments();
