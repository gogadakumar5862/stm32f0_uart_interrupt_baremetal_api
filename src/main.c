#include "stm32f0xx.h"
#include "stm32f0xx_gpio_driver.h"
#include "stm32f0xx_rcc_driver.h"
#include "stm32f0xx_usart_driver.h"
#include "stm32f0xx_led_driver.h"
#include <string.h>

/* ------------------ USART Handle ------------------ */
USART_Handle_t usart1Handle;

/* ------------------ RX/TX Buffers ------------------ */
#define RX_MAX 100
uint8_t RxBuffer[RX_MAX];
uint8_t RxIndex = 0;

uint8_t TxBuffer[RX_MAX];

/* ------------------ FUNCTION PROTOTYPES ------------------ */
void USART1_GPIOInit(void);

/* ===========================================================
   MAIN
   =========================================================== */
int main(void)
{
    /* ----------- 1. Init GPIO for USART1 ------------------ */
    USART1_GPIOInit();

    /* ----------- 2. Init LED (PC8) ------------------------ */
    LED_Init();

    LED_On();
    for (volatile int i = 0; i < 2000000; i++);
    LED_Off();


    /* ----------- 3. Configure USART1 ----------------------- */
    usart1Handle.pUSARTx = USART1;
    usart1Handle.USART_Config.USART_Baud          = 115200;
    usart1Handle.USART_Config.USART_Mode          = 3; // TX + RX
    usart1Handle.USART_Config.USART_WordLength    = 8;
    usart1Handle.USART_Config.USART_ParityControl = 0;
    usart1Handle.USART_Config.USART_NoOfStopBits  = 1;
    usart1Handle.USART_Config.USART_HWFlowControl = 0;

    USART_Init(&usart1Handle);

    /* ----------- 4. Enable USART1 Interrupts -------------- */
    USART_IRQInterruptConfig(USART1_IRQn, ENABLE);
    USART_IRQPriorityConfig(USART1_IRQn, 1);

    /* ----------- 5. Begin Receiving First Byte ------------ */
    USART_ReceiveDataIT(&usart1Handle, &RxBuffer[RxIndex], 1);

    while (1)
    {
        /* NOTHING HERE.
           Everything is interrupt-driven. */
    }
}

/* ===========================================================
   USART1 GPIO Init: PA9 = TX, PA10 = RX
   =========================================================== */
void USART1_GPIOInit(void)
{
    GPIO_PinConfig_t gpio;

    RCC_PClkControl_GPIO(GPIOA, ENABLE);

    /* PA9 -> TX (AF1) */
    gpio.GPIO_PinNumber = 9; // PA9 pin
    gpio.GPIO_PinMode   = 2; // Af mode
    gpio.GPIO_PinSpeed  = 3; // High speed mode
    gpio.GPIO_PinPuPd   = 0; // 0 -default mode 
    GPIO_Init(GPIOA, &gpio);
    GPIO_SetAltFunction(GPIOA, 9, 1);

    /* PA10 -> RX (AF1) */
    gpio.GPIO_PinNumber = 10;
    gpio.GPIO_PinMode   = 2;
    gpio.GPIO_PinSpeed  = 3;
    gpio.GPIO_PinPuPd   = 0;
    GPIO_Init(GPIOA, &gpio);
    GPIO_SetAltFunction(GPIOA, 10, 1);
}

/* ===========================================================
   USART1 IRQ Handler
   =========================================================== */
void USART1_IRQHandler(void)
{
    USART_IRQHandling(&usart1Handle);

    /* If one byte is fully received, RxBusyState becomes READY */
    if (usart1Handle.RxBusyState == USART_READY)
    {
        uint8_t received = RxBuffer[RxIndex];

        /* Check if user ended the string with ENTER */
        if (received == '\n' || received == '\r')
        {
            /* ----------- PROCESS THE STRING ----------- */

            for (uint8_t i = 0; i < RxIndex; i++)
            {
                TxBuffer[i] = RxBuffer[i] + 1; // Increment each char
            }
            TxBuffer[RxIndex] = '\0';

            /* ----------- Send back the string  to tx pin ---- */
            USART_SendDataIT(&usart1Handle, TxBuffer, RxIndex);

            /* ----------- BLINK LED of PC8  pin on the stm32f0 baord-------------- */
            LED_Blink();

            /* Reset index for next string */
            RxIndex = 0;
        }
        else
        {
            /* Store next character */
            RxIndex++;
            if (RxIndex >= RX_MAX) RxIndex = 0;
        }

        /* Enable RX interrupt for next byte */
        USART_ReceiveDataIT(&usart1Handle, &RxBuffer[RxIndex], 1);
    }
}

