// Compile-only regression fixture; no erasure, migration, or host test commands.
// Review board wiring before choosing to upload. No upload is run by the tests.
#include <Arduino.h>
#include <Elementic.h>
const long projectid = 0;
const int device_type = 0;
#if defined(ESP32)
const uint16_t ELEMENTIC_DEVICEID = 8; // Existing ESP32-C6 catalogue SVG
#else
const uint16_t ELEMENTIC_DEVICEID = 2; // Controllino Maxi / ATmega2560 test target
#endif
void genericsetupvariables() { DefineByte("TestValue", 11, PriorityCounter++); }
void inputsetupvariables() {
 SwitchCounter = 1;
 elementicSetInputPin(1, ELEMENTIC_PIN_NONE);
 strncpy(Input_Name[1], "Input", sizeof(Input_Name[1])-1);
}
void outputsetupvariables() {
 OutputCounter = 1; OutputType[1] = 2; OutputMinValue[1]=0; OutputMaxValue[1]=255;
 OutputDefaultValue[1]=0;
 elementicSetOutputPin(1, ELEMENTIC_PIN_NONE);
 elementicSetRelayPin(1, ELEMENTIC_PIN_NONE);
 strncpy(Output_Name[1], "PWM", sizeof(Output_Name[1])-1);
}
void setup() { ElementicSetup(); }
void loop() { ElementicLoop(); }
