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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

//events detected in polling loop
enum event{

	ev_none,         // no event occurred
	ev_button_push,  // button push event
	ev_state_timeout // current state timer is zero

};

// each state for traffic light
enum state{

	s_init,
	s_car_go,
	s_pushed_wait,
	s_cars_stopping,
	s_before_walk,
	s_ped_go,
	s_after_walk,
	s_car_start
};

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
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


//*************Set traffic lights switch statement******************


//*****press button to activate button LED*********
// read active-high push button
int is_button_pressed(void){

	if(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_SET){

		return 1;
	}
	else{

		return 0;
	}

}

void set_traffic_lights(enum state s){

	HAL_GPIO_WritePin(CAR_RED_GPIO_Port, CAR_RED_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(CAR_YELLOW_GPIO_Port, CAR_YELLOW_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(CAR_GREEN_GPIO_Port, CAR_GREEN_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(PED_RED_GPIO_Port, PED_RED_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(PED_GREEN_GPIO_Port, PED_GREEN_Pin, GPIO_PIN_RESET);

	switch(s){

	case s_init:          // 111 11
		HAL_GPIO_WritePin(CAR_RED_GPIO_Port, CAR_RED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(CAR_YELLOW_GPIO_Port, CAR_YELLOW_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(CAR_GREEN_GPIO_Port, CAR_GREEN_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PED_RED_GPIO_Port, PED_RED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PED_GREEN_GPIO_Port, PED_GREEN_Pin, GPIO_PIN_SET);
		break;

	case s_car_go:
	case s_pushed_wait:   // 001 10
		HAL_GPIO_WritePin(CAR_GREEN_GPIO_Port, CAR_GREEN_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PED_RED_GPIO_Port, PED_RED_Pin, GPIO_PIN_SET);
		break;

	case s_cars_stopping:   // 010 10
		HAL_GPIO_WritePin(CAR_YELLOW_GPIO_Port, CAR_YELLOW_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PED_RED_GPIO_Port, PED_RED_Pin, GPIO_PIN_SET);
		break;

	case s_car_start:
		HAL_GPIO_WritePin(CAR_YELLOW_GPIO_Port, CAR_RED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(CAR_YELLOW_GPIO_Port, CAR_YELLOW_Pin, GPIO_PIN_SET);

		HAL_GPIO_WritePin(PED_RED_GPIO_Port, PED_RED_Pin, GPIO_PIN_SET);
		break;

	case s_before_walk:
	case s_after_walk:    // 100 10
		HAL_GPIO_WritePin(CAR_RED_GPIO_Port, CAR_RED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PED_RED_GPIO_Port, PED_RED_Pin, GPIO_PIN_SET);
		break;

	case s_ped_go: // 100 01
		HAL_GPIO_WritePin(CAR_RED_GPIO_Port, CAR_RED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PED_GREEN_GPIO_Port, PED_GREEN_Pin, GPIO_PIN_SET);
		break;

	}

}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

	//current state and current event
	enum state st = s_init;
	enum event ev = ev_none;

	//detect a new button press
	int curr_press = 0;
	int last_press = 0;

	//polling state timeouts (ms)
	uint32_t ticks_left_in_state = 0;
	uint32_t curr_tick = 0;
	uint32_t last_tick = 0;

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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  //*********************initialize button state***********************
  curr_press = is_button_pressed();
  last_press = curr_press;

  //************initialize traffic light state****************
  set_traffic_lights(s_init);

  //store last tick for polling
  last_tick = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  //start every loop with no event
	  ev = ev_none;

	  //read button
	  curr_press = is_button_pressed();

	  //LED for button indicator (PUSH_LED)
	  if(curr_press){

		  HAL_GPIO_WritePin(PUSH_LED_GPIO_Port, PUSH_LED_Pin, GPIO_PIN_SET);
	  }
	  else{
		  HAL_GPIO_WritePin(PUSH_LED_GPIO_Port, PUSH_LED_Pin, GPIO_PIN_RESET);
	  }

	  /*Detect positive edge (button is pressed now but wasn't pressed last loop.
	  otherwise holding down the button will look like many presses.
	  This way it will only register as one event when the button press is held*/
	  if(curr_press && !last_press){
		  ev = ev_button_push;
	  }

	  //remember button state for next loop
	  last_press = curr_press;


	  //*********Tick detection******************

	  //only check for timeout if no button event happened this loop
	  if(ev == ev_none){
		  //read current tick
		  curr_tick = HAL_GetTick();

		  //check if at least one tick has passed
		  if(curr_tick != last_tick){

			  //only count down if state has active timer
			  if(ticks_left_in_state > 0){

				  ticks_left_in_state--;

				  //generate timeout event when timer reaches zero
				  if(ticks_left_in_state == 0){
					  ev = ev_state_timeout;
				  }
			  }

			  //save current tick for next polling iteration
			  last_tick = curr_tick;
		  }
	  }

	  //switch statement to handle event on current state
	  switch(st){

	  	  case s_init:
	  		  //s_init has no timer it only changes when button presses
	  		  if(ev == ev_button_push){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_before_walk;	// set next state
	  			  ticks_left_in_state 	= 2000;				// set next timeout

	  			  set_traffic_lights(s_before_walk);		// set output
	  		  }
	  		  break;

	  	  case s_car_go:

	  		  //car light stays green until button is pressed
	  		  if(ev == ev_button_push){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_pushed_wait;	// set next state
	  			  ticks_left_in_state 	= 2000;				// set next timeout

	  			  set_traffic_lights(s_pushed_wait);		// set output
	  		  }
	  		  break;

	  	  case s_pushed_wait:

		  	  //wait until timer expires
		  	  if(ev == ev_state_timeout){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_cars_stopping;	// set next state
	  			  ticks_left_in_state 	= 1000;				// set next timeout

	  			  set_traffic_lights(s_cars_stopping);		// set output
		  	  }
		  	  break;

	  	  case s_cars_stopping:

	  		  if(ev == ev_state_timeout){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_before_walk;	// set next state
	  			  ticks_left_in_state 	= 2000;				// set next timeout

	  			  set_traffic_lights(s_before_walk);		// set output
	  		  }
	  		  break;

	  	  case s_before_walk:

	  		  if(ev == ev_state_timeout){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_ped_go;			// set next state
	  			  ticks_left_in_state 	= 2000;				// set next timeout

	  			  set_traffic_lights(s_ped_go);				// set output
	  		  }
	  		  break;

	  	  case s_ped_go:

	  		  if(ev == ev_state_timeout){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_after_walk;		// set next state
	  			  ticks_left_in_state 	= 2000;				// set next timeout

	  			  set_traffic_lights(s_after_walk);			// set output
	  		  }
	  		  break;

	  	  case s_after_walk:

	  		  if(ev == ev_state_timeout){

	  			  ev 					= ev_none; 			// clear event
	  			  st 					= s_car_start;		// set next state
	  			  ticks_left_in_state 	= 2000;				// set next timeout

	  			  set_traffic_lights(s_car_start);			// set output
	  		  }
	  		  break;

	  	  case s_car_start:

	  		  if(ev == ev_state_timeout){

	  			  ev 					= ev_none; 			 // clear event
	  			  st 					= s_car_go; 		 // return to car go state (back around again)
	  			  ticks_left_in_state 	= 0; 				 // no timer, car light stays green until button is pressed

	  			  set_traffic_lights(s_car_go);				 //set output
	  		  }
	  		  break;

	  }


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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  HAL_GPIO_WritePin(GPIOA, SMPS_EN_Pin|SMPS_V1_Pin|SMPS_SW_Pin|PED_GREEN_Pin
                          |PED_RED_Pin|CAR_GREEN_Pin|CAR_YELLOW_Pin|CAR_RED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(PUSH_LED_GPIO_Port, PUSH_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : SMPS_EN_Pin SMPS_V1_Pin SMPS_SW_Pin PED_GREEN_Pin
                           PED_RED_Pin CAR_GREEN_Pin CAR_YELLOW_Pin CAR_RED_Pin */
  GPIO_InitStruct.Pin = SMPS_EN_Pin|SMPS_V1_Pin|SMPS_SW_Pin|PED_GREEN_Pin
                          |PED_RED_Pin|CAR_GREEN_Pin|CAR_YELLOW_Pin|CAR_RED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : SMPS_PG_Pin */
  GPIO_InitStruct.Pin = SMPS_PG_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(SMPS_PG_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD4_Pin */
  GPIO_InitStruct.Pin = LD4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD4_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PUSH_LED_Pin */
  GPIO_InitStruct.Pin = PUSH_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(PUSH_LED_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
