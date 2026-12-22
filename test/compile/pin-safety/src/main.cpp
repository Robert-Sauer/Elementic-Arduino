// Compile/size fixture only. No uploader is invoked by A1 validation.
#include <Elementic.h>
extern const uint16_t ELEMENTIC_DEVICEID = 0;
extern const int device_type = 0;
extern const long projectid = 0;
void genericsetupvariables() {}
void inputsetupvariables() { SwitchCounter = 1; SwitchPin[1] = 0; }
void outputsetupvariables() {
    OutputCounter = 2;
    OutputType[1] = 2; OutputPin[1] = 0;
    OutputType[2] = 7; OutputPin[2] = 0; OutputMinValue[2] = 12;
}
void setup() { ElementicSetup(); }
void loop() { ElementicLoop(); }
