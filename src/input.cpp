/*
 * input.cpp
 *
 * Implements input scanning, button state handling, and input-to-output actions driven by the Elementic mapping matrix.
 */

#include <Arduino.h>
#include "Elementic.h"

void input(){
for (uint8_t i=1; i <= SwitchCounter; i++){
    // Skip unassigned roles. ABI1 can explicitly assign GPIO0 only when the
    // target permits it; legacy AVR zero remains unassigned (Serial RX).
    if (!elementicInputPinAssigned(i)) continue;

#if ELEMENTIC_USE_MQTT
    char suffixBuf[32];
#endif
    if(digitalRead(SwitchPin[i])==HIGH||SwitchPressedExternal[i]){
        if(SwitchPressed[i]==false){
            ELEMENTIC_SNPRINTF(msgmqtt2, sizeof(msgmqtt2),
                               "Switch pressed: %u", static_cast<unsigned>(i));
            logging(LOG_INFO, msgmqtt2);
            ELEMENTIC_PUBLISH_LITERAL(MQTT_Input[i], "PRESSED");
            SwitchPressed[i] = true;
            for (uint8_t j = 0; j < InOutMatrixCouter[i]; j++){
                if(OutputType[InOutMatrix[i][j]]==1||OutputType[InOutMatrix[i][j]]==5||OutputType[InOutMatrix[i][j]]==7){ //Lamp aan/uit, //Lamp aan/uit (Ext.) + 15-12-2025 Signal Pulse
                    if (OutputValueActual[InOutMatrix[i][j]]==0){
                        OutputValueActual[InOutMatrix[i][j]]=1;
                        SendOutputValueSerial(InOutMatrix[i][j], 1);
                        }
                    else{
                        OutputValueActual[InOutMatrix[i][j]]=0;
                        SendOutputValueSerial(InOutMatrix[i][j], 0);
                        }

                    // 29-03-2020 - Hier nog naar toe verplaatsen na testen type 2 en 4 , mqqt status
                    }
                if(OutputType[InOutMatrix[i][j]]==2||OutputType[InOutMatrix[i][j]]==4||OutputType[InOutMatrix[i][j]]==6){//Lamp PWM, LAMP DMX, Lamp PWM (Ext.)
                    if (OutputValueActual[InOutMatrix[i][j]]<=OutputMaxValue[InOutMatrix[i][j]]/2){
                        SwitchDimDirection[i] = true;
                        }
                    else{
                        SwitchDimDirection[i] = false;
                        }
                    }
                if(OutputType[InOutMatrix[i][j]]==3){ //RGB DMX

                    }
                }
            }

        else
            {
            SwitchTimer[i]++;

            for (uint8_t j = 0; j < InOutMatrixCouter[i]; j++)
                {
                 if(OutputType[InOutMatrix[i][j]]==1||OutputType[InOutMatrix[i][j]]==5||OutputType[InOutMatrix[i][j]]==7){ //Lamp aan/uit, //Lamp aan/uit (Ext.) + 15-12-2025 Signal Pulse

                    }
                if(OutputType[InOutMatrix[i][j]]==2||OutputType[InOutMatrix[i][j]]==4||OutputType[InOutMatrix[i][j]]==6){//Lamp PWM, LAMP DMX, Lamp PWM (Ext.)
                    if (SwitchTimer[i]>100){
                        if (!SwitchDimDirection[i]){
                            if (OutputValueActual[InOutMatrix[i][j]]>OutputMinValue[InOutMatrix[i][j]]){
                                OutputValueActual[InOutMatrix[i][j]]--;
#if ELEMENTIC_USE_MQTT
                                strcpy_P(suffixBuf, dimvalue_status);
                                ELEMENTIC_SNPRINTF(msgmqtt, sizeof(msgmqtt), "%s%s", MQTT_Output[InOutMatrix[i][j]], suffixBuf); //29-03-2020 verplaatst naar input/mqqt callback 08-12-2025 terug verplaatst
                                ELEMENTIC_SNPRINTF(msgmqtt2, 20 ,"%d",OutputValueActual[InOutMatrix[i][j]]);
                                elementicMqttPublish(msgmqtt,msgmqtt2);
#endif
                                }
                            }
                        else{
                            if (OutputValueActual[InOutMatrix[i][j]]<OutputMaxValue[InOutMatrix[i][j]]){
                                OutputValueActual[InOutMatrix[i][j]]++;
#if ELEMENTIC_USE_MQTT
                                strcpy_P(suffixBuf, dimvalue_status);
                                ELEMENTIC_SNPRINTF(msgmqtt, sizeof(msgmqtt), "%s%s", MQTT_Output[InOutMatrix[i][j]], suffixBuf); //29-03-2020 verplaatst naar input/mqqt callback 08-12-2025 terug verplaatst
                                ELEMENTIC_SNPRINTF(msgmqtt2, 20 ,"%d",OutputValueActual[InOutMatrix[i][j]]);
                                elementicMqttPublish(msgmqtt,msgmqtt2);
#endif
                                }
                            }
                        if(OutputType[InOutMatrix[i][j]]==2||OutputType[InOutMatrix[i][j]]==4){ // 29-03-2020 - hier geplaatst om bij output weg te halen
                            elementicMarkMqttUpdate(InOutMatrix[i][j]);
                            }

                        SendOutputValueSerial(InOutMatrix[i][j], OutputValueActual[InOutMatrix[i][j]]);
                        }
                    }
                if(OutputType[InOutMatrix[i][j]]==3) //RGB DMX
                    {

                    }
                }
            }
        }
    else{
        if(SwitchPressed[i] == true){
            for (uint8_t j = 0; j < InOutMatrixCouter[i]; j++)
                {
                switch (OutputType[InOutMatrix[i][j]]){
                    case 1: //Lamp aan/uit
                    break;
                    case 2: //Lamp PWM
                    if (SwitchTimer[i]<100&&SwitchTimer[i]>2) // Variabel toevoegen!!!!!!!!!!!!!!
                        {
                        if (OutputValueActual[InOutMatrix[i][j]]==0)
                            { //Fout oplossen, indien in een groep één is uit geschakeld, krijg je nooit alles uit
                            OutputValueActual[InOutMatrix[i][j]]=OutputDefaultValue[InOutMatrix[i][j]];
                            }
                        else
                            {
                            OutputValueActual[InOutMatrix[i][j]]=0;
                            }
                        }
                    break;
                    case 3: //RGB DMX
                    break;
                    case 4: //LAMP DMX
                    if (SwitchTimer[i]<100&&SwitchTimer[i]>2) // Variabel toevoegen!!!!!!!!!!!!!!
                        {
                        if (OutputValueActual[InOutMatrix[i][j]]==0)
                            {
                            OutputValueActual[InOutMatrix[i][j]]=OutputDefaultValue[InOutMatrix[i][j]];
                            }
                        else
                            {
                            OutputValueActual[InOutMatrix[i][j]]=0;
                            }
                        }
                    break;
                    case 5: //Lamp aan/uit (Ext.)
                    break;
                    case 6: //Lamp PWM (Ext.)
                    if (SwitchTimer[i]<100&&SwitchTimer[i]>2) // Variabel toevoegen!!!!!!!!!!!!!!
                        {
                        if (OutputValueActual[InOutMatrix[i][j]]==0)
                            {
                            OutputValueActual[InOutMatrix[i][j]]=OutputDefaultValue[InOutMatrix[i][j]];
                            }
                        else
                            {
                            OutputValueActual[InOutMatrix[i][j]]=0;
                            }
                        }
                    break;
                    }
                if(OutputType[InOutMatrix[i][j]]==2||OutputType[InOutMatrix[i][j]]==4){ // 29-03-2020 - hier geplaatst om bij output weg te halen
                    elementicMarkMqttUpdate(InOutMatrix[i][j]);
                    }
                }
#if ELEMENTIC_USE_MQTT
            MQTTBurstProtection=0;
#endif
            ELEMENTIC_SNPRINTF(msgmqtt2, sizeof(msgmqtt2),
                               "Switch released: %u, time: %u",
                               static_cast<unsigned>(i),
                               static_cast<unsigned>(SwitchTimer[i]));
            logging(LOG_INFO, msgmqtt2);
            ELEMENTIC_PUBLISH_LITERAL(MQTT_Input[i], "RELEASED");

            SwitchPressed[i] = false;
            SwitchTimer[i] = 0;
            }
        }
    }

}
// Implementation for input
