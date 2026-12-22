#pragma once
#include "Arduino.h"
#define ELEMENTIC_USE_MQTT 0
#define InputChannels 7
#define OutputChannels 7
#ifndef ELEMENTIC_PIN_ASSIGNMENT_VERSION
#define ELEMENTIC_PIN_ASSIGNMENT_VERSION 0
#endif
#include "ElementicPinAssignment.h"
#define ELEMENTIC_SNPRINTF(...) ((void)0)
#define ELEMENTIC_PUBLISH_LITERAL(...) ((void)0)
#define ELEMENTIC_LOG(...) ((void)0)
enum { LOG_INFO = 1 };
static uint8_t OutputCounter, SwitchCounter;
static uint8_t OutputPin[8], OutputRelay[8], OutputType[8];
static uint8_t OutputValueMemory[8], OutputValueActual[8];
static uint8_t OutputMinValue[8], OutputMaxValue[8], OutputDefaultValue[8];
static uint16_t OutputSignalCountdown[8], OutputChannel[8];
static uint32_t OutputSignalLastTickMs[8];
static bool OutputRelayUpdate;
static int DMXstartupTimer;
static const int blinkingTimer = 8;
static uint8_t SwitchPin[8], InOutMatrixCouter[8], InOutMatrix[8][8];
static bool SwitchPressed[8], SwitchPressedExternal[8], SwitchDimDirection[8];
static uint16_t SwitchTimer[8];
static char msgmqtt2[160];
static int mqttFeedback, serialFeedback, dmxWrites, dmxFlushes;
static uint32_t testFeedbackDelayMs;
inline void SendOutputValueMQTT(int) { ++mqttFeedback; testMillis += testFeedbackDelayMs; }
inline void SendOutputValueSerial(int, int) { ++serialFeedback; }
inline void elementicMarkMqttUpdate(int) {}
inline void logging(int, const char*) {}
inline void DMXwrite(int, int) { ++dmxWrites; }
inline void DMXflush() { ++dmxFlushes; }
