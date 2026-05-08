#ifndef __KASPITA_H__
#define __KASPITA_H__
#include "kasp.h"
#include <stdint.h>

/*  Typical usage
 *  char *cmd = "ATI\r\n";
 *  kasp_callBack_t sendCallBack = {
 *      .response = {"OK", "ERR"},
 *      .callBack = &mySendCallBackFunction
 *  };
 *  //kasp_clearRegisteredCallBackOnMessage();
 *  //kasp_callBack_t atiCallBack = {
 *  //    .response = {"Quectel_", ""},
 *  //    .callBack = &atiCallBackFunction
 *  //};     
 *  //kasp_registerCallBackOnMessage(0, atiCallBack);
 *  //atiCallBack = (kasp_callBack_t){
 *  //    .response = {"Revision: ", ""},
 *  //    .callBack = &atiCallBackFunction
 *  //};                 
 *  //kasp_registerCallBackOnMessage(1, atiCallBack);
 *  kasp_sendMessage((uint8_t *)cmd, strlen(cmd), sendCallBack);
 */            
#define KASPITA_REPLACES_COUNT      10
#define KASPITA_REPLACES_MAX_LENGHT 10
typedef struct {
    uint8_t                         enabled;
    char                            *rep[KASPITA_REPLACES_MAX_LENGHT];
    char                            *with[KASPITA_REPLACES_MAX_LENGHT];
} kaspita___replaceStringInCmd_t;

typedef struct {
	uint64_t 	                    (*tickFunctionPointer)();	
    void 	                        (*delayFunctionPointer)(uint32_t);	
    kaspita___replaceStringInCmd_t  replaces[KASPITA_REPLACES_COUNT];
    kasp_t                          *ksp;
} kaspita_t;

typedef struct {
    kaspita_t                       *kspt;
	uint64_t 	                    (*tickFunctionPointer)();	
    void 	                        (*delayFunctionPointer)(uint32_t);
    kasp_t                          *ksp;
} kaspitaInit_t;

typedef enum {
    KSPT_CMD_NORMAL = 0,
    KSPT_CMD_CONTINUE_ON_ERROR,
} kaspita_cmdType_t;

typedef struct {
    char                            *cmd;
    uint16_t                        forceCmdLen;
    kasp_callBack_t                 *resp;
    kasp_callBack_t                 *additionalCallBacks[KSP_ADDITIONAL_CALLBACKS_COUNT];
    kaspita_cmdType_t               type;
    uint8_t                         retry;
    uint32_t                        timeout;
    uint32_t                        delayAfterCmd_onOk;
    uint32_t                        delayAfterCmd_onError;
} kaspita_cmdList_t;

typedef struct {
    uint8_t                         enabled;
    char                            *rep;
    char                            *with;
} kaspita_replaceStringInCmd_t;

#ifdef __cplusplus
extern "C" {
#endif
void    kaspita_init(kaspitaInit_t qp);

uint8_t kaspita_executeCmdList(kaspita_cmdList_t par[], uint16_t cmdCount);

//void    kaspita_register_replaceStringInCmd(uint8_t index, kaspita_replaceStringInCmd_t *rep);
//void    kaspita_deRegister_replaceStringInCmd(uint8_t index);
//void    kaspita_clear_replaceStringInCmd(void);


#ifdef __cplusplus
}
#endif

#endif


