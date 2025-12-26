/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Smart Factory Item Counter with UART Reset
  ******************************************************************************
  * @attention
  *
  * This program counts items automatically when a switch (PA3) is ON.
  * Each increment is 10, up to 50 items.
  * LED (PA4) glows for 2 seconds when batch is complete.
  * UART displays item count and batch complete message.
  * Sending 'R' or 'r' via UART resets counter and turns off LED.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stdio.h"
#include "string.h"

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
unsigned int switchstate = 0;
volatile uint32_t item_count = 0;      // Current item count
uint32_t batch_step = 10;              // Increment per step
uint32_t batch_max = 100;               // Batch complete at 50
uint8_t rx_data[1];                    // UART receive buffer
char msg[50];                          // UART transmit buffer

/* Function prototypes -------------------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);

/* Main program --------------------------------------------------------------*/
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();

    // Start UART receive interrupt for reset command
    HAL_UART_Receive_IT(&huart1, rx_data, 1);

    while(1)
    {
        // --- Counting only if switch is ON (PA3) ---
        switchstate = HAL_GPIO_ReadPin(SWITCH_GPIO_Port, SWITCH_Pin);

        if(switchstate == 0) // Switch pressed or ON
        {
            // Start from 10 if counter is zero
            if(item_count == 0) item_count = batch_step;

            // UART message for current item
            sprintf(msg, "Item count: %lu\r\n", item_count);
            HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);

            // Batch complete check
            if(item_count >= batch_max)
            {
                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); // LED ON
                sprintf(msg, "Batch Complete!\r\n");

                HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);

                HAL_Delay(2000); // LED stays ON 2 seconds
                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // LED OFF for next batch

                item_count = 0; // Reset for next batch
            }
            else
            {
                item_count += batch_step; // it will Increment the item count automatically
            }

            HAL_Delay(1000);
        }
    }
}

/* UART callback for reset command ------------------------------------------*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    // If received character is 'R' or 'r', reset counter and LED
    if(rx_data[0] == 'R' || rx_data[0] == 'r')
    {
        item_count = 0;                                     // Reset counter
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // LED OFF
        HAL_UART_Transmit(&huart1, (uint8_t*)"Counter Reset\r\n", 15, HAL_MAX_DELAY);
    }

    // Restart UART receive interrupt
    HAL_UART_Receive_IT(&huart1, rx_data, 1);
}

/* GPIO Initialization ------------------------------------------------------*/
static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // PA3 input (switch/button)
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL; // Use pull-down in Proteus
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // PA4 output (LED)
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* UART Initialization ------------------------------------------------------*/
static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 9600;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);
}

/* System Clock Configuration ------------------------------------------------*/
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                  |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0);
}

/* Error Handler ------------------------------------------------------------*/
void Error_Handler(void)
{
    __disable_irq();
    while(1) {} // Stay here on error
}
