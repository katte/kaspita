/**
  ******************************************************************************
  * @file           : kaspita.c
  * @brief          : KAtteSerialProtocolInteractiveTaskAutomator
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2020 Marco Catellani katte82@gmail.com
  * 
  * MIT License
  * Permission is hereby granted, free of charge, to any person obtaining a copy
  * of this software and associated documentation files (the "Software"), to deal
  * in the Software without restriction, including without limitation the rights
  * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  * copies of the Software, and to permit persons to whom the Software is
  * furnished to do so, subject to the following conditions:
  * 
  * The above copyright notice and this permission notice shall be included in all
  * copies or substantial portions of the Software.
  * 
  * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  * SOFTWARE.
  *
  ******************************************************************************
  */
#include "kaspita.h"
#include <string.h>
#include <stdio.h>
static kaspita_t *kspt = 0;

void kaspita_init(kaspitaInit_t qpi) {
    kspt = qpi.kspt;
    kspt->tickFunctionPointer = qpi.tickFunctionPointer;
    kspt->delayFunctionPointer = qpi.delayFunctionPointer;
    kspt->ksp = qpi.ksp;
}

uint8_t kaspita_executeCmdList(kaspita_cmdList_t par[], uint16_t cmdCount) {
    for (uint8_t i=0; i<cmdCount; i++) {
        uint64_t ticks;
        uint8_t rcvdFlag = 0;
        uint8_t retry;
        kasp_clear_additionalCallBacks();
        for (uint8_t j=0; j <KSP_ADDITIONAL_CALLBACKS_COUNT; j++) {
            if (par[i].additionalCallBacks[j] != 0) {
                kasp_register_additionalCallBack(j, par[i].additionalCallBacks[j]);
            }
        }
        
        retry = par[i].retry;
        while(retry-- > 0) {
            uint16_t cmdLen = 0;
            if (par[i].forceCmdLen) {
                cmdLen = par[i].forceCmdLen;
            } else {
                cmdLen = strlen(par[i].cmd);
            }
            //printf("KASPITA TX: %.*s\r\n", cmdLen, (char *)par[i].cmd);
            kasp_sendMessage((uint8_t *)par[i].cmd, cmdLen, par[i].resp);
            ticks = kspt->tickFunctionPointer();
            rcvdFlag = 0;
            while ( !rcvdFlag && 
                    ((kspt->tickFunctionPointer() - ticks) < par[i].timeout)) {
                rcvdFlag = kasp_manageMessages();
                kspt->delayFunctionPointer(100);
            }
            //printf("KASPITA RX: %s\r\n", kspt->ksp->captures[0].pBuffer);
            ticks = kspt->tickFunctionPointer();
            if (rcvdFlag == 1) {
                if (par[i].delayAfterCmd_onOk > 0) {
                    while ((kspt->tickFunctionPointer() - ticks) < par[i].delayAfterCmd_onOk) {
                        kspt->delayFunctionPointer(10);
                        kasp_manageMessages();
                    }
                }
                break;
            } else {
                if (par[i].delayAfterCmd_onError > 0) {
                    while ((kspt->tickFunctionPointer() - ticks) < par[i].delayAfterCmd_onError) {
                        kspt->delayFunctionPointer(10);
                        kasp_manageMessages();
                    }
                }
            }
        }
        kasp_clearBuffer();
        kasp_deRegister_sendCallBack();
        kasp_clear_additionalCallBacks();
        if ( !rcvdFlag) {
            if (par[i].type == KSPT_CMD_CONTINUE_ON_ERROR) {
                continue;   //continue for
            }
            return 0;
        }
    }
    return 1;
}

//void    kaspita_register_replaceStringInCmd(uint8_t index, kaspita_replaceStringInCmd_t *rep) {
//    kaspita_deRegister_replaceStringInCmd(0);
//    kspt->replaces[index].enabled = 1;
//    memcpy(kspt->replaces[index].rep, rep->rep, KSP_CALLBACK_RESPONSE_MAX_LENGHT);
//    memcpy(kspt->replaces[index].with, rep->with, KSP_CALLBACK_RESPONSE_MAX_LENGHT);
//}
//
//void    kaspita_deRegister_replaceStringInCmd(uint8_t index) {
//    memset(&kspt->replaces[index], 0, sizeof(kaspita___replaceStringInCmd_t));
//}
//
//void    kaspita_clear_replaceStringInCmd(void) {
//    memset(&kspt->replaces, 0, sizeof(kaspita___replaceStringInCmd_t) * KASPITA_REPLACES_COUNT);
//}






