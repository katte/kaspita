/**
 ******************************************************************************
 * @file           : kasp.h
 * @brief          : KAtteSerialProtocol - Header file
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

#ifndef __KASP_H__
#define __KASP_H__

#include <stdint.h>
#include <stddef.h>

/** @brief Maximum number of captured messages kept in the buffer. */
#define KSP_CAPTURES_COUNT                  20

/** @brief Maximum number of possible matched responses per callback. */
#define KSP_CALLBACK_RESPONSE_COUNT         2

/** @brief Maximum string length of a callback response. */
#define KSP_CALLBACK_RESPONSE_MAX_LENGHT    15    

/** @brief Number of allowed additional callbacks. */
#define KSP_ADDITIONAL_CALLBACKS_COUNT      1

/** @brief Number of allowed persistent callbacks. */
#define KSP_PERSISTENT_CALLBACKS_COUNT      10

/**
 * @brief Structure representing a captured incoming message in the buffer.
 */
typedef struct {
    uint8_t                     enabled;    /**< Flag indicating if this capture is valid. */
    uint8_t                     *pBuffer;   /**< Pointer to the start of the message in the buffer. */
    uint16_t                    len;        /**< Length of the captured message. */
} kasp_captures_t;

/**
 * @brief Callback condition matching type.
 */
typedef enum {
    KASP_CB_STARTSWITH = 0,     /**< Trigger if the capture starts with the expected response string. */
    KASP_CB_CONTAINS,           /**< Trigger if the capture contains the expected response string. */
    KASP_CB_NO_RESPONSE,        /**< Trigger instantly without waiting for a specific response string. */
} kasp__callBackType_e;

/**
 * @brief Internal callback representation structure.
 */
typedef struct {
    struct {
        uint8_t                 enabled;
        char                    text[KSP_CALLBACK_RESPONSE_MAX_LENGHT];
    } response[KSP_CALLBACK_RESPONSE_COUNT];
    
    struct {
        uint8_t                 enabled;
        char                    text[KSP_CALLBACK_RESPONSE_MAX_LENGHT];
    } errResponse[KSP_CALLBACK_RESPONSE_COUNT];
    
    kasp__callBackType_e        type;    
    
    /**
     * @brief Function pointer for the callback action.
     */
    void                        (*callBack)(uint8_t *buffer, uint16_t len, kasp_captures_t captures[], uint8_t capturesCount);
} kasp___callBack_t;

/**
 * @brief Main KASP handle structure.
 */
typedef struct {
    uint16_t                    buffIndex;      /**< Current index in the buffer. */
    uint8_t                     *buffer;        /**< Pointer to the user-supplied rx buffer. */
    uint16_t                    bufferSize;     /**< Total size of the user-supplied rx buffer. */
    
    uint8_t                     (*isNewMessageFunction)(uint8_t receivedByte);  /**< Function to detect message bounds. */
    void                        (*sendPacket)(uint8_t *data, uint16_t len);     /**< Function to transmit data. */
    void                        (*debugToBuffer)(uint8_t *data, uint16_t len);  /**< Function for debug logging. */
    
    kasp___callBack_t           sendCallBack;
    kasp___callBack_t           additionalCallBacks[KSP_ADDITIONAL_CALLBACKS_COUNT];
    kasp___callBack_t           persistentCallBacks[KSP_PERSISTENT_CALLBACKS_COUNT];
    
    kasp_captures_t             captures[KSP_CAPTURES_COUNT];
    uint8_t                     capturesIndex;
} kasp_t;

/**
 * @brief Configuration structure used to initialize KASP.
 */
typedef struct {
    kasp_t                      *ksp;           /**< User-allocated main KASP handle. */
    uint8_t                     *buffer;        /**< User-allocated buffer for incoming data. */
    uint16_t                    bufferSize;     /**< Size of the provided buffer. */
    void                        (*sendPacket)(uint8_t *data, uint16_t len);     /**< Pointer to transmission function. */
    void                        (*debugToBuffer)(uint8_t *data, uint16_t len);  /**< Optional pointer to debug function. */
} kaspInit_t;

/**
 * @brief User-facing callback registration structure.
 */
typedef struct {
    char                        *response[KSP_CALLBACK_RESPONSE_COUNT];     /**< Expected response strings (e.g., "OK"). */
    char                        *errResponse[KSP_CALLBACK_RESPONSE_COUNT];  /**< Expected error strings (e.g., "ERROR"). Used only in sendCallBack. */
    kasp__callBackType_e        type;                                       /**< The condition type used to trigger the callback. */
    void                        (*callBack)(uint8_t *buffer, uint16_t len, kasp_captures_t captures[], uint8_t capturesCount); /**< User action. */
} kasp_callBack_t;

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Checks if KASP is initialized. */
uint8_t kasp_initialized(void);

/** @brief Initializes the KASP protocol handler. */
void    kasp_init(kaspInit_t qp);

/** @brief De-initializes the KASP protocol handler. */
void    kasp_deInit(void);

/** @brief Feeds a received byte into the KASP buffer. */
void    kasp_receiveDataCallBack(uint8_t receivedByte);

/** @brief Registers a custom function to detect the end of a message. */
void    kasp_registerNewMessageFunction(uint8_t (*function)(uint8_t receivedByte));

/** @brief Default message detection function for AT commands (looks for CR/LF). */
uint8_t kasp_default_isNewMessageFunction_AT(uint8_t receivedByte);

/** @brief Default message detection function for binary protocols. */
uint8_t kasp_default_isNewMessageFunction_BINARY(uint8_t receivedByte);

/** @brief Clears the receive buffer and all captures. */
void    kasp_clearBuffer(void);

/** @brief Marks a specific capture as handled/deleted. */
void    kasp_deleteCapture(uint8_t i);

/** @brief Callback triggered when transmission is complete. */
uint8_t kasp_transmissionCompleteCallBack(void);

/** @brief Sends a message and registers an asynchronous callback for the response. */
void    kasp_sendMessage(uint8_t *buffer, uint16_t len, kasp_callBack_t *sendCallBack);

/** @brief Deregisters the currently active send callback. */
void    kasp_deRegister_sendCallBack(void);

/** @brief Registers an additional one-shot callback at the specified index. */
void    kasp_register_additionalCallBack(uint8_t index, kasp_callBack_t *callBack);

/** @brief Deregisters an additional callback at the specified index. */
void    kasp_deRegister_additionalCallBack(uint8_t index);

/** @brief Clears all additional callbacks. */
void    kasp_clear_additionalCallBacks(void);

/** @brief Registers a persistent callback at the specified index. */
void    kasp_register_persistentCallBack(uint8_t index, kasp_callBack_t *callBack);

/** @brief Deregisters a persistent callback at the specified index. */
void    kasp_deRegister_persistentCallBack(uint8_t index);

/** @brief Clears all persistent callbacks. */
void    kasp_clear_persistentCallBacks(void);

/** @brief Checks the buffer for responses matching the active send callback. */
uint8_t kasp_manageCaptures_checkSendCallBacks(void);

/** @brief Checks the buffer for responses matching any additional callbacks. */
void    kasp_manageCaptures_checkAdditionalCallBacks(void);

/** @brief Checks the buffer for responses matching any persistent callbacks. */
void    kasp_manageCaptures_checkPersistentCallBacks(void);

/** @brief Compares a captured buffer against an expected response based on the callback type. */
uint8_t kasp_compareCaptureWithResponse(kasp__callBackType_e type, char *capture, uint16_t captureLen, char *response, uint16_t respLen);

/** @brief Main processing function, must be called periodically in the main loop. */
uint8_t kasp_manageMessages(void);

#ifdef __cplusplus
}
#endif
#endif
