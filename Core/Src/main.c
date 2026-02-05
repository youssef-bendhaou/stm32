	/* USER CODE BEGIN Header */
	/**
	  ******************************************************************************
	  * @file           : main.c
	  * @brief          : Main program body
	  ******************************************************************************
	  * @attention
	  *
	  * Copyright (c) 2025 STMicroelectronics.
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


	/* USER CODE END Includes */

	/* Private typedef -----------------------------------------------------------*/
	/* USER CODE BEGIN PTD */
	#include "ESP8266_STM32.h"
	#include "i2c-lcd.h"
#include "fota.h"
	/* USER CODE END PTD */

	/* Private define ------------------------------------------------------------*/
	/* USER CODE BEGIN PD */
size_t Base64_Decode(const char *in, uint8_t *out);

	/* USER CODE END PD */

	/* Private macro -------------------------------------------------------------*/
	/* USER CODE BEGIN PM */

	/* USER CODE END PM */

	/* Private variables ---------------------------------------------------------*/
	I2C_HandleTypeDef hi2c1;

	TIM_HandleTypeDef htim1;

	UART_HandleTypeDef huart1;
	UART_HandleTypeDef huart2;
	DMA_HandleTypeDef hdma_usart1_rx;

	/* Definitions for MQTT_Task */
	osThreadId_t MQTT_TaskHandle;
	const osThreadAttr_t MQTT_Task_attributes = {
	  .name = "MQTT_Task",
	  .stack_size = 512 * 4,
	  .priority = (osPriority_t) osPriorityNormal,
	};
	/* Definitions for PublishTask1 */
	osThreadId_t PublishTask1Handle;
	const osThreadAttr_t PublishTask1_attributes = {
	  .name = "PublishTask1",
	  .stack_size = 128 * 4,
	  .priority = (osPriority_t) osPriorityLow,
	};
	/* Definitions for PublishTask2 */
	osThreadId_t PublishTask2Handle;
	const osThreadAttr_t PublishTask2_attributes = {
	  .name = "PublishTask2",
	  .stack_size = 128 * 4,
	  .priority = (osPriority_t) osPriorityLow,
	};
	/* Definitions for PublishQueue */
	osMessageQueueId_t PublishQueueHandle;
	const osMessageQueueAttr_t PublishQueue_attributes = {
	  .name = "PublishQueue"
	};
	/* USER CODE BEGIN PV */

	/* USER CODE END PV */

	/* Private function prototypes -----------------------------------------------*/
	void SystemClock_Config(void);
	static void MX_GPIO_Init(void);
	static void MX_DMA_Init(void);
	static void MX_USART2_UART_Init(void);
	static void MX_USART1_UART_Init(void);
	static void MX_TIM1_Init(void);
	static void MX_I2C1_Init(void);
	void StartMQTT_Task(void *argument);
	void StartPublishTask1(void *argument);
	void StartPublishTask2(void *argument);

	/* USER CODE BEGIN PFP */

	/* USER CODE END PFP */

	/* Private user code ---------------------------------------------------------*/
	/* USER CODE BEGIN 0 */
	int _write(int file, char *ptr, int len) {
		HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 100);
		return len;
	}

	char ip_buf[16];

	int count1 = 0;
	char count_arr[30];

	int count30Sec = 0;
	int isTriggered = 1;
	//void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
	//{
	//	count30Sec++;
	//	if (count30Sec%2 == 0) isTriggered = 1;  // update every 1 minute
	//}

	uint32_t lastPing = 0;

	typedef struct {
		char topic[64];
		char message[64];
	} publishQueue_t;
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
	    if (Get_UpdateFlag() == 1)
	    {
	        Clear_UpdateFlag();
	    }

	    Bootloader_JumpToApplication();

	  /* USER CODE BEGIN Init */

	  /* USER CODE END Init */

	  /* Configure the system clock */
	  SystemClock_Config();

	  /* USER CODE BEGIN SysInit */

	  /* USER CODE END SysInit */

	  /* Initialize all configured peripherals */
	  MX_GPIO_Init();
	  MX_DMA_Init();
	  MX_USART2_UART_Init();
	  MX_USART1_UART_Init();
	  MX_TIM1_Init();
	  MX_I2C1_Init();
	  /* USER CODE BEGIN 2 */
	  if (ESP_Init() != ESP8266_OK){
		  USER_LOG("Failed to initialize... Check Debug logs");
		  Error_Handler();
	  }

	  if (ESP_ConnectWiFi("TOPNET_4AB0", "Lotfi0612", ip_buf, sizeof(ip_buf)) != ESP8266_OK){
		  USER_LOG("Failed to connect to wifi... Check Debug logs");
		  Error_Handler();
	  }

	  if (ESP_MQTT_Connect("broker.hivemq.com", 1883, "STM32Client", NULL, NULL, 30) != ESP8266_OK){
		  Error_Handler();
	  }
	  if (ESP_MQTT_Subscribe("controllerstech/lcd", 0) != ESP8266_OK){
		  Error_Handler();
	  }

	  if (ESP_MQTT_Subscribe("controllerstech/led", 0) != ESP8266_OK){
		  Error_Handler();
	  }
	  // après tes subscribe existants
	  if (ESP_MQTT_Subscribe("controllerstech/update", 0) != ESP8266_OK){
		  Error_Handler();
	  }


	//HAL_TIM_Base_Start_IT(&htim1);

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
	  /* creation of PublishQueue */
	  PublishQueueHandle = osMessageQueueNew (4, sizeof(publishQueue_t), &PublishQueue_attributes);

	  /* USER CODE BEGIN RTOS_QUEUES */
	  /* add queues, ... */
	  /* USER CODE END RTOS_QUEUES */

	  /* Create the thread(s) */
	  /* creation of MQTT_Task */
	  MQTT_TaskHandle = osThreadNew(StartMQTT_Task, NULL, &MQTT_Task_attributes);

	  /* creation of PublishTask1 */
	  PublishTask1Handle = osThreadNew(StartPublishTask1, NULL, &PublishTask1_attributes);

	  /* creation of PublishTask2 */
	  PublishTask2Handle = osThreadNew(StartPublishTask2, NULL, &PublishTask2_attributes);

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
	  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

	  /** Initializes the RCC Oscillators according to the specified parameters
	  * in the RCC_OscInitTypeDef structure.
	  */
	  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	  RCC_OscInitStruct.PLL.PLLM = 16;
	  RCC_OscInitStruct.PLL.PLLN = 336;
	  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
	  RCC_OscInitStruct.PLL.PLLQ = 7;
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
	  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
	  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
	  {
		Error_Handler();
	  }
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
	  * @brief TIM1 Initialization Function
	  * @param None
	  * @retval None
	  */
	static void MX_TIM1_Init(void)
	{

	  /* USER CODE BEGIN TIM1_Init 0 */

	  /* USER CODE END TIM1_Init 0 */

	  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
	  TIM_MasterConfigTypeDef sMasterConfig = {0};

	  /* USER CODE BEGIN TIM1_Init 1 */

	  /* USER CODE END TIM1_Init 1 */
	  htim1.Instance = TIM1;
	  htim1.Init.Prescaler = 2799;
	  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	  htim1.Init.Period = 65535;
	  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	  htim1.Init.RepetitionCounter = 0;
	  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
	  {
		Error_Handler();
	  }
	  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
	  {
		Error_Handler();
	  }
	  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
	  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
	  {
		Error_Handler();
	  }
	  /* USER CODE BEGIN TIM1_Init 2 */

	  /* USER CODE END TIM1_Init 2 */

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
	  if (HAL_UART_Init(&huart1) != HAL_OK)
	  {
		Error_Handler();
	  }
	  /* USER CODE BEGIN USART1_Init 2 */

	  /* USER CODE END USART1_Init 2 */

	}

	/**
	  * @brief USART2 Initialization Function
	  * @param None
	  * @retval None
	  */
	static void MX_USART2_UART_Init(void)
	{

	  /* USER CODE BEGIN USART2_Init 0 */

	  /* USER CODE END USART2_Init 0 */

	  /* USER CODE BEGIN USART2_Init 1 */

	  /* USER CODE END USART2_Init 1 */
	  huart2.Instance = USART2;
	  huart2.Init.BaudRate = 115200;
	  huart2.Init.WordLength = UART_WORDLENGTH_8B;
	  huart2.Init.StopBits = UART_STOPBITS_1;
	  huart2.Init.Parity = UART_PARITY_NONE;
	  huart2.Init.Mode = UART_MODE_TX_RX;
	  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	  if (HAL_UART_Init(&huart2) != HAL_OK)
	  {
		Error_Handler();
	  }
	  /* USER CODE BEGIN USART2_Init 2 */

	  /* USER CODE END USART2_Init 2 */

	}

	/**
	  * Enable DMA controller clock
	  */
	static void MX_DMA_Init(void)
	{

	  /* DMA controller clock enable */
	  __HAL_RCC_DMA2_CLK_ENABLE();

	  /* DMA interrupt init */
	  /* DMA2_Stream2_IRQn interrupt configuration */
	  HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 5, 0);
	  HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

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
	  __HAL_RCC_GPIOC_CLK_ENABLE();
	  __HAL_RCC_GPIOH_CLK_ENABLE();
	  __HAL_RCC_GPIOA_CLK_ENABLE();
	  __HAL_RCC_GPIOB_CLK_ENABLE();

	  /*Configure GPIO pin Output Level */
	  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

	  /*Configure GPIO pin : B1_Pin */
	  GPIO_InitStruct.Pin = B1_Pin;
	  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	  GPIO_InitStruct.Pull = GPIO_NOPULL;
	  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

	  /*Configure GPIO pin : LD2_Pin */
	  GPIO_InitStruct.Pin = LD2_Pin;
	  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	  GPIO_InitStruct.Pull = GPIO_NOPULL;
	  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

	  /* USER CODE BEGIN MX_GPIO_Init_2 */

	  /* USER CODE END MX_GPIO_Init_2 */
	}

	/* USER CODE BEGIN 4 */

	/* USER CODE END 4 */

	/* USER CODE BEGIN Header_StartMQTT_Task */
	/**
	  * @brief  Function implementing the MQTT_Task thread.
	  * @param  argument: Not used
	  * @retval None
	  */
	/* USER CODE END Header_StartMQTT_Task */
	void StartMQTT_Task(void *argument)
	{
	  /* USER CODE BEGIN 5 */
		publishQueue_t msg;
		char topic[64];
		char message[64];
		uint32_t lastActivity = osKernelGetTickCount();
	  /* Infinite loop */
	  for(;;)
	  {
		  if (osMessageQueueGetCount(PublishQueueHandle) > 0){
			  osMessageQueueGet(PublishQueueHandle, &msg, NULL, 1000);
			  if (ESP_CheckTCPConnection() == ESP8266_OK){
				  ESP_MQTT_Publish(msg.topic, msg.message, 0);
				  lastActivity = osKernelGetTickCount();
			  }
		  }

		  if (ESP_MQTT_HandleIncoming(topic, sizeof(topic), message, sizeof(message)) == ESP8266_OK){
			  if (strcmp(topic,"controllerstech/led") == 0){
				  if (strcmp(message, "ON") == 0){
					  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, 1);
				  }

				  else if (strcmp(message, "OFF") == 0){
					  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, 0);
				  }
			  }

			  if (strcmp(topic,"controllerstech/lcd") == 0){
				  lcd_init();
				  lcd_put_cur(0, 0);
				  lcd_send_string("Topic: /lcd");
				  lcd_put_cur(1, 0);
				  lcd_send_string(message);
				  }
//			  else if (strcmp(topic, "controller/update") == 0)
//			  {
//				  if (FOTA_HTTP_StartDownload(message) == FOTA_OK) {
//				          Set_UpdateFlag();        // Indique au bootloader qu’un update est prêt
//				          NVIC_SystemReset();      // Redémarre le MCU pour que le bootloader applique le firmware
//				      } else {
//				          USER_LOG("FOTA download failed");
//				      }
//			  }


		  }

		  if ((osKernelGetTickCount() - lastActivity) > 20000){
			  if (ESP_CheckTCPConnection() == ESP8266_OK){
				  ESP_MQTT_Ping();
				  lastActivity = osKernelGetTickCount();
			  }

			  else {
				  ESP_MQTT_Connect("broker.hivemq.com", 1883, "STM32Client", NULL, NULL, 30);
			  }
		  }
	    osDelay(100);
	  }
	  /* USER CODE END 5 */
	}
	/* USER CODE BEGIN Header_StartPublishTask1 */
	/**
	* @brief Function implementing the PublishTask1 thread.
	* @param argument: Not used
	* @retval None
	*/
	/* USER CODE END Header_StartPublishTask1 */
	void StartPublishTask1(void *argument)
	{
	  /* USER CODE BEGIN StartPublishTask1 */
		publishQueue_t pub;
		int count = 0;
	  /* Infinite loop */
	  for(;;)
	  {
		  snprintf(pub.topic, sizeof(pub.topic), "controllerstech/test1");
		  snprintf(pub.message, sizeof(pub.message), "PUB1 : %d", count++);
		  osMessageQueuePut(PublishQueueHandle, &pub, 0, 1000);
		osDelay(1000);
	  }
	  /* USER CODE END StartPublishTask1 */
	}

	/* USER CODE BEGIN Header_StartPublishTask2 */
	/**
	* @brief Function implementing the PublishTask2 thread.
	* @param argument: Not used
	* @retval None
	*/
	/* USER CODE END Header_StartPublishTask2 */
	void StartPublishTask2(void *argument)
	{
	  /* USER CODE BEGIN StartPublishTask2 */
		publishQueue_t pub;
		int count = 1000;
	  /* Infinite loop */
	  for(;;)
	  {
		  snprintf(pub.topic, sizeof(pub.topic), "controllerstech/test2");
		  snprintf(pub.message, sizeof(pub.message), "PUB2 : %d", count--);
		  osMessageQueuePut(PublishQueueHandle, &pub, 0, 1000);
		osDelay(1000);
	  }
	  /* USER CODE END StartPublishTask2 */
	}

	/**
	  * @brief  Period elapsed callback in non blocking mode
	  * @note   This function is called  when TIM2 interrupt took place, inside
	  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
	  * a global variable "uwTick" used as application time base.
	  * @param  htim : TIM handle
	  * @retval None
	  */
	void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
	{
	  /* USER CODE BEGIN Callback 0 */

	  /* USER CODE END Callback 0 */
	  if (htim->Instance == TIM2)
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
