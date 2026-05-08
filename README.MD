# KAtteSerialProtocol (KASP)

KASP is a lightweight, non-blocking, callback-based serial protocol parser designed for embedded systems (like STM32). It simplifies the process of sending commands over UART and asynchronously waiting for specific string responses (e.g., `"OK"`, `"ERROR"`), making it highly suitable for interfacing with AT-command-based modules (such as ESP8266, SIM800, GSM modems, etc.).

## Features
- **Non-blocking asynchronous parsing**: Doesn't block the main loop while waiting for responses.
- **Multiple callback support**: Register specific callbacks for sent messages, persistent events, and additional one-shot listeners.
- **Flexible response matching**: Match responses using "Starts With" or "Contains" criteria.
- **No dynamic memory allocation**: Safe for embedded systems, using pre-allocated buffers.


## Example Use Cases

### 1. Interfacing with an ESP8266 (AT Commands)
You can use KASP to send an `AT+RST` command and wait for the `OK` or `ERROR` response from the ESP module without blocking your system execution.

### 2. Monitoring Asynchronous Events (Persistent Callbacks)
If your GSM module asynchronously sends `+CMTI: "SM", 1` when a new SMS arrives, you can register a persistent callback to immediately catch this unsolicited message whenever it happens, parsing the SMS index natively.

---

## Getting Started

### 1. Initialization
First, allocate the necessary buffers, define the hardware transmission function, and initialize KASP.

```c
#include "kasp.h"

// 1. Allocate the global KASP instance and a receive buffer
kasp_t myKasp;
uint8_t rxBuffer[256];

// 2. Define the hardware transmission function (e.g. via STM32 HAL)
void hw_sendPacket(uint8_t *data, uint16_t len) {
    HAL_UART_Transmit(&huart1, data, len, HAL_MAX_DELAY);
}

void setup() {
    kaspInit_t initConfig;
    initConfig.ksp = &myKasp;
    initConfig.buffer = rxBuffer;
    initConfig.bufferSize = sizeof(rxBuffer);
    initConfig.sendPacket = hw_sendPacket;
    initConfig.debugToBuffer = 0; // Or provide a debug print function
    
    // Initialize KASP
    kasp_init(initConfig);
}
```

### 2. Feeding Data
Whenever a byte is received on the serial port (e.g., from a UART RX Interrupt), pass it to KASP.

```c
// Inside your UART interrupt handler:
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART1) {
        uint8_t receivedChar = huart->Instance->DR; // Example reading byte
        kasp_receiveDataCallBack(receivedChar);
    }
}
```

### 3. Processing the Main Loop
KASP requires periodic execution in the main `while(1)` loop to check for matches and trigger callbacks.

```c
int main(void) {
    setup();
    
    while(1) {
        // Evaluate captured messages and fire registered callbacks
        kasp_manageMessages();
    }
}
```

### 4. Sending a Command and Handling the Response
To send an AT command and handle the outcome, define a callback function and pass it to `kasp_sendMessage`.

```c
// The callback function executed when a response matches
void on_at_response(uint8_t *buffer, uint16_t len, kasp_captures_t captures[], uint8_t capturesCount) {
    // Check if the buffer contains "OK"
    // Note: Use a safe comparison since the buffer might not be null-terminated
    printf("Command response received, length: %d\n", len);
}

void send_at_command() {
    kasp_callBack_t cb;
    cb.response[0] = "OK";         // Expected success response
    cb.response[1] = 0;
    cb.errResponse[0] = "ERROR";   // Expected error response
    cb.errResponse[1] = 0;
    cb.type = KASP_CB_CONTAINS;    // Look anywhere in the capture buffer
    cb.callBack = on_at_response;  // Function to execute

    char *cmd = "AT\r\n";
    kasp_sendMessage((uint8_t *)cmd, strlen(cmd), &cb);
}
```

---

## KASPITA (KASP InteractiveTaskAutomator)

KASPITA is an extension built on top of KASP to automate the execution of sequences of commands. It simplifies complex initialization routines or multi-step AT command sequences by managing retries, timeouts, and delays automatically.

### Features
- **Sequential Execution**: Execute an array of `kaspita_cmdList_t` command structures sequentially.
- **Built-in Timeout & Retry Logic**: Each command specifies its own timeout and retry limits.
- **Delay Management**: Configurable delays after a command succeeds or fails (`delayAfterCmd_onOk`, `delayAfterCmd_onError`).
- **Error Handling**: Commands can be configured to halt the sequence on failure or to continue anyway (`KSPT_CMD_CONTINUE_ON_ERROR`).

### Example Usage

```c
#include "kaspita.h"

kaspita_t myKaspita;

// Define the time ticking function (e.g., using STM32 HAL_GetTick)
uint64_t my_getTick() {
    return HAL_GetTick();
}

// Define the delay function (e.g., using STM32 HAL_Delay)
void my_delay(uint32_t ms) {
    HAL_Delay(ms);
}

void setup_kaspita() {
    kaspitaInit_t kInit;
    kInit.kspt = &myKaspita;
    kInit.tickFunctionPointer = my_getTick;
    kInit.delayFunctionPointer = my_delay;
    kInit.ksp = &myKasp; // The KASP instance already initialized
    
    kaspita_init(kInit);
}

void run_initialization_sequence() {
    // 1. Define responses for each command
    kasp_callBack_t at_resp;
    at_resp.response[0] = "OK";
    at_resp.response[1] = 0;
    at_resp.errResponse[0] = "ERROR";
    at_resp.errResponse[1] = 0;
    at_resp.type = KASP_CB_CONTAINS;
    
    // 2. Define the command list sequence
    kaspita_cmdList_t initSequence[] = {
        {
            .cmd = "AT\r\n",
            .resp = &at_resp,
            .type = KSPT_CMD_NORMAL,
            .retry = 3,
            .timeout = 1000,
            .delayAfterCmd_onOk = 100,
            .delayAfterCmd_onError = 1000
        },
        {
            .cmd = "ATE0\r\n",
            .resp = &at_resp,
            .type = KSPT_CMD_NORMAL,
            .retry = 3,
            .timeout = 1000,
            .delayAfterCmd_onOk = 0,
            .delayAfterCmd_onError = 0
        }
    };
    
    // 3. Execute the sequence
    uint8_t success = kaspita_executeCmdList(initSequence, 2);
    if (success) {
        printf("Initialization sequence successful.\n");
    } else {
        printf("Initialization sequence failed.\n");
    }
}
```
