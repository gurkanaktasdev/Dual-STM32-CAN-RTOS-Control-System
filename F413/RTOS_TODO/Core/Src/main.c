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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "queue.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct{
	int16_t JoyX;
	int16_t JoyY;
	int16_t Pot;
}ADC_Val_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define 	CAN_RTOS_TX_ID   0x0156
#define 	CAN_RTOS_RX_ID	 0x0256
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

CAN_HandleTypeDef hcan1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

/* Definitions for ADCReadTask */
osThreadId_t ADCReadTaskHandle;
const osThreadAttr_t ADCReadTask_attributes = {
  .name = "ADCReadTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityRealtime1,
};
/* Definitions for OLEDShowTask */
osThreadId_t OLEDShowTaskHandle;
const osThreadAttr_t OLEDShowTask_attributes = {
  .name = "OLEDShowTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for CANBusTask */
osThreadId_t CANBusTaskHandle;
const osThreadAttr_t CANBusTask_attributes = {
  .name = "CANBusTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for ToOLEDQueue */
osMessageQueueId_t ToOLEDQueueHandle;
const osMessageQueueAttr_t ToOLEDQueue_attributes = {
  .name = "ToOLEDQueue"
};
/* Definitions for ToCANBusQueue */
osMessageQueueId_t ToCANBusQueueHandle;
const osMessageQueueAttr_t ToCANBusQueue_attributes = {
  .name = "ToCANBusQueue"
};
/* USER CODE BEGIN PV */



int16_t recvAdc[3];
int16_t recvCan[3];

HAL_StatusTypeDef status = HAL_ERROR;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);
static void MX_CAN1_Init(void);
void StartADCReadTask(void *argument);
void StartOLEDShowTask(void *argument);
void StartCANBusTask(void *argument);

/* USER CODE BEGIN PFP */


/*
 *  @brief: LCD eksrana anlık analog veri yazdırmak için
 *  		Bu fonk. sayısal olan verileri lcd ye yazabilmek
 *  		için stringe çevirmketedir.
 *
 *  @param val: Okunan Anolog Veri
 *  @paam res : Çıktının yazılacağı değişkenin adresi
 */
void integer16ToString(int16_t val, char *res)
{

	uint8_t thousands = val / 1000;
    uint8_t hundreds = (val % 1000) / 100;
    uint8_t tens = (val % 100) / 10;
    uint8_t ones = val % 10;

    res[0] = thousands + '0';
    res[1] = hundreds + '0';
    res[2] = tens + '0';
    res[3] = ones + '0';
    res[4] = '\0';
}



/*
 * 	@brief : Servoyu hareket ettirmeye yarayan fonk.
 */

void setServo(uint16_t value){

	uint8_t degree = 0;

	degree = (uint8_t)(value/40);
	degree = (degree > 100) ? 99 : degree;
	degree = (degree < 0) ? 0 : degree;

	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_4,100 + degree);

}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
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
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_CAN1_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of ToOLEDQueue */
  ToOLEDQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &ToOLEDQueue_attributes);

  /* creation of ToCANBusQueue */
  ToCANBusQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &ToCANBusQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  ToOLEDQueueHandle = osMessageQueueNew (5, sizeof(ADC_Val_t), &ToOLEDQueue_attributes);
  ToCANBusQueueHandle = osMessageQueueNew (5, sizeof(ADC_Val_t), &ToCANBusQueue_attributes);

  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of ADCReadTask */
  ADCReadTaskHandle = osThreadNew(StartADCReadTask, NULL, &ADCReadTask_attributes);

  /* creation of OLEDShowTask */
  OLEDShowTaskHandle = osThreadNew(StartOLEDShowTask, NULL, &OLEDShowTask_attributes);

  /* creation of CANBusTask */
  CANBusTaskHandle = osThreadNew(StartCANBusTask, NULL, &CANBusTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 3;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_144CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_14;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_15;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief CAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_CAN1_Init(void)
{

  /* USER CODE BEGIN CAN1_Init 0 */

  /* USER CODE END CAN1_Init 0 */

  /* USER CODE BEGIN CAN1_Init 1 */

  /* USER CODE END CAN1_Init 1 */
  hcan1.Instance = CAN1;
  hcan1.Init.Prescaler = 4;
  hcan1.Init.Mode = CAN_MODE_NORMAL;
  hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan1.Init.TimeSeg1 = CAN_BS1_10TQ;
  hcan1.Init.TimeSeg2 = CAN_BS2_5TQ;
  hcan1.Init.TimeTriggeredMode = DISABLE;
  hcan1.Init.AutoBusOff = DISABLE;
  hcan1.Init.AutoWakeUp = DISABLE;
  hcan1.Init.AutoRetransmission = DISABLE;
  hcan1.Init.ReceiveFifoLocked = DISABLE;
  hcan1.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN1_Init 2 */

  /* USER CODE END CAN1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 159;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 1999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartADCReadTask */
/**
  * @brief  Function implementing the ADCReadTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartADCReadTask */
/*
 *  @brief: Anlog verileri ADC üzerinden okumamaızı sağlayan Task.
 *  		Kullnadığı kuyruk yapısı sayesinde okunan adc verilerini
 *  		iki farklı task in okuabilmesi adına iki farklı kuyruk üzerinden yayınlar.
 */
void StartADCReadTask(void *argument)
{
  /* USER CODE BEGIN 5 */
	int16_t adcVal[3];
  /* Infinite loop */
  for(;;)
  {
	  HAL_ADC_Start(&hadc1);
	  for(uint8_t i = 0; i < 3; i++){
	  		 HAL_ADC_PollForConversion(&hadc1, 100);
	  		 adcVal[i] = HAL_ADC_GetValue(&hadc1);
	  	 }
	  HAL_ADC_Stop(&hadc1);

	  xQueueSend(ToOLEDQueueHandle,adcVal,pdFALSE);
	  xQueueSend(ToCANBusQueueHandle,adcVal,pdFALSE);
	  osDelay(50);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartOLEDShowTask */
/**
* @brief Function implementing the OLEDShowTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartOLEDShowTask */


/*
 *  @brief: İlgili kuyruk @ref:ToOLEDQueueHandle üzerinden aldığı verileri
 *  		gerekli konfigürasyonları yaptıktan sonra OLED ekrana Yansıtan Task.
 */
void StartOLEDShowTask(void *argument)
{
  /* USER CODE BEGIN StartOLEDShowTask */
	ssd1306_Init();
	ssd1306_Fill(Black);
	uint16_t recvADC[3] = {0,0,0};
	char ch[5];
  /* Infinite loop */
  for(;;)
  {
	if(xQueueReceive(ToOLEDQueueHandle, recvADC, portMAX_DELAY)){

	}
	integer16ToString(recvADC[1], ch);
	ssd1306_SetCursor(10, 10);
	ssd1306_WriteString("Throttle:", Font_7x10, White);
	ssd1306_SetCursor(80, 10);
	ssd1306_WriteString(ch, Font_7x10, White);


	integer16ToString(recvADC[2], ch);
	ssd1306_SetCursor(10, 24);
	ssd1306_WriteString("POT     :", Font_7x10, White);
	ssd1306_SetCursor(80, 24);
	ssd1306_WriteString(ch, Font_7x10, White);

	ssd1306_UpdateScreen();
    osDelay(20);
  }
  /* USER CODE END StartOLEDShowTask */
}

/* USER CODE BEGIN Header_StartCANBusTask */
/**
* @brief Function implementing the CANBusTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartCANBusTask */


/*
 *  @brief:  CANBUS haberleşmesinin gerçekleştiği TASK
 *  		bir can_frame yollamak için ToCANBusQueueHandle kuyruğundan
 *  		gelecek mesajı bekler ve öyle mesajı yollar.
 */

void StartCANBusTask(void *argument)
{
  /* USER CODE BEGIN StartCANBusTask */
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
	CAN_TxHeaderTypeDef pTxHeader;
	CAN_FilterTypeDef sFilterConfig;
	uint32_t pTxMailBox;

	sFilterConfig.FilterActivation = CAN_FILTER_ENABLE;
	sFilterConfig.FilterBank = 0;
	sFilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0;
	sFilterConfig.FilterIdHigh = 0x0000;
	sFilterConfig.FilterIdLow = 0x0000;
	sFilterConfig.FilterMaskIdHigh = 0x0000;
	sFilterConfig.FilterMaskIdLow = 0x0000;
	sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
	sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
	HAL_CAN_ConfigFilter(&hcan1, &sFilterConfig);

	HAL_CAN_Start(&hcan1);
	  // Set trasnmit parameter
	pTxHeader.DLC = 2;
	pTxHeader.IDE = CAN_ID_STD;
	pTxHeader.RTR = CAN_RTR_DATA;
	pTxHeader.StdId =  CAN_RTOS_TX_ID;

	uint8_t ToCan[2];
	uint16_t recvADC[3] = {0,0,0};
  /* Infinite loop */
  for(;;)
  {
	  if(xQueueReceive(ToCANBusQueueHandle, recvADC, portMAX_DELAY)){

	  	}

	  setServo(recvADC[2]);
	  ToCan[0] = (uint8_t)((uint16_t)recvADC[1] >> 8);
	  ToCan[1] = (uint8_t)((uint16_t)recvADC[1] & 0xFF);

	  recvAdc[0] = ToCan[0];
	  recvAdc[1] = ToCan[1];
	  while(HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) == 0);   // Boşta MailBox yoksa bekle
	  status = HAL_CAN_AddTxMessage(&hcan1, &pTxHeader, ToCan, &pTxMailBox);

    osDelay(50);
  }
  /* USER CODE END StartCANBusTask */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
#ifdef USE_FULL_ASSERT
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
