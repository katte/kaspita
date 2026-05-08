/**
  ******************************************************************************
  * @file           : kasp.c
  * @brief          : KAtteSerialProtocol - Implementation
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
  
#include "kasp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static kasp_t *ksp = 0;

uint8_t kasp_initialized(void) { 
    return (ksp == 0) ? 0 : 1; 
}

void kasp_deInit(void) {
    if (ksp) {
        memset(ksp, 0, sizeof(kasp_t));
        ksp = 0;
    }
}

void kasp_init(kaspInit_t qpi) {
    if (kasp_initialized()) {
        kasp_deInit();
    }
    ksp = qpi.ksp;
    if (!ksp) return; // Prevent null pointer dereference if user provided null
    
    ksp->buffer = qpi.buffer;
    ksp->bufferSize = qpi.bufferSize;
    ksp->buffIndex = 0;
    
    if (ksp->buffer) {
        memset(ksp->buffer, 0, ksp->bufferSize);
    }
    
    ksp->isNewMessageFunction = &kasp_default_isNewMessageFunction_AT;
    ksp->sendPacket = qpi.sendPacket;
    ksp->debugToBuffer = qpi.debugToBuffer;
    
    memset(&ksp->captures, 0, sizeof(kasp_captures_t) * KSP_CAPTURES_COUNT);
    memset(&ksp->sendCallBack, 0, sizeof(kasp___callBack_t));
    memset(&ksp->additionalCallBacks, 0, sizeof(kasp___callBack_t) * KSP_ADDITIONAL_CALLBACKS_COUNT);
    memset(&ksp->persistentCallBacks, 0, sizeof(kasp___callBack_t) * KSP_PERSISTENT_CALLBACKS_COUNT);
}

uint8_t kasp_default_isNewMessageFunction_AT(uint8_t receivedByte) {
    if ((receivedByte == '\x0D') || (receivedByte == '\x0A')) {
        return 1;
    }
    return 0;
}

uint8_t kasp_default_isNewMessageFunction_BINARY(uint8_t receivedByte) {
    // Binary protocol does not have standard delimiter bytes like AT.
    return 0;
}

void kasp_registerNewMessageFunction(uint8_t (*function)(uint8_t receivedByte)) {
    ksp->isNewMessageFunction = function;
}

void kasp_receiveDataCallBack(uint8_t receivedByte) {
    if (ksp->buffIndex < ksp->bufferSize ) {
        ksp->buffer[ksp->buffIndex] = receivedByte;
        
        if (ksp->capturesIndex < KSP_CAPTURES_COUNT) {
            if (ksp->isNewMessageFunction(receivedByte)) {
                // If a complete message was captured, enable it and move to the next slot
                if (ksp->captures[ksp->capturesIndex].len != 0) {
                    ksp->captures[ksp->capturesIndex].enabled = 1;
                    ksp->capturesIndex++;
                }
            } else {            
                // Still capturing the message
                if (ksp->captures[ksp->capturesIndex].pBuffer == 0) {
                    ksp->captures[ksp->capturesIndex].pBuffer = &ksp->buffer[ksp->buffIndex];
                }
                ksp->captures[ksp->capturesIndex].len++;
            }
        }
        ksp->buffIndex++;
    } else {
        // Buffer full: in this implementation, data is dropped to prevent overflow
        // A cyclic buffer mechanism would be needed for continuous reception.
        // kasp_scrollBuffer();
    }
}

void kasp_clearBuffer(void) {
    if (ksp->buffer) {
        memset(ksp->buffer, 0, ksp->bufferSize);
    }
    ksp->buffIndex = 0;
    memset(&ksp->captures[0], 0, sizeof(kasp_captures_t) * KSP_CAPTURES_COUNT);
    ksp->capturesIndex = 0;
}

void kasp_deleteCapture(uint8_t i) {
    if (i < KSP_CAPTURES_COUNT) {
        ksp->captures[i].enabled = 0;
    }
}

uint8_t kasp_transmissionCompleteCallBack(void) {
    return 0;
}

void kasp_sendMessage(uint8_t *buffer, uint16_t len, kasp_callBack_t *sendCallBack) {
    // Optional debug logging
    if (ksp->debugToBuffer != 0) {            
        ksp->debugToBuffer(buffer, len);
    }
    
    // Clear buffer, captures, and current sendCallback
    kasp_clearBuffer();
    memset(&ksp->sendCallBack, 0, sizeof(kasp___callBack_t));
    
    if (sendCallBack != 0) {
        // Prepare the sendCallBack by copying the responses and setting the callback.
        for (uint8_t responseI=0; responseI<KSP_CALLBACK_RESPONSE_COUNT; responseI++) {
            uint16_t respLen = 0;
            
            // Clear OK responses
            ksp->sendCallBack.response[responseI].enabled = 0;
            memset(ksp->sendCallBack.response[responseI].text, 0, KSP_CALLBACK_RESPONSE_MAX_LENGHT);
            
            if (sendCallBack->response[responseI] != 0) {
                ksp->sendCallBack.response[responseI].enabled = 1;
                respLen = strlen(sendCallBack->response[responseI]);
                if (respLen > KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1) {
                    respLen = KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1;
                }
                memcpy(ksp->sendCallBack.response[responseI].text, sendCallBack->response[responseI], respLen);
                ksp->sendCallBack.response[responseI].text[respLen] = 0; // Ensure '\0' char at the end
            }
            
            // Clear ERR responses
            ksp->sendCallBack.errResponse[responseI].enabled = 0;
            memset(ksp->sendCallBack.errResponse[responseI].text, 0, KSP_CALLBACK_RESPONSE_MAX_LENGHT);
            
            if (sendCallBack->errResponse[responseI] != 0) {
                ksp->sendCallBack.errResponse[responseI].enabled = 1;
                respLen = strlen(sendCallBack->errResponse[responseI]);
                if (respLen > KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1) {
                    respLen = KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1;
                }
                memcpy(ksp->sendCallBack.errResponse[responseI].text, sendCallBack->errResponse[responseI], respLen);
                ksp->sendCallBack.errResponse[responseI].text[respLen] = 0; // Ensure '\0' char at the end        
            }
        }
        ksp->sendCallBack.type = sendCallBack->type;
        ksp->sendCallBack.callBack = sendCallBack->callBack;
    }
    
    // Send packet
    if (ksp->sendPacket != 0) {
        ksp->sendPacket(buffer, len);
    }
}

void kasp_deRegister_sendCallBack(void) {
    memset(&ksp->sendCallBack, 0, sizeof(kasp___callBack_t));
}

uint8_t kasp_manageMessages(void) {
    uint8_t ret = kasp_manageCaptures_checkSendCallBacks();
    kasp_manageCaptures_checkAdditionalCallBacks();
    kasp_manageCaptures_checkPersistentCallBacks();
    return ret;
}

static const char *kasp_memmem(const char *haystack, size_t haystack_len, const char *needle, size_t needle_len) {
    if (needle_len == 0) return haystack;
    if (haystack_len < needle_len) return NULL;
    for (size_t i = 0; i <= haystack_len - needle_len; i++) {
        if (memcmp(haystack + i, needle, needle_len) == 0) {
            return haystack + i;
        }
    }
    return NULL;
}

uint8_t kasp_compareCaptureWithResponse(kasp__callBackType_e type, char *capture, uint16_t captureLen, char *response, uint16_t respLen) {
    if (type == KASP_CB_STARTSWITH) {
        if (captureLen >= respLen) {
            if (memcmp(capture, response, respLen) == 0) {
                return 1;
            }
        }
    } else if (type == KASP_CB_CONTAINS) {
        // We use a custom memmem since capture buffer may not be null-terminated
        if (kasp_memmem(capture, captureLen, response, respLen) != NULL) {
            return 1;
        }
    }
    return 0;
}

uint8_t kasp_manageCaptures_checkSendCallBacks(void) {
    uint8_t ret = 0;
    uint8_t exitMainForLoop = 0;
    
    if (ksp->sendCallBack.type == KASP_CB_NO_RESPONSE) {
        // Message without expected response that just waits for any incoming data
        if (ksp->captures[0].enabled) {
            return 1;
        }
    }
    
    // Check responses to sent messages
    for (uint8_t captures_I=0; captures_I<KSP_CAPTURES_COUNT; captures_I++) {
        if (exitMainForLoop) { break; }
        if (ksp->captures[captures_I].enabled == 0) { continue; }
        if (ksp->captures[captures_I].len == 0) { continue; }
        
        for (uint8_t responseI=0; responseI<KSP_CALLBACK_RESPONSE_COUNT; responseI++) {
            uint16_t respLen = 0;
            if (exitMainForLoop) { break; }
            
            // Check ERR-RESPONSE
            if (ksp->sendCallBack.errResponse[responseI].enabled) {
                respLen = strlen(ksp->sendCallBack.errResponse[responseI].text);
                if (respLen > 0 && ksp->captures[captures_I].len >= respLen) {
                    if (kasp_compareCaptureWithResponse(ksp->sendCallBack.type, (char *)ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, ksp->sendCallBack.errResponse[responseI].text, respLen)) {
                        exitMainForLoop = 1;
                        ret = 2; // Error response found
                    }
                }
            }
            if (exitMainForLoop) { break; }
            
            // Check OK-RESPONSE
            if (ksp->sendCallBack.response[responseI].enabled) {
                respLen = strlen(ksp->sendCallBack.response[responseI].text);
                if (respLen == 0) {
                    // Handled case where response is empty but we received something
                    if (ksp->sendCallBack.callBack != 0) {
                        ksp->sendCallBack.callBack(
                            ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, 
                            ksp->captures, KSP_CAPTURES_COUNT);
                    }
                    memset(&ksp->sendCallBack, 0, sizeof(kasp___callBack_t));
                    exitMainForLoop = 1;
                    ret = 1;                
                } else {
                    if (ksp->captures[captures_I].len >= respLen) {
                        if (kasp_compareCaptureWithResponse(ksp->sendCallBack.type, (char *)ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, ksp->sendCallBack.response[responseI].text, respLen)) {
                            if (ksp->sendCallBack.callBack != 0) {
                                ksp->sendCallBack.callBack(
                                    ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, 
                                    ksp->captures, KSP_CAPTURES_COUNT);
                            }
                            memset(&ksp->sendCallBack, 0, sizeof(kasp___callBack_t));
                            exitMainForLoop = 1;
                            ret = 1; // OK response found
                        }
                    }
                }
            }
        }
    }
    return ret;
}

void kasp_manageCaptures_checkAdditionalCallBacks(void) {
    uint8_t exitMainForLoop = 0;
    
    // Check registered additional callbacks
    for (uint8_t callBack_I=0; callBack_I<KSP_ADDITIONAL_CALLBACKS_COUNT; callBack_I++) {
        if (exitMainForLoop) { break; }
        if (ksp->additionalCallBacks[callBack_I].callBack != 0) {
            for (uint8_t captures_I=0; captures_I<KSP_CAPTURES_COUNT; captures_I++) {
                if (exitMainForLoop) { break; }
                if (ksp->captures[captures_I].enabled == 0) { continue; }
                if (ksp->captures[captures_I].len == 0) { continue; }
                
                for (uint8_t responseI=0; responseI<KSP_CALLBACK_RESPONSE_COUNT; responseI++) {
                    if (exitMainForLoop) { break; }
                    uint16_t respLen = 0;
                    if (ksp->additionalCallBacks[callBack_I].response[responseI].enabled) {
                        respLen = strlen(ksp->additionalCallBacks[callBack_I].response[responseI].text);
                        if ((respLen > 0) && (ksp->captures[captures_I].len >= respLen)) {
                            if (kasp_compareCaptureWithResponse(ksp->additionalCallBacks[callBack_I].type, (char *)ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, ksp->additionalCallBacks[callBack_I].response[responseI].text, respLen)) {
                                ksp->additionalCallBacks[callBack_I].callBack(
                                    ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, 
                                    ksp->captures, KSP_CAPTURES_COUNT);
                                // Additional callbacks are automatically deregistered after triggering once
                                kasp_deRegister_additionalCallBack(callBack_I);
                                exitMainForLoop = 1;
                            }
                        }
                    }
                }
            }
        }
    }
}

void kasp_manageCaptures_checkPersistentCallBacks(void) {
    uint8_t exitMainForLoop = 0;
    
    // Persistent callbacks are NOT deregistered after they trigger,
    // instead they just delete the capture they consumed.
    for (uint8_t callBack_I=0; callBack_I<KSP_PERSISTENT_CALLBACKS_COUNT; callBack_I++) {
        if (exitMainForLoop) { break; }
        if (ksp->persistentCallBacks[callBack_I].callBack != 0) {
            for (uint8_t captures_I=0; captures_I<KSP_CAPTURES_COUNT; captures_I++) {        
                if (exitMainForLoop) { break; }
                if (ksp->captures[captures_I].enabled == 0) { continue; }
                if (ksp->captures[captures_I].len == 0) { continue; }
                
                for (uint8_t responseI=0; responseI<KSP_CALLBACK_RESPONSE_COUNT; responseI++) {
                    if (exitMainForLoop) { break; }
                    uint16_t respLen = 0;
                    if (ksp->persistentCallBacks[callBack_I].response[responseI].enabled) {
                        respLen = strlen(ksp->persistentCallBacks[callBack_I].response[responseI].text);
                        if ((respLen > 0) && (ksp->captures[captures_I].len >= respLen)) {
                            if (kasp_compareCaptureWithResponse(ksp->persistentCallBacks[callBack_I].type, (char *)ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, ksp->persistentCallBacks[callBack_I].response[responseI].text, respLen)) {
                                ksp->persistentCallBacks[callBack_I].callBack(
                                    ksp->captures[captures_I].pBuffer, ksp->captures[captures_I].len, 
                                    ksp->captures, KSP_CAPTURES_COUNT);
                                kasp_deleteCapture(captures_I); // Consume the capture
                                exitMainForLoop = 1;
                            }
                        }
                    }
                }
            }
        }
    }    
}

void kasp_register_additionalCallBack(uint8_t index, kasp_callBack_t *callBack) {
    if (index >= KSP_ADDITIONAL_CALLBACKS_COUNT || !callBack) return;
    
    ksp->additionalCallBacks[index].callBack = callBack->callBack;
    ksp->additionalCallBacks[index].type = callBack->type;
    for (uint8_t i=0; i<KSP_CALLBACK_RESPONSE_COUNT; i++) {
        ksp->additionalCallBacks[index].response[i].enabled = 0;
        memset(ksp->additionalCallBacks[index].response[i].text, 0, KSP_CALLBACK_RESPONSE_MAX_LENGHT);
        if (callBack->response[i] != 0) {
            ksp->additionalCallBacks[index].response[i].enabled = 1;
            strncpy(ksp->additionalCallBacks[index].response[i].text, callBack->response[i], KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1);
            ksp->additionalCallBacks[index].response[i].text[KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1] = '\0'; // Ensure '\0' char at the end
        }
    }
}

void kasp_deRegister_additionalCallBack(uint8_t index) {
    if (index < KSP_ADDITIONAL_CALLBACKS_COUNT) {
        memset(&ksp->additionalCallBacks[index], 0, sizeof(kasp___callBack_t));
    }
}

void kasp_clear_additionalCallBacks(void) {
    memset(&ksp->additionalCallBacks, 0, sizeof(kasp___callBack_t) * KSP_ADDITIONAL_CALLBACKS_COUNT);
}

void kasp_register_persistentCallBack(uint8_t index, kasp_callBack_t *callBack) {
    if (index >= KSP_PERSISTENT_CALLBACKS_COUNT || !callBack) return;
    
    ksp->persistentCallBacks[index].callBack = callBack->callBack;
    ksp->persistentCallBacks[index].type = callBack->type;
    for (uint8_t i=0; i<KSP_CALLBACK_RESPONSE_COUNT; i++) {
        ksp->persistentCallBacks[index].response[i].enabled = 0;
        memset(ksp->persistentCallBacks[index].response[i].text, 0, KSP_CALLBACK_RESPONSE_MAX_LENGHT);
        if (callBack->response[i] != 0) {
            ksp->persistentCallBacks[index].response[i].enabled = 1;
            strncpy(ksp->persistentCallBacks[index].response[i].text, callBack->response[i], KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1);
            ksp->persistentCallBacks[index].response[i].text[KSP_CALLBACK_RESPONSE_MAX_LENGHT - 1] = '\0'; // Ensure '\0' char at the end
        }
    }
}

void kasp_deRegister_persistentCallBack(uint8_t index) {
    if (index < KSP_PERSISTENT_CALLBACKS_COUNT) {
        memset(&ksp->persistentCallBacks[index], 0, sizeof(kasp___callBack_t));
    }
}

void kasp_clear_persistentCallBacks(void) {
    memset(&ksp->persistentCallBacks, 0, sizeof(kasp___callBack_t) * KSP_PERSISTENT_CALLBACKS_COUNT);
}
