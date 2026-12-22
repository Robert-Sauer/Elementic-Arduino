#pragma once
#include <stdint.h>
struct MockEeprom {
 uint8_t bytes[4096]; int size=4096, budget=-1, writes=0; bool commitOk=true;
 int length() const {return size;}
 uint8_t read(uint32_t at) const {return at<(uint32_t)size?bytes[at]:0xff;}
 void write(uint32_t at,uint8_t value){if(budget==0)return;if(budget>0)--budget;
   if(at<(uint32_t)size){bytes[at]=value;++writes;}}
 bool commit(){return commitOk;}
};
static MockEeprom EEPROM;
