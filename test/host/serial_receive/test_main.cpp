// Runs the production shared receive loop with a recorded serial transport.
#include <stddef.h>
#include <stdint.h>
extern "C" void* memset(void* p,int v,size_t n){auto b=(uint8_t*)p;for(size_t i=0;i<n;++i)b[i]=(uint8_t)v;return p;}
extern "C" void* memcpy(void* p,const void* q,size_t n){auto b=(uint8_t*)p;auto c=(const uint8_t*)q;for(size_t i=0;i<n;++i)b[i]=c[i];return p;}
extern "C" void* memmove(void* p,const void* q,size_t n){auto b=(uint8_t*)p;auto c=(const uint8_t*)q;if(b<c){for(size_t i=0;i<n;++i)b[i]=c[i];}else{while(n){--n;b[n]=c[n];}}return p;}
extern "C" int memcmp(const void* p,const void* q,size_t n){auto b=(const uint8_t*)p;auto c=(const uint8_t*)q;for(size_t i=0;i<n;++i)if(b[i]!=c[i])return b[i]-c[i];return 0;}
#include "ElementicContracts.cpp"
#define MAX_SERIAL_BUFFER 500
#define ELEMENTIC_LOG(...) ((void)0)
static uint8_t incomingdata[MAX_SERIAL_BUFFER];
static int data_index, incomingByte;
struct SerialTransport {
 uint8_t bytes[1000]; int length, offset;
 int available(){return length-offset;}
 int read(){return bytes[offset++];}
 void flush(){}
 void append(const uint8_t* p,size_t n){for(size_t i=0;i<n;++i)bytes[length++]=p[i];}
} Serial;
static int announcements, received, rejected;
static uint16_t sequences[10];
static uint8_t durationLow, durationHigh;
static void sendProtocolAnnouncement(){++announcements;}
static void processV2Frame(const uint8_t* p,size_t n){
 uint8_t body[elementic::V2_MAX_BODY];elementic::V2FrameView frame={};
 if(elementic::decodeV2Frame(p,n,body,sizeof(body),&frame)!=elementic::V2_CODEC_OK){++rejected;return;}
 sequences[received++]=frame.sequence;
 if(frame.kind==0x10 && frame.payloadLength==7){
  if(frame.payload[1]==3)durationLow=frame.payload[6];
  if(frame.payload[1]==4)durationHigh=frame.payload[6];
 }
}
// Generated directly from serial.cpp; no copied parser implementation.
#include "receiver-under-test.inc"
static void reset(){Serial.length=Serial.offset=0;data_index=announcements=received=rejected=0;durationLow=durationHigh=0;}
static size_t frame(uint8_t* out,uint8_t field,uint8_t value,uint16_t sequence,int version=ELEMENTIC_WIRE_PROTOCOL_VERSION){
 uint8_t payload[]={0,field,4,0,1,0,value};size_t n=0;
 elementic::encodeV2Frame(0x10,sequence,payload,sizeof(payload),out,elementic::V2_MAX_FRAME,&n,version);return n;
}
static void queue(uint8_t field,uint8_t value,uint16_t sequence,int version=ELEMENTIC_WIRE_PROTOCOL_VERSION){uint8_t out[elementic::V2_MAX_FRAME];size_t n=frame(out,field,value,sequence,version);Serial.append(out,n);}
extern "C" int test_single_frame(){reset();queue(3,184,11);serialloop();return received!=1||rejected||data_index||durationLow!=184;}
extern "C" int test_batched_signal_duration(){
 reset();queue(3,184,11);queue(4,11,12);serialloop();serialloop();
 return received!=2||sequences[0]!=11||sequences[1]!=12||((durationHigh<<8)|durationLow)!=3000||data_index;
}
extern "C" int test_complete_then_partial(){
 reset();uint8_t out[elementic::V2_MAX_FRAME];size_t n=frame(out,4,11,12);
 queue(3,184,11);Serial.append(out,8);serialloop();
 Serial.append(out+8,n-8);serialloop();return received!=2||durationHigh!=11||data_index;
}
extern "C" int test_every_fragment_boundary(){
 uint8_t out[elementic::V2_MAX_FRAME];size_t n=frame(out,3,83,11);
 for(size_t split=1;split<n;++split){reset();Serial.append(out,split);serialloop();if(received)return 1;Serial.append(out+split,n-split);serialloop();if(received!=1||durationLow!=83||data_index)return 2;}return 0;
}
extern "C" int test_three_frames_in_order(){reset();queue(3,184,11);queue(4,11,12);queue(8,1,13);for(int i=0;i<3;++i)serialloop();return received!=3||sequences[0]!=11||sequences[1]!=12||sequences[2]!=13||data_index;}
extern "C" int test_discovery_keeps_following_commands(){reset();Serial.append((const uint8_t*)"REQ01",5);queue(3,184,11);queue(4,11,12);for(int i=0;i<3;++i)serialloop();return announcements!=1||received!=2||data_index;}
extern "C" int test_wrong_version_keeps_next_frame(){reset();queue(3,1,10,ELEMENTIC_WIRE_PROTOCOL_VERSION==3?2:3);queue(4,11,11);serialloop();serialloop();return received!=1||sequences[0]!=11||durationLow||durationHigh!=11||data_index;}
extern "C" int test_noise_then_two_frames(){reset();Serial.append((const uint8_t*)"noise",5);queue(3,184,11);queue(4,11,12);serialloop();serialloop();return received!=2||data_index;}
extern "C" int test_overflow_recovers(){reset();for(int i=0;i<501;++i)Serial.bytes[Serial.length++]='x';serialloop();if(data_index)return 1;queue(3,184,11);serialloop();return received!=1||durationLow!=184||data_index;}
