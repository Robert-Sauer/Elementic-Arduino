/*
 * Elementic.h
 *
 * Central public header for the Elementic library. Declares shared constants, data structures, global state, and public function prototypes.
 */

#pragma once
#include <Arduino.h>

// Keep constant diagnostics and printf-style format strings out of AVR SRAM.
// Other supported Arduino architectures memory-map their literal pool, so the
// same call sites keep using ordinary pointers there.
#if defined(ARDUINO_ARCH_AVR)
  #define ELEMENTIC_FLASH_TEXT(value) F(value)
  #define ELEMENTIC_SNPRINTF(destination, capacity, format, ...) \
    snprintf_P((destination), (capacity), PSTR(format), ##__VA_ARGS__)
  #define ELEMENTIC_SPRINTF(destination, format, ...) \
    sprintf_P((destination), PSTR(format), ##__VA_ARGS__)
#else
  #define ELEMENTIC_FLASH_TEXT(value) value
  #define ELEMENTIC_SNPRINTF(destination, capacity, format, ...) \
    snprintf((destination), (capacity), (format), ##__VA_ARGS__)
  #define ELEMENTIC_SPRINTF(destination, format, ...) \
    sprintf((destination), (format), ##__VA_ARGS__)
#endif

// Elementic-generated projects expose immutable compile-time feature choices
// through this optional header. Historical/manual sketches do not have it and
// keep the 1.x behavior with all platform-supported features available.
#if defined(__has_include)
  #if __has_include(<ProjectVariablesAutomated.h>)
#include <ProjectVariablesAutomated.h>
  #endif
#endif

#ifndef ELEMENTIC_PROJECT_VARIABLES_VERSION
  #define ELEMENTIC_PROJECT_VARIABLES_VERSION 1
#endif
#ifndef ELEMENTIC_FEATURE_WIFI
  #define ELEMENTIC_FEATURE_WIFI 1
#endif
#ifndef ELEMENTIC_FEATURE_ETHERNET
  #define ELEMENTIC_FEATURE_ETHERNET 1
#endif
#ifndef ELEMENTIC_FEATURE_MQTT
  #define ELEMENTIC_FEATURE_MQTT 1
#endif

#include "deviceIdentification.h"

#define ELEMENTIC_USE_WIFI (ELEMENTIC_HAS_WIFI && ELEMENTIC_FEATURE_WIFI)
#define ELEMENTIC_USE_ETHERNET (ELEMENTIC_HAS_ETHERNET && ELEMENTIC_FEATURE_ETHERNET)
#define ELEMENTIC_USE_NETWORK (ELEMENTIC_USE_WIFI || ELEMENTIC_USE_ETHERNET)
#define ELEMENTIC_USE_MQTT (ELEMENTIC_FEATURE_MQTT && ELEMENTIC_USE_NETWORK)
#define ELEMENTIC_FEATURE_COMPOSITION_VERSION 1

#if ELEMENTIC_FEATURE_WIFI && !ELEMENTIC_HAS_WIFI && ELEMENTIC_PROJECT_VARIABLES_VERSION >= 2
  #error "The project enables Wi-Fi, but the selected target has no Wi-Fi driver"
#endif
#if ELEMENTIC_FEATURE_ETHERNET && !ELEMENTIC_HAS_ETHERNET && ELEMENTIC_PROJECT_VARIABLES_VERSION >= 2
  #error "The project enables Ethernet, but the selected target has no Ethernet driver"
#endif
#if ELEMENTIC_FEATURE_MQTT && !ELEMENTIC_USE_NETWORK && ELEMENTIC_PROJECT_VARIABLES_VERSION >= 2
  #error "The project enables MQTT without an enabled network transport"
#endif

extern const uint16_t ELEMENTIC_DEVICEID;   // generated main.cpp metadata block

#include <stdint.h>
#include <stdbool.h>

#if ELEMENTIC_USE_MQTT
#include <Client.h>
#include <PubSubClient.h>
#endif
#include <string.h>
#include "ElementicContracts.h"

#ifndef ELEMENTIC_WIRE_PROTOCOL_VERSION
  // The numeric-v1 producer is the safe rollout default. A project may select
  // v2 only after its Android population includes the v2 codec.
  #define ELEMENTIC_WIRE_PROTOCOL_VERSION 1
#endif

#if ELEMENTIC_WIRE_PROTOCOL_VERSION < 1 || ELEMENTIC_WIRE_PROTOCOL_VERSION > 3
  #error "ELEMENTIC_WIRE_PROTOCOL_VERSION must be 1, 2 or 3"
#endif
#define ELEMENTIC_PIN_ASSIGNMENT_ABI 1
#ifndef ELEMENTIC_PIN_ASSIGNMENT_VERSION
#define ELEMENTIC_PIN_ASSIGNMENT_VERSION (ELEMENTIC_WIRE_PROTOCOL_VERSION == 3 ? 1 : 0)
#endif
#if ELEMENTIC_PIN_ASSIGNMENT_VERSION != 0 && ELEMENTIC_PIN_ASSIGNMENT_VERSION != 1
#error "Unsupported pin assignment contract"
#endif
#if (ELEMENTIC_PIN_ASSIGNMENT_VERSION == 1) != (ELEMENTIC_WIRE_PROTOCOL_VERSION == 3)
#error "Explicit pin assignment requires wire V3; legacy projects must retain V1/V2"
#endif
#include "ElementicPinAssignment.h"

#if ELEMENTIC_USE_MQTT
extern Client& netClient;
extern PubSubClient mqttClient;
#endif

/* Constants */ 
// multiple setups for different microcontrollers!

#include "ElementicLimits.h"

#if defined(ARDUINO_ARCH_AVR)
  #define MAX_STRING_LENGTH 32
  #define ELEMENTIC_DEFAULT_NAME_MAX_BYTES 9
  #define ELEMENTIC_DEFAULT_TOPIC_MAX_BYTES 13
#else
  #define MAX_STRING_LENGTH 100
  #define ELEMENTIC_DEFAULT_NAME_MAX_BYTES 13
  #define ELEMENTIC_DEFAULT_TOPIC_MAX_BYTES 19
#endif

// Generated Device headers may override each visible UTF-8 byte limit. Manual
// sketches retain the conservative platform defaults above.
#ifndef ELEMENTIC_INPUT_NAME_MAX_BYTES
  #define ELEMENTIC_INPUT_NAME_MAX_BYTES ELEMENTIC_DEFAULT_NAME_MAX_BYTES
#endif
#ifndef ELEMENTIC_INPUT_TOPIC_MAX_BYTES
  #define ELEMENTIC_INPUT_TOPIC_MAX_BYTES ELEMENTIC_DEFAULT_TOPIC_MAX_BYTES
#endif
#ifndef ELEMENTIC_OUTPUT_NAME_MAX_BYTES
  #define ELEMENTIC_OUTPUT_NAME_MAX_BYTES ELEMENTIC_DEFAULT_NAME_MAX_BYTES
#endif
#ifndef ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES
  #define ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES ELEMENTIC_DEFAULT_TOPIC_MAX_BYTES
#endif

#if ELEMENTIC_INPUT_NAME_MAX_BYTES < 1 || ELEMENTIC_INPUT_NAME_MAX_BYTES > 63 || \
    ELEMENTIC_OUTPUT_NAME_MAX_BYTES < 1 || ELEMENTIC_OUTPUT_NAME_MAX_BYTES > 63
  #error "Elementic input/output name limits must be 1..63 UTF-8 bytes"
#endif
#if ELEMENTIC_INPUT_TOPIC_MAX_BYTES < 1 || ELEMENTIC_INPUT_TOPIC_MAX_BYTES > 127 || \
    ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES < 1 || ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES > 127
  #error "Elementic input/output MQTT topic limits must be 1..127 UTF-8 bytes"
#endif

#define ELEMENTIC_INPUT_NAME_CAPACITY (ELEMENTIC_INPUT_NAME_MAX_BYTES + 1)
#define ELEMENTIC_INPUT_TOPIC_CAPACITY (ELEMENTIC_INPUT_TOPIC_MAX_BYTES + 1)
#define ELEMENTIC_OUTPUT_NAME_CAPACITY (ELEMENTIC_OUTPUT_NAME_MAX_BYTES + 1)
#define ELEMENTIC_OUTPUT_TOPIC_CAPACITY (ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES + 1)
// Backward-compatible shared capacities for third-party sketches.
#define MAXNAMELENGTH ((ELEMENTIC_INPUT_NAME_CAPACITY > ELEMENTIC_OUTPUT_NAME_CAPACITY) ? ELEMENTIC_INPUT_NAME_CAPACITY : ELEMENTIC_OUTPUT_NAME_CAPACITY)
#define ELEMENTIC_EFFECTIVE_INPUT_TOPIC_MAX_BYTES (ELEMENTIC_USE_MQTT ? ELEMENTIC_INPUT_TOPIC_MAX_BYTES : 0)
#define ELEMENTIC_EFFECTIVE_OUTPUT_TOPIC_MAX_BYTES (ELEMENTIC_USE_MQTT ? ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES : 0)
#define MAXTOPICLENGTH ((ELEMENTIC_INPUT_TOPIC_CAPACITY > ELEMENTIC_OUTPUT_TOPIC_CAPACITY) ? ELEMENTIC_INPUT_TOPIC_CAPACITY : ELEMENTIC_OUTPUT_TOPIC_CAPACITY)




#define DMX_MAX           10
#define TOTAL_STRINGS     6
#define TOTAL_BYTES       2
#define TOTAL_INTS        2
#define TOTAL_IPS         3
#define TOTAL_PASSWORDS   2
#define TOTAL_BOOLS       (2 + ELEMENTIC_USE_WIFI + ELEMENTIC_USE_ETHERNET)
#define TOTAL_DYNAMICVARIABLES       TOTAL_STRINGS+TOTAL_BYTES+TOTAL_INTS+TOTAL_IPS+TOTAL_PASSWORDS+TOTAL_BOOLS


#define INOUT_MATRIX_COLS  5

/* Enums */
enum SystemType {
    IDLE = 0, BOOTING, ETHERNET, MQTT, SYSTEM_ERROR,
    UPTIME, COMMAND, EEPROMBYTES, RAMBYTES, DEVICETYPE,
    NUMOUTPUTS, MAXOUTPUTS, NUMINPUTS, MAXINPUTS, DELETEOUTPUT, DELETEINPUT, MAXCHARNAME, MAXCHARTOPIC, PROJECTID,
    MAXOUTPUTNAME, MAXOUTPUTTOPIC, MAXINPUTNAME, MAXINPUTTOPIC
};

enum CommandType {
    REBOOT = 0, RAMTOEEPROM, EEPROMTORAM, FACTORYSETTINGS, CLEARERROR
};

enum VariableType {
    DYNAMIC_STRING = 0, DYNAMIC_BYTE, DYNAMIC_INT, DYNAMIC_IP, DYNAMIC_PASSWORD, DYNAMIC_BOOL
};

enum VariableModify {
    Output = 0, Input, Generic
};

enum VariableStatusFlag : byte {
    STATUS_GRAYED   = 1 << 0,   // BIT0
    STATUS_READONLY = 1 << 1,   // BIT1
    STATUS_HIDDEN   = 1 << 2,   // BIT2
    STATUS_NODELETE = 1 << 3    // BIT3
};

enum VariableContainerType : byte {
    VARIABLE_OUTPUT  = 0,
    VARIABLE_INPUT   = 1,
    VARIABLE_DYNAMIC = 2
};

/* Variable structures */
union VariableValue {
    char strVal[MAX_STRING_LENGTH];
    uint8_t byteVal;
    int intVal;
    uint8_t ipVal[4];
    char passVal[MAX_STRING_LENGTH];
    bool boolVal;
};

struct DynamicVariable {
    VariableType type;
    String name;
    VariableValue value;
    int priority;
};

/* MQTT topic suffixes */
#if ELEMENTIC_USE_MQTT
extern const char onoffset[]            PROGMEM;
extern const char onoffstatus[]         PROGMEM;
extern const char dimvalue_set[]        PROGMEM;
extern const char dimvalue_status[]     PROGMEM;
extern const char color_status[]        PROGMEM;
extern const char color_set[]           PROGMEM;
extern const char defaultvalue_status[] PROGMEM;
extern const char defaultvalue_set[]    PROGMEM;

#endif

/* Global PROGMEM Int */

extern const int device_type PROGMEM;
extern const long projectid;

// Generated-code metadata ABI 1. Elementic.h is the single declaration point;
// generated main.cpp supplies the strong definitions. Weak manual defaults
// keep historical sketches buildable and report firmware Project ID zero
// rather than truncating legacy projectid.
extern const uint16_t ELEMENTIC_METADATA_ABI;
extern const uint64_t ELEMENTIC_FIRMWARE_PROJECT_ID;
extern const uint32_t ELEMENTIC_PROJECT_REVISION;
extern const uint16_t ELEMENTIC_CONFIG_SCHEMA;
extern const uint32_t ELEMENTIC_TARGET_REVISION;
extern const char ELEMENTIC_TARGET_PROFILE[49];
extern const char ELEMENTIC_MCU_FAMILY[17];
extern const char ELEMENTIC_APP_VERSION[32];
extern const char ELEMENTIC_BUILD_ULID[27];
extern const char ELEMENTIC_RELEASE_ULID[27];
extern const char ELEMENTIC_LIBRARY_VERSION[];
extern const uint16_t ELEMENTIC_STORAGE_SCHEMA;

/* Global variables */
extern uint8_t OutputPin[OutputChannels+1];
extern uint8_t OutputChannel[OutputChannels+1];
extern uint8_t OutputRelay[OutputChannels+1];
extern uint8_t OutputType[OutputChannels+1];
extern uint8_t Relay[10];
extern uint8_t TotalRelays;
extern uint8_t DMXValue[255];
extern uint8_t DMXTotal;
extern uint8_t OutputValueMemory[OutputChannels+1];
extern uint8_t OutputValueActual[OutputChannels+1];
extern uint8_t OutputMinValue[OutputChannels+1];
extern uint8_t OutputMaxValue[OutputChannels+1];
extern uint8_t OutputDefaultValue[OutputChannels+1];
extern uint8_t OutputRedValue[OutputChannels+1];
extern uint8_t OutputGreenValue[OutputChannels+1];
extern uint8_t OutputBlueValue[OutputChannels+1];
extern uint8_t OutputRedMemory[OutputChannels+1];
extern uint8_t OutputGreenMemory[OutputChannels+1];
extern uint8_t OutputBlueMemory[OutputChannels+1];
extern uint8_t OutputStatus[OutputChannels+1];
#if ELEMENTIC_USE_MQTT
extern bool MQTTUpdate[OutputChannels+1];
#endif
extern uint16_t OutputSignalCountdown[OutputChannels+1];
extern uint32_t OutputSignalLastTickMs[OutputChannels+1];
extern int blinkingTimer;
extern bool OutputRelayUpdate;
extern uint8_t OutputCounter;
extern int SwitchCounter;
extern uint8_t SwitchPin[InputChannels+1];
extern uint8_t SwitchPressedExternal[InputChannels+1];
extern uint8_t SwitchPressed[InputChannels+1];
extern bool SwitchDimDirection[InputChannels+1];
extern int SwitchTimer[InputChannels+1];
extern uint8_t InOutMatrixCouter[InputChannels+1];
extern uint8_t InOutMatrix[InputChannels+1][INOUT_MATRIX_COLS];
extern uint8_t InputStatus[InputChannels+1];
#if ELEMENTIC_USE_MQTT
extern char MQTT_Output[OutputChannels+1][ELEMENTIC_OUTPUT_TOPIC_CAPACITY];
#endif
#if ELEMENTIC_USE_MQTT
extern char MQTT_Input[InputChannels+1][ELEMENTIC_INPUT_TOPIC_CAPACITY];
#endif
// extern char MQTT_Name[OutputChannels][10]; //27-11-2025 overbodig??
extern char Output_Name[OutputChannels+1][ELEMENTIC_OUTPUT_NAME_CAPACITY];
extern char Input_Name[InputChannels+1][ELEMENTIC_INPUT_NAME_CAPACITY];
extern uint8_t dimvalue0;
extern uint8_t state;
extern uint8_t DMXBuffer[DMX_MAX];
extern uint8_t incomingByte;
extern uint8_t incomingdata[500];
extern int data_index;
extern uint8_t databuffersize;
extern int databufferposition;
extern int SerialCommand;
extern int DeleteInput;
extern int DeleteOutput;
extern int EEPROMStorage;
extern int DMXstartupTimer;
#if ELEMENTIC_USE_MQTT
extern int MQTTBurstProtection;
#endif
extern char msgmqtt[80];
extern char msgmqtt2[80];
extern int loopcounter;
extern int loopcounter2;
extern int loopcounter3;

extern bool logtoMQTT;
extern bool logtoSerial;
extern bool WIFIConnected;
extern bool EthernetConnected;
extern bool networkConnected;

enum ElementicMacStatus : uint8_t {
    ELEMENTIC_MAC_VALID = 0,
    ELEMENTIC_MAC_CORRECTED = 1,
    ELEMENTIC_MAC_PROVISIONING_REQUIRED = 2,
    ELEMENTIC_MAC_ADAPTER_UNSUPPORTED = 3
};

enum ElementicStorageStatus : uint8_t {
    ELEMENTIC_STORAGE_COMPILED_ONLY = 0,
    ELEMENTIC_STORAGE_VALID_SAVED = 1,
    ELEMENTIC_STORAGE_RECOVERED = 2,
    ELEMENTIC_STORAGE_CORRUPT = 3,
    ELEMENTIC_STORAGE_MIGRATION_REQUIRED = 4,
    ELEMENTIC_STORAGE_UNAVAILABLE = 5
};

extern ElementicMacStatus elementicMacStatus;
extern ElementicStorageStatus elementicStorageStatus;

#if ELEMENTIC_PROJECT_VARIABLES_VERSION < 2
  extern const char MQTTName[];
  extern const char MQTTServer[];
  extern const char MQTTUsername[];
  extern const char MQTTPassword[];

  extern const uint8_t factorymac[];
  extern const bool factoryDHCP;
  extern const uint8_t factoryip[];
  extern const uint8_t factorygateway[];
  extern const uint8_t factorysubnet[];
  extern const char factoryhostname[];
  extern const char factorySSID[];
  extern const char factoryWIFIPassword[];
#endif

/* Dynamic variable system */
extern const int totalVariables;
extern DynamicVariable variables[];
extern uint8_t DynamicVariableStatus[TOTAL_DYNAMICVARIABLES];
extern byte PriorityCounter;
extern bool DynamicVariablesUpdated;

/* Function declarations */
extern void input();
extern void output();
extern void output10ms();
extern void setrelays();
extern void serialloop();
extern void ElementicLoop();
extern void serialsetup();
extern void SendOutputValueSerial(byte id, byte value);
extern void SendOutputValueMQTT(byte id);
extern void SendSystem(SystemType systemTypeVal, int value);
extern void SendSystemInBatch(SystemType systemTypeVal, int value);
extern void SendStatus(byte type1, byte protocolId, byte statusValue);
extern void DefineString(const String& varName, const char val[20], int priority);
extern void DefineByte(const String& varName, byte val, int priority);
extern void DefineInt(const String& varName, int val, int priority);
extern void DefinePassword(const String& varName, const char* val, int priority);
extern void DefineIP(const String& varName, byte ip1, byte ip2, byte ip3, byte ip4, int priority);
extern void DefineBool(const String& varName, bool val, int priority);
extern int findVariableIndexByName(const String& varName);
extern void ModifyVariableStatus(byte type1, byte ID, const String& genericName, byte statusFlag, bool value);
extern bool IsVariableStatusSet(byte type1, byte ID, const String& genericName, byte statusFlag);
extern bool SetStringValue(const String& varName, const char* newVal);
extern bool SetByteValue(const String& varName, byte newVal);
extern bool SetIntValue(const String& varName, int newVal);
extern bool SetIPValue(const String& varName, byte ip1, byte ip2, byte ip3, byte ip4);
extern bool SetPasswordValue(const String& varName, const char* newVal);
extern bool SetBoolValue(const String& varName, bool newVal);

extern void ReadAllDataFromEEPROM();
extern void SendAllData(bool ER, bool SD, bool MEM);
extern void DMXwrite(int channel, uint8_t value);
extern void DMXflush();
extern void outputsetup();
extern void reconnect();
extern void MQTTSubscribe();
extern void MQTTLoop();
extern void MQTTSetupClient();
extern void MQTTSetupVariables();
extern bool elementicMqttEnabled();
extern bool elementicMqttConnected();
extern bool elementicMqttPublish(const char* topic, const char* payload);
extern void elementicMarkMqttUpdate(uint8_t id);
extern bool elementicWifiEnabled();
extern bool elementicEthernetEnabled();
extern void callback(char* topic, byte* payload, unsigned int length) ;
extern void ElementicSetup();
extern void outputsetupvariables();
extern void inputsetupvariables();
extern void genericsetupvariables();
extern void connectNetwork();
extern int freeRam();
// extern void logging(LogLevel level, char text[50]);
extern void serialwrite(byte i);
extern void networkCheckLoop();
extern void setupNetwork();
extern void DMXstart();
extern void ResetDynamicVariables();
extern void elementicResetConfigurationToEmpty();
extern void elementicLoadFactoryDefaults();
extern bool elementicApplySharedMac(bool persist);
extern bool elementicGetEffectiveMac(uint8_t out[6]);
extern bool elementicProvisionMac(const uint8_t mac[6], const char unitUlid[27]);
extern void elementicEnterMacReprovisioning();
extern bool elementicSaveConfiguration();
extern bool elementicLoadConfiguration();
extern bool elementicFactoryReset();
typedef bool (*ElementicStoredRecordVisitor)(uint8_t category, uint8_t field,
                                             uint16_t item,
                                             const uint8_t* value,
                                             uint16_t length,
                                             void* context);
extern bool elementicVisitSavedConfiguration(ElementicStoredRecordVisitor visitor,
                                              void* context,
                                              uint32_t* generation,
                                              uint16_t* recordCount);
// extern void DMXSend();

static inline bool startsWith(const char* s, const char* prefix) {
  if (!s || !prefix) return false;
  size_t n = strlen(prefix);
  return strncmp(s, prefix, n) == 0;
}

#if defined(ARDUINO_ARCH_AVR)

#include <avr/pgmspace.h>

  static inline bool streq_P(const char* ram, PGM_P pgm) {
    return strcmp_P(ram, pgm) == 0;
  }

#elif defined(ESP8266)

#include <pgmspace.h>

  static inline bool streq_P(const char* ram, PGM_P pgm) {
    return strcmp_P(ram, pgm) == 0;
  }

#else

  // On ESP32 and most other modern cores PROGMEM is RAM-mapped
  #ifndef PROGMEM
    #define PROGMEM
  #endif

  static inline bool streq_P(const char* ram, const char* pgm) {
    return strcmp(ram, pgm) == 0;
  }

#endif

/* Helpers */
extern int findVariableIndexByPriority(int targetPriority);
extern String GetStringValue(const String& varName);
extern byte GetByteValue(const String& varName);
extern int GetIntValue(const String& varName);
extern byte* GetIPValue(const String& varName);
extern String GetPasswordValue(const String& varName);
extern bool GetBoolValue(const String& varName);
extern int GetPriority(const String& varName);

enum LogLevel : uint8_t { LOG_INFO=0, LOG_CAUTION=1, LOG_WARNING=2 };
//extern void logging(LogLevel level, char text[50]); 2026-02-14
extern void logging(LogLevel level, const char* text);
extern void sendSerialLog(LogLevel level, const char* text);
#if defined(ARDUINO_ARCH_AVR)
extern void logging(LogLevel level, const __FlashStringHelper* text);
extern void sendSerialLog(LogLevel level, const __FlashStringHelper* text);
#endif

// Use this macro only with a string literal. Runtime char buffers continue to
// call logging() directly through the existing const char* overload.
#define ELEMENTIC_LOG(level, literal) logging((level), ELEMENTIC_FLASH_TEXT(literal))

#if !ELEMENTIC_USE_MQTT
#define ELEMENTIC_PUBLISH_LITERAL(topic, literal) elementicMqttPublish(0, 0)
#elif defined(ARDUINO_ARCH_AVR)
extern bool elementicPublishFlash(const char* topic, const __FlashStringHelper* payload);
#define ELEMENTIC_PUBLISH_LITERAL(topic, literal) \
  elementicPublishFlash((topic), F(literal))
#else
#define ELEMENTIC_PUBLISH_LITERAL(topic, literal) \
  elementicMqttPublish((topic), (literal))
#endif
