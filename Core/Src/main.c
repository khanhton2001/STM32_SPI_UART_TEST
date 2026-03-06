/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "hand_protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#define sizeofBuff 20
#define SEND_INTERVAL_TICKS   15    // if TIM2 ~100 ms tick → ~1.5 s


uint8_t u8_SPI1_TxBuff[sizeofBuff] = "Master KOG9" ;
uint8_t u8_SPI2_RxBuff[sizeofBuff] ;

uint8_t count ;
uint8_t uartBuf[8] = {0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02};

volatile int a = 0 ;
volatile int Count = 100;
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;
DMA_HandleTypeDef hdma_spi1_tx;
DMA_HandleTypeDef hdma_spi2_rx;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart4;
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_SPI1_Init(void);
static void MX_SPI2_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_UART4_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */
void FillRandom(uint8_t *buf, uint16_t len)
{
    for(int i = 0; i < len; i++)
        buf[i] = rand() & 0xFF;
}

/* Private user code ---------------------------------------------------------*/



uint8_t rxBuf[64];
uint8_t uart4_rx[20] ;

volatile uint8_t sendFlag = 0;
uint8_t myData[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x01, 0x84, 0x0A}; // example Modbus RTU read
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance == USART1)
    {
    	 // ví dụ: echo lại dữ liệu vừa nhận
    	 //       HAL_UART_Transmit_IT(&huart1, rxBuf, Size);

    	        // restart receive (bắt buộc)
    	        HAL_UARTEx_ReceiveToIdle_IT(&huart1, rxBuf, sizeof(rxBuf));
    }



    if(huart->Instance == UART4)
        {
        	 // ví dụ: echo lại dữ liệu vừa nhận
        	 //       HAL_UART_Transmit_IT(&huart1, rxBuf, Size);

        	        // restart receive (bắt buộc)
        	        HAL_UART_Receive_IT(&huart4, uart4_rx, 20) ;
        }
}





/* USER CODE BEGIN 0 */
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{

	UNUSED(hspi);
	if(hspi->Instance == SPI2)
	{
		HAL_SPI_Receive_IT(&hspi2, u8_SPI2_RxBuff, sizeofBuff) ;

	}
}
/* USER CODE END 0 */



uint8_t u9_TxBuff[20] = "Hello anh em" ;
/* Helper to calculate checksum (same as in hand_protocol.c) */
uint8_t calc_checksum(const uint8_t *buf, uint8_t len) {
    uint8_t sum = 0;
    for(uint8_t i = 0; i < len; i++) sum += buf[i];
    return (~sum) + 1;
}



/* Add near top - test patterns */
uint8_t test_pattern[HAND_FRAME_LEN] = {
    0xEB, 0xEA,             // header
    0x0A,                   // hand ID
    0x0C,                   // length
    0x01,                   // inst = set position
    0x00,0x00,              // thumb = 0
    0x00,0xFA,              // palm  = 250
    0x01,0xF4,              // index = 500
    0x02,0xEE,              // middle= 750
    0x03,0xE8,              // ring  = 1000
    0x00,0x00,0x00,0x00,    // padding
    0x00                    // checksum placeholder (will calculate)
};


/**
  * @brief  The application entry point.
  * @retval int
  */
// TESTING
uint16_t positions[HAND_NUM_FINGERS] = {0, 250, 500, 750, 1000};
HandProtocol_t hand ;
volatile uint8_t test_mode = 0;          // 0..4 → cycles through 5 commands




/**
  * @brief  The application entry point.
  * @retval int
  */
static uint8_t current_test_mode = 0;   // 0 = pos, 1 = vel, 2 = torque, 3 = current, 4 = status

// Test values for each mode (position, velocity, torque, current have different meaning)
static const uint16_t test_patterns[5][HAND_NUM_FINGERS] = {
    {   0,  250,  500,  750, 1000 },   // mode 0: positions        (0x01)
    { 100,  300,  500,  700,  900 },   // mode 1: velocity limits   (0x02)
    { 200,  400,  600,  800, 1000 },   // mode 2: torque limits     (0x03)
    { 150,  350,  550,  750,  950 },   // mode 3: current limits    (0x04)
    {   0,    0,    0,    0,    0 }    // mode 4: get status        (0x05) — values ignored
};


int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  MX_UART4_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Base_Start_IT(&htim2);
  HAL_SPI_Receive_DMA(&hspi2, u8_SPI2_RxBuff, sizeofBuff) ;

  HAL_UARTEx_ReceiveToIdle_IT(&huart1, rxBuf, sizeof(rxBuf));
  HAL_UART_Receive_IT(&huart4, uart4_rx, 20) ;



  HandProtocol_Init(&hand, HAND_DEFAULT_ID);

  memcpy(hand.tx_buffer, test_pattern, HAND_FRAME_LEN);
  //hand.tx_buffer[15] = calc_checksum(hand.tx_buffer, 15);   // fix checksum
  HandProtocol_SetPosition(&hand, test_patterns[0]);
  hand.tx_buffer[15] = HandProtocol_CalculateChecksum(hand.tx_buffer, 15);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
	  /*
	  FillRandom(u8_SPI1_TxBuff, sizeofBuff);

	      HAL_GPIO_WritePin(cs_GPIO_Port, cs_Pin, GPIO_PIN_RESET);

	      HAL_SPI_Transmit_IT(&hspi1, u8_SPI1_TxBuff, sizeofBuff);

	      while(HAL_SPI_GetState(&hspi1) != HAL_SPI_STATE_READY);

	      HAL_GPIO_WritePin(cs_GPIO_Port, cs_Pin, GPIO_PIN_SET);

	      HAL_Delay(10);
	      */


    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 9;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_SLAVE;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_HARD_INPUT;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 7;
  hspi2.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 11999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 59;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  huart4.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart4.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart4.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart4, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart4, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_RS485Ex_Init(&huart1, UART_DE_POLARITY_HIGH, 0, 0) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
  /* DMA1_Channel2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(cs_GPIO_Port, cs_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : cs_Pin */
  GPIO_InitStruct.Pin = cs_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(cs_GPIO_Port, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
uint16_t test_values[HAND_NUM_FINGERS] = {0, 250, 500, 750, 1000};
static uint32_t tick_counter = 0;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if(htim->Instance == TIM2){

		if(Count > 0){
			Count-- ;
			if(Count <= 0 ){
				Count = 100 ;
				a++ ;
				tick_counter++;
				HAL_UART_Transmit_IT(&huart4, hand.tx_buffer, HAND_FRAME_LEN);




			}
		}






		// Send new command every SEND_INTERVAL_TICKS
		  //  if (tick_counter % SEND_INTERVAL_TICKS == 0)
		    //{
		        uint8_t inst_type;

		        switch (tick_counter)
		        {
		            case 0:
		                inst_type = INST_SET_POSITION;
		                HandProtocol_SetPosition(&hand, test_patterns[0]);
		                break;

		            case 1:
		                inst_type = INST_SET_VEL_LIMIT;
		                HandProtocol_SetVelocityLimit(&hand, test_patterns[1]);
		                break;

		            case 2:
		                inst_type = INST_SET_TORQUE_LIMIT;
		                HandProtocol_SetTorqueLimit(&hand, test_patterns[2]);
		                break;

		            case 3:
		                inst_type = INST_SET_CURRENT_LIMIT;
		                HandProtocol_SetCurrentLimit(&hand, test_patterns[3]);
		                break;

		            case 4:
		            	tick_counter = 0 ;
		            	break ;

		            default:
		                inst_type = INST_GET_STATUS;
		                HandProtocol_GetStatus(&hand);

		                break;
		        }

		        current_test_mode = (current_test_mode + 1) % 5;



		    //}

		        // Make sure checksum is correct (should already be, but safe)
		        hand.tx_buffer[15] = HandProtocol_CalculateChecksum(hand.tx_buffer, 15);

		        // ─── Transmit ───────────────────────────────────────────────
		        HAL_GPIO_WritePin(cs_GPIO_Port, cs_Pin, GPIO_PIN_RESET);

		        // Blocking transmit — easiest for debugging
		        HAL_SPI_Transmit(&hspi1, hand.tx_buffer, HAND_FRAME_LEN, 50);



		//FillRandom(u8_SPI1_TxBuff, sizeofBuff);
		HAL_GPIO_WritePin(cs_GPIO_Port, cs_Pin, GPIO_PIN_RESET) ;
		//HAL_SPI_Transmit(&hspi1, u8_SPI1_TxBuff, sizeofBuff, 100) ;
		//HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, hand.tx_buffer, HAND_FRAME_LEN, 50);




		//uint16_t positions[HAND_NUM_FINGERS] = {0, 250, 500, 750, 1000};
		  //      HandProtocol_SetPosition(&hand, positions);

		//HAL_SPI_Transmit_DMA(&hspi1, u8_SPI1_TxBuff, sizeofBuff);
		//HAL_SPI_Transmit_IT(&hspi1, u8_SPI1_TxBuff, sizeofBuff);
		//HAL_SPI_TransmitReceive_IT(&hspi1, u8_SPI1_TxBuff, NULL, sizeofBuff);
		HAL_GPIO_WritePin(cs_GPIO_Port, cs_Pin, GPIO_PIN_SET) ;



		//HAL_UART_Transmit_IT(&huart1, uartBuf, sizeof(uartBuf));

	}
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
