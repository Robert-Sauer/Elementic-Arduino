#pragma once
#include "Arduino.h"
#include "ElementicContracts.h"
#define ELEMENTIC_PIN_ASSIGNMENT_VERSION 1
#include "ElementicPinAssignment.h"
#define InputChannels 7
#define OutputChannels 7
#define INOUT_MATRIX_COLS 8
#define ELEMENTIC_USE_MQTT 0
#define ELEMENTIC_INPUT_TOPIC_MAX_BYTES 13
#define ELEMENTIC_OUTPUT_TOPIC_MAX_BYTES 13
#define ELEMENTIC_INPUT_NAME_MAX_BYTES 9
#define ELEMENTIC_OUTPUT_NAME_MAX_BYTES 9
static uint8_t OutputCounter,OutputPin[8],OutputRelay[8],OutputType[8],OutputMinValue[8],OutputMaxValue[8],OutputDefaultValue[8],OutputValueActual[8];
static uint16_t OutputChannel[8];
static int SwitchCounter;
static uint8_t SwitchPin[8],InOutMatrixCouter[8],InOutMatrix[8][8];
static char Output_Name[8][10],Input_Name[8][10];
enum VariableType {DYNAMIC_STRING,DYNAMIC_PASSWORD,DYNAMIC_BYTE,DYNAMIC_BOOL,DYNAMIC_INT,DYNAMIC_IP};
struct DynamicVariable {String name;int priority;VariableType type;union{char strVal[128],passVal[128];uint8_t byteVal,ipVal[4];int intVal;}value;};
static DynamicVariable variables[1];
static int totalVariables=0,PriorityCounter=1;
static uint8_t DynamicVariableStatus[1];
static const uint64_t ELEMENTIC_FIRMWARE_PROJECT_ID=23;
enum {ELEMENTIC_STORAGE_COMPILED_ONLY,ELEMENTIC_STORAGE_VALID_SAVED,ELEMENTIC_STORAGE_RECOVERED,ELEMENTIC_STORAGE_CORRUPT,ELEMENTIC_STORAGE_MIGRATION_REQUIRED,ELEMENTIC_STORAGE_UNAVAILABLE};
static int elementicStorageStatus,EEPROMStorage;
inline int findVariableIndexByPriority(int){return -1;}
inline void elementicApplySharedMac(bool){}
void elementicLoadFactoryDefaults();
inline void ReadAllDataFromEEPROM(){}
typedef bool (*ElementicStoredRecordVisitor)(uint8_t,uint8_t,uint16_t,const uint8_t*,uint16_t,void*);
