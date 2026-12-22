#include <Elementic.h>
#if defined(ESP32)
#include <driver/gpio.h>
#endif

uint8_t elementicGpioZeroRoles() {
#if defined(ESP32) || defined(ARDUINO_ARCH_RP2040)
    return 7U;
#else
    return 0U; // AVR uses pin zero for Serial RX; unknown families are conservative.
#endif
}
bool elementicPinSupported(uint16_t pin, ElementicPinRole role) {
    if (role < ELEMENTIC_PIN_INPUT || role > ELEMENTIC_PIN_RELAY) return false;
    if (pin >= 255U || (pin == 0U && !(elementicGpioZeroRoles() & (1U << role)))) return false;
#if defined(ESP32)
    return role == ELEMENTIC_PIN_INPUT ? GPIO_IS_VALID_GPIO(pin) : GPIO_IS_VALID_OUTPUT_GPIO(pin);
#elif defined(NUM_DIGITAL_PINS)
    return pin < NUM_DIGITAL_PINS;
#else
    return ELEMENTIC_PIN_ASSIGNMENT_VERSION == 0 && pin != 0U;
#endif
}
bool elementicInputPinAssigned(uint16_t item) {
    return item != 0U && item <= InputChannels && SwitchPin[item] != ELEMENTIC_PIN_NONE;
}
bool elementicOutputPinAssigned(uint16_t item) {
    return item != 0U && item <= OutputChannels && OutputPin[item] != ELEMENTIC_PIN_NONE;
}
bool elementicRelayPinAssigned(uint16_t item) {
    return item != 0U && item <= OutputChannels && OutputRelay[item] != ELEMENTIC_PIN_NONE;
}
bool elementicSetInputPin(uint16_t item, uint16_t pin) {
    if (!item || item > InputChannels || (pin != ELEMENTIC_PIN_NONE && !elementicPinSupported(pin, ELEMENTIC_PIN_INPUT))) return false;
    SwitchPin[item] = static_cast<uint8_t>(pin); return true;
}
bool elementicSetOutputPin(uint16_t item, uint16_t pin) {
    if (!item || item > OutputChannels || (pin != ELEMENTIC_PIN_NONE && !elementicPinSupported(pin, ELEMENTIC_PIN_OUTPUT))) return false;
    OutputPin[item] = static_cast<uint8_t>(pin); return true;
}
bool elementicSetRelayPin(uint16_t item, uint16_t pin) {
    if (!item || item > OutputChannels || (pin != ELEMENTIC_PIN_NONE && !elementicPinSupported(pin, ELEMENTIC_PIN_RELAY))) return false;
    OutputRelay[item] = static_cast<uint8_t>(pin); return true;
}
void elementicResetPinAssignments() {
    for (uint16_t i = 0; i <= InputChannels; ++i) SwitchPin[i] = ELEMENTIC_PIN_NONE;
    for (uint16_t i = 0; i <= OutputChannels; ++i) OutputPin[i] = OutputRelay[i] = ELEMENTIC_PIN_NONE;
}
