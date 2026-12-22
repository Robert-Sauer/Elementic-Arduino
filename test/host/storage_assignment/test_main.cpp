#include "Elementic.h"
#include "EEPROM.h"
extern "C" void* memset(void* p,int v,size_t n){uint8_t* b=(uint8_t*)p;for(size_t i=0;i<n;++i)b[i]=(uint8_t)v;return p;}
extern "C" void* memcpy(void* p,const void* q,size_t n){uint8_t* b=(uint8_t*)p;const uint8_t* c=(const uint8_t*)q;for(size_t i=0;i<n;++i)b[i]=c[i];return p;}
extern "C" size_t strnlen(const char* p,size_t n){size_t i=0;while(i<n&&p[i])++i;return i;}
extern "C" int memcmp(const void* p,const void* q,size_t n){const uint8_t* b=(const uint8_t*)p;const uint8_t* c=(const uint8_t*)q;for(size_t i=0;i<n;++i)if(b[i]!=c[i])return b[i]-c[i];return 0;}
#include "ElementicContracts.cpp"
#include "ElementicPinAssignment.cpp"
#include "ElementicStorage.cpp"
void elementicLoadFactoryDefaults(){elementicResetPinAssignments();OutputCounter=1;SwitchCounter=1;OutputType[1]=2;OutputValueActual[1]=11;
 elementicSetOutputPin(1, ELEMENTIC_PIN_NONE);elementicSetRelayPin(1, 7);elementicSetInputPin(1, 8);}
static void reset(){EEPROM.size=4096;EEPROM.budget=-1;EEPROM.writes=0;EEPROM.commitOk=true;memset(EEPROM.bytes,255,4096);elementicLoadFactoryDefaults();}
static bool stateA(){return OutputValueActual[1]==11&&!elementicOutputPinAssigned(1)&&elementicRelayPinAssigned(1)&&OutputRelay[1]==7;}
static bool stateB(){return OutputValueActual[1]==73&&elementicOutputPinAssigned(1)&&OutputPin[1]==0&&!elementicRelayPinAssigned(1);}
static void setB(){OutputValueActual[1]=73;elementicSetOutputPin(1, 0);elementicSetRelayPin(1, ELEMENTIC_PIN_NONE);}
static uint8_t backup[4096],goldenFrameBuffer[128];
extern "C" uint32_t golden_buffer(){return reinterpret_cast<uint32_t>(goldenFrameBuffer);}
extern "C" uint32_t golden_frame(int version){
 const uint8_t oldPayload[8]={0,0,1,0,2,0,0,0},newPayload[8]={0,0,1,0,2,0,0,0};size_t length=0;
 elementic::encodeV2Frame(16,4660,version==3?newPayload:oldPayload,8,goldenFrameBuffer,128,&length,version);
 return static_cast<uint32_t>(length);
}
extern "C" int test_restart_and_defaults(){reset();if(!elementicSaveConfiguration())return 1;setB();if(!elementicSaveConfiguration())return 2;
 elementicLoadFactoryDefaults();if(!elementicLoadConfiguration()||!stateB())return 3;
 if(!elementicFactoryReset())return 4;setB();if(!elementicLoadConfiguration()||!stateA())return 5;return 0;}
extern "C" int test_every_byte_interruption(){reset();if(!elementicSaveConfiguration())return 1;memcpy(backup,EEPROM.bytes,4096);
 setB();EEPROM.writes=0;if(!elementicSaveConfiguration())return 2;int count=EEPROM.writes;
 for(int cut=0;cut<=count;++cut){memcpy(EEPROM.bytes,backup,4096);elementicLoadFactoryDefaults();setB();EEPROM.budget=cut;
   elementicSaveConfiguration();EEPROM.budget=-1;elementicLoadFactoryDefaults();
   if(!elementicLoadConfiguration()||(!stateA()&&!stateB()))return 1000+cut;
   if(EEPROM.bytes[4095]!=255)return 5000+cut;}
 return 0;}
static void oldImage(bool oversized=false){reset();EEPROM.size=oversized?400:4096;
 RecordWriter writer(true,32,configurationRegionSize()-1);emitU16(writer,0,0,1,0);emitU8(writer,0,1,1,2);emitU16(writer,0,2,1,7);emitU8(writer,0,8,1,11);emitU16(writer,1,0,1,8);
 if(oversized){for(uint16_t i=2;i<=7;++i){emitU16(writer,0,0,i,7);emitU8(writer,0,1,i,2);emitU16(writer,0,2,i,0);}}
 // Oversized fixtures need only a valid header/CRC to exercise overlap refusal.
 EEPROM.write(0,'E');EEPROM.write(1,'C');EEPROM.write(2,'F');EEPROM.write(3,'2');writeU16(4,2);writeU16(6,32);
 writeU32(8,3);writeU32(12,writer.position-32);writeU64(16,23);writeU16(24,1);writeU16(26,writer.records);writeU32(28,crcEeprom(0,32,writer.position-32));EEPROM.write(writer.position,0xa5);}
extern "C" int test_every_legacy_migration_interruption(){
 oldImage();if(!elementicLoadConfiguration())return 1;memcpy(backup,EEPROM.bytes,4096);
 setB();EEPROM.writes=0;if(!elementicSaveConfiguration())return 2;int count=EEPROM.writes;
 for(int cut=0;cut<=count;++cut){memcpy(EEPROM.bytes,backup,4096);elementicLoadFactoryDefaults();
   if(!elementicLoadConfiguration()||!stateA())return 3;setB();EEPROM.budget=cut;
   elementicSaveConfiguration();EEPROM.budget=-1;elementicLoadFactoryDefaults();
   if(!elementicLoadConfiguration()||(!stateA()&&!stateB()))return 1000+cut;
   if(EEPROM.bytes[4095]!=255)return 5000+cut;}
 return 0;
}
extern "C" int test_legacy_migration_is_explicit(){oldImage();int before=EEPROM.writes;
 if(!elementicLoadConfiguration()||!stateA()||EEPROM.writes!=before)return 1;
 if(!elementicSaveConfiguration())return 2;
 elementicLoadFactoryDefaults();if(!elementicLoadConfiguration()||!stateA())return 3;
 before=EEPROM.writes;if(!elementicLoadConfiguration()||EEPROM.writes!=before)return 4;return 0;}
extern "C" int test_full_legacy_image_is_not_overwritten(){oldImage(true);memcpy(backup,EEPROM.bytes,4096);EEPROM.writes=0;
 if(elementicSaveConfiguration()||EEPROM.writes)return 1;
 for(int i=0;i<EEPROM.size;++i)if(backup[i]!=EEPROM.bytes[i])return 2;return 0;}
extern "C" int test_capacity_and_generation_fail_before_writes(){reset();EEPROM.size=180;EEPROM.writes=0;if(elementicSaveConfiguration()||EEPROM.writes)return 1;
 reset();if(!elementicSaveConfiguration())return 2;writeU32(8,0xffffffff);writeU32(28,crcEeprom(0,32,readU32(12)));EEPROM.writes=0;
 if(elementicSaveConfiguration()||EEPROM.writes)return 3;return 0;}
extern "C" int test_ambiguous_generation_never_overwrites(){reset();if(!elementicSaveConfiguration())return 1;uint16_t half=slotSize();memcpy(EEPROM.bytes+half,EEPROM.bytes,half);EEPROM.writes=0;
 if(elementicSaveConfiguration()||EEPROM.writes||elementicLoadConfiguration())return 2;return 0;}
extern "C" int test_noncanonical_record_rejected_before_application(){reset();if(!elementicSaveConfiguration())return 1;
 // First pin assignment is offset 38. Retain a valid CRC so semantic validation is tested.
 EEPROM.write(39,1);writeU32(28,crcEeprom(0,32,readU32(12)));OutputValueActual[1]=99;
 if(elementicLoadConfiguration()||OutputValueActual[1]!=99)return 2;return 0;}
extern "C" int test_old_and_new_wire_are_distinct(){uint8_t payload[3]={1,0,0},a[64],b[64],body[64];size_t na=0,nb=0;elementic::V2FrameView frame={};
 if(elementic::encodeV2Frame(16,1,payload,3,a,64,&na)!=elementic::V2_CODEC_OK)return 1;
 if(elementic::encodeV2Frame(16,1,payload,3,b,64,&nb,3)!=elementic::V2_CODEC_OK)return 2;
 if(a[4]!=2||b[4]!=3)return 3;
 if(elementic::decodeV2Frame(b,nb,body,64,&frame)!=elementic::V2_CODEC_OK||frame.version!=3)return 4;
 b[4]=2;if(elementic::decodeV2Frame(b,nb,body,64,&frame)!=elementic::V2_CODEC_BAD_CRC)return 5;return 0;}
