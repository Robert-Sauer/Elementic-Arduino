#include "output.cpp"
#include "input.cpp"
extern "C" void* memset(void* ptr, int value, __SIZE_TYPE__ n) { auto p=static_cast<unsigned char*>(ptr); for(__SIZE_TYPE__ i=0;i<n;++i)p[i]=value;return ptr; }
#include "ElementicPinAssignment.cpp"
static void resetAssignment() {
 elementicResetPinAssignments(); OutputCounter=SwitchCounter=2; pinCallCount=0; testMillis=0;
 for(int i=0;i<8;i++){OutputPin[i]=OutputRelay[i]=SwitchPin[i]=ELEMENTIC_PIN_NONE;OutputType[i]=2;OutputValueActual[i]=OutputValueMemory[i]=0;OutputSignalCountdown[i]=0;}
}
extern "C" int test_unsupported_gpio0() {
 resetAssignment();
 if(elementicGpioZeroRoles()!=0)return 0; // exercised by the conservative target variant
 return elementicSetOutputPin(1, 0)||elementicSetRelayPin(1, 0)||elementicSetInputPin(1, 0);
}
extern "C" int test_gpio0_signal_selects_output_mode() {
 resetAssignment();OutputType[1]=7;elementicSetOutputPin(1, 0);setrelays();
 return pinCallCount!=1||pinCalls[0].kind!=1||pinCalls[0].pin!=0||pinCalls[0].value!=OUTPUT;
}
extern "C" int test_gpio0_pwm() {
 resetAssignment(); if(!elementicSetOutputPin(1, 0))return 1;
 OutputValueActual[1]=3;for(int i=0;i<3;i++)output();
 return pinCallCount!=3 || pinCalls[2].pin!=0 || pinCalls[2].value!=3;
}
extern "C" int test_setup_preserves_active_pwm_driver() {
 resetAssignment();elementicSetOutputPin(1, 0);OutputValueActual[1]=3;
 for(int i=0;i<3;i++)output();
 if(OutputValueMemory[1]!=3)return 1;
 // Editing another channel calls setrelays(). On ESP32 a plain pinMode(OUTPUT)
 // detaches the existing LEDC bus, so active PWM must retain driver ownership.
 pinCallCount=0;elementicSetRelayPin(2, 7);setrelays();
 if(pinCallCount!=2||pinCalls[0].kind!=1||pinCalls[0].pin!=7)return 2;
 if(pinCalls[1].kind!=3||pinCalls[1].pin!=7||pinCalls[1].value!=LOW)return 3;
 output();return pinCallCount!=2||OutputValueMemory[1]!=3;
}
extern "C" int test_gpio0_signal() {
 resetAssignment();elementicSetOutputPin(1, 0);OutputType[1]=7;OutputMinValue[1]=2;OutputMaxValue[1]=0;OutputDefaultValue[1]=0;OutputValueActual[1]=1;
 output10ms();testMillis=10;output10ms();testMillis=20;output10ms();return pinCallCount!=3 || pinCalls[2].pin!=0 || OutputValueActual[1]!=0;
}
extern "C" int test_unassigned_residual_zero() {
 resetAssignment();OutputValueActual[1]=4;output();
 return pinCallCount || OutputValueMemory[1]!=1;
}
extern "C" int test_relay_independence() {
 resetAssignment();elementicSetRelayPin(1, 0);OutputValueActual[2]=9;
 OutputRelayUpdateFunction(); if(pinCallCount!=1 || pinCalls[0].value!=LOW)return 1;
 OutputValueActual[1]=1;OutputRelayUpdateFunction();return pinCallCount!=2||pinCalls[1].value!=HIGH||elementicOutputPinAssigned(1);
}
extern "C" int test_new_relay_reflects_stable_output() {
 resetAssignment();elementicSetOutputPin(1, 0);
 OutputValueActual[1]=OutputValueMemory[1]=128;
 elementicSetRelayPin(1, 2);setrelays();
 // No value transition follows assignment: setup must establish the relay level
 // without taking PWM's LEDC ownership or changing the dimmer's current value.
 if(pinCallCount!=2||pinCalls[0].kind!=1||pinCalls[0].pin!=2)return 1;
 if(pinCalls[1].kind!=3||pinCalls[1].pin!=2||pinCalls[1].value!=HIGH)return 2;
 return OutputValueMemory[1]!=128;
}
extern "C" int test_input_gpio0_and_disable() {
 resetAssignment();elementicSetInputPin(1, 0);readLevel[0]=LOW;input();
 if(pinCallCount!=1||pinCalls[0].pin!=0)return 1;
 elementicSetInputPin(1, ELEMENTIC_PIN_NONE);pinCallCount=0;input();return pinCallCount!=0;
}
extern "C" int test_bounds_no_narrowing() {
 resetAssignment();return elementicSetOutputPin(1, 256)||elementicSetRelayPin(1,256)||elementicSetInputPin(0, 0)||!elementicSetOutputPin(1, ELEMENTIC_PIN_NONE)||elementicPinSupported(255,ELEMENTIC_PIN_OUTPUT)||!elementicSetOutputPin(1,254);
}
extern "C" int test_move_clear_reset() {
 resetAssignment();elementicSetOutputPin(2, 0);elementicSetRelayPin(2, 0);OutputPin[1]=OutputPin[2];OutputRelay[1]=OutputRelay[2];
 if(!elementicOutputPinAssigned(1)||!elementicRelayPinAssigned(1))return 1;
 elementicSetOutputPin(2, ELEMENTIC_PIN_NONE);elementicSetRelayPin(2, ELEMENTIC_PIN_NONE);elementicResetPinAssignments();
 return elementicOutputPinAssigned(1)||elementicRelayPinAssigned(1)||elementicOutputPinAssigned(2);
}
