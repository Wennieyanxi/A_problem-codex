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
#include "math.h"
#include "servo.h"
#include "k210.h"
#include "aim.h"
#include "key.h"
#include "mpu6050.h"
#include "trajectory.h"
#include "app_config.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
  SYS_IDLE = 0,
  SYS_AIM_CENTER,
  SYS_DRAW_CIRCLE,
  SYS_DRAW_RECT,
  SYS_ERROR
} SystemState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c2;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
static volatile uint8_t latest_k210_found = 0;
static volatile int16_t latest_k210_ex = 0;
static volatile int16_t latest_k210_ey = 0;
static volatile uint32_t trajectory_time_ms = 0;
static SystemState_t system_state = SYS_IDLE;
static uint32_t state_start_ms = 0;
static uint32_t last_trajectory_update_ms = 0;
static volatile uint8_t mpu6050_ready = 0;
static MPU6050_ScaledData_t latest_mpu6050_data;
static uint32_t last_mpu6050_read_ms = 0;
static float trajectory_yaw_angle = SERVO_CENTER_ANGLE;
static float trajectory_pitch_angle = SERVO_CENTER_ANGLE;
#if TEST_MODE_SERVO
static uint32_t test_servo_last_ms = 0;
static uint8_t test_servo_phase = 0;
#endif
#if TEST_MODE_TRAJECTORY
static uint32_t test_trajectory_start_ms = 0;
static uint32_t test_trajectory_last_ms = 0;
static TrajectoryMode_t test_trajectory_mode = MODE_DRAW_CIRCLE;
#endif
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C2_Init(void);
/* USER CODE BEGIN PFP */
static void System_EnterState(SystemState_t next_state);
static void System_HandleKey(void);
static void System_UpdateMpu6050(void);
#if TEST_MODE_K210
static void System_UpdateK210Snapshot(void);
#endif
static void System_RunState(void);
static void App_InitByMode(void);
static void App_RunByMode(void);
#if TEST_MODE_SERVO
static void TestMode_RunServo(void);
#endif
#if TEST_MODE_K210
static void TestMode_RunK210(void);
#endif
#if TEST_MODE_MPU6050
static void TestMode_RunMpu6050(void);
#endif
#if TEST_MODE_TRAJECTORY
static void TestMode_RunTrajectory(void);
#endif
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void System_EnterState(SystemState_t next_state)
{
  system_state = next_state;
  state_start_ms = HAL_GetTick();
  trajectory_time_ms = 0U;
  last_trajectory_update_ms = 0U;

  switch (system_state)
  {
    case SYS_IDLE:
      break;

    case SYS_AIM_CENTER:
      Aim_Init();
      latest_k210_found = 0U;
      Trajectory_SetMode(MODE_AIM_CENTER);
      break;

    case SYS_DRAW_CIRCLE:
      Trajectory_Reset();
      Trajectory_SetMode(MODE_DRAW_CIRCLE);
      break;

    case SYS_DRAW_RECT:
      Trajectory_Reset();
      Trajectory_SetMode(MODE_DRAW_RECT);
      break;

    case SYS_ERROR:
    default:
      Servo_SetCenter();
      break;
  }
}

static void System_HandleKey(void)
{
  Key_Update();

  if (Key_WasPressed() == 0U)
  {
    return;
  }

  switch (system_state)
  {
    case SYS_IDLE:
      System_EnterState(SYS_AIM_CENTER);
      break;

    case SYS_AIM_CENTER:
      System_EnterState(SYS_DRAW_CIRCLE);
      break;

    case SYS_DRAW_CIRCLE:
      System_EnterState(SYS_DRAW_RECT);
      break;

    case SYS_DRAW_RECT:
      System_EnterState(SYS_IDLE);
      break;

    case SYS_ERROR:
      if (mpu6050_ready != 0U)
      {
        System_EnterState(SYS_IDLE);
      }
      break;

    default:
      System_EnterState(SYS_IDLE);
      break;
  }
}

static void System_UpdateMpu6050(void)
{
  if ((mpu6050_ready != 0U) && ((HAL_GetTick() - last_mpu6050_read_ms) >= 10U))
  {
    last_mpu6050_read_ms = HAL_GetTick();
    if (MPU6050_ReadScaled(&latest_mpu6050_data) == 0U)
    {
      mpu6050_ready = 0U;
      System_EnterState(SYS_ERROR);
      return;
    }
    Gyro_Compensate();
  }
}

#if TEST_MODE_K210
static void System_UpdateK210Snapshot(void)
{
  if (k210_new_data != 0U)
  {
    latest_k210_found = k210_found;
    latest_k210_ex = k210_ex;
    latest_k210_ey = k210_ey;    K210_ClearNewDataFlag();
  }
}
#endif

static void System_RunState(void)
{
  trajectory_time_ms = HAL_GetTick() - state_start_ms;

  switch (system_state)
  {
    case SYS_IDLE:
      break;

    case SYS_AIM_CENTER:
      Aim_Update();
      break;

    case SYS_DRAW_CIRCLE:
    case SYS_DRAW_RECT:
      if ((trajectory_time_ms - last_trajectory_update_ms) >= TRAJECTORY_UPDATE_PERIOD_MS)
      {
        last_trajectory_update_ms = trajectory_time_ms;
        Trajectory_Update(trajectory_time_ms, &trajectory_yaw_angle, &trajectory_pitch_angle);
        Servo_SetYawAngle(trajectory_yaw_angle);
        Servo_SetPitchAngle(trajectory_pitch_angle);
      }
      break;

    case SYS_ERROR:
    default:
      break;
  }
}

static void App_InitByMode(void)
{
#if TEST_MODE_SERVO
  Servo_Init();
  Servo_SetCenter();
  test_servo_last_ms = HAL_GetTick();
  test_servo_phase = 0U;
#elif TEST_MODE_K210
  K210_Init();
  HAL_UART_Receive_IT(&huart1, &k210_rx_byte, 1);
#elif TEST_MODE_MPU6050
  mpu6050_ready = MPU6050_Init();
  if (mpu6050_ready != 0U)
  {
    MPU6050_Calibrate(MPU6050_CALIB_SAMPLES);
  }
#elif TEST_MODE_TRAJECTORY
  Servo_Init();
  Key_Init();
  Trajectory_Reset();
  Trajectory_SetMode(test_trajectory_mode);
  test_trajectory_start_ms = HAL_GetTick();
  test_trajectory_last_ms = 0U;
#elif TEST_MODE_FULL
  Servo_Init();
  Aim_Init();
  Key_Init();
  mpu6050_ready = MPU6050_Init();
  if (mpu6050_ready != 0U)
  {
    MPU6050_Calibrate(MPU6050_CALIB_SAMPLES);
  }
  Trajectory_SetMode(TRAJECTORY_DEFAULT_MODE);
  K210_Init();
  HAL_UART_Receive_IT(&huart1, &k210_rx_byte, 1);  System_EnterState((mpu6050_ready != 0U) ? SYS_IDLE : SYS_ERROR);
#endif
}

static void App_RunByMode(void)
{
#if TEST_MODE_SERVO
  TestMode_RunServo();
#elif TEST_MODE_K210
  TestMode_RunK210();
#elif TEST_MODE_MPU6050
  TestMode_RunMpu6050();
#elif TEST_MODE_TRAJECTORY
  TestMode_RunTrajectory();
#elif TEST_MODE_FULL
  System_UpdateMpu6050();
  System_HandleKey();
  System_RunState();
#endif
}

#if TEST_MODE_SERVO
static void TestMode_RunServo(void)
{
  if ((HAL_GetTick() - test_servo_last_ms) < SERVO_TEST_STEP_PERIOD_MS)
  {
    return;
  }

  test_servo_last_ms = HAL_GetTick();
  test_servo_phase++;
  if (test_servo_phase >= 4U)
  {
    test_servo_phase = 0U;
  }

  switch (test_servo_phase)
  {
    case 0:
      Servo_SetCenter();
      break;

    case 1:
      Servo_SetYawAngle(SERVO_CENTER_ANGLE + SERVO_TEST_SWING_ANGLE);
      Servo_SetPitchAngle(SERVO_CENTER_ANGLE);
      break;

    case 2:
      Servo_SetCenter();
      break;

    default:
      Servo_SetYawAngle(SERVO_CENTER_ANGLE);
      Servo_SetPitchAngle(SERVO_CENTER_ANGLE + SERVO_TEST_SWING_ANGLE);
      break;
  }
}
#endif

#if TEST_MODE_K210
static void TestMode_RunK210(void)
{
  System_UpdateK210Snapshot();
}
#endif

#if TEST_MODE_MPU6050
static void TestMode_RunMpu6050(void)
{
  System_UpdateMpu6050();
}
#endif

#if TEST_MODE_TRAJECTORY
static void TestMode_RunTrajectory(void)
{
  uint32_t elapsed_ms;

  Key_Update();
  if (Key_WasPressed() != 0U)
  {
    test_trajectory_mode = (test_trajectory_mode == MODE_DRAW_CIRCLE) ? MODE_DRAW_RECT : MODE_DRAW_CIRCLE;
    Trajectory_Reset();
    Trajectory_SetMode(test_trajectory_mode);
    test_trajectory_start_ms = HAL_GetTick();
    test_trajectory_last_ms = 0U;
  }

  elapsed_ms = HAL_GetTick() - test_trajectory_start_ms;
  if ((elapsed_ms - test_trajectory_last_ms) >= TRAJECTORY_UPDATE_PERIOD_MS)
  {
    test_trajectory_last_ms = elapsed_ms;
    Trajectory_Update(elapsed_ms, &trajectory_yaw_angle, &trajectory_pitch_angle);
    Servo_SetYawAngle(trajectory_yaw_angle);
    Servo_SetPitchAngle(trajectory_pitch_angle);
  }
}
#endif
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
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */
  App_InitByMode();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    App_RunByMode();

    HAL_Delay(1);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		//在这里写程序
		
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
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.ClockSpeed = 100000;
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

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
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 7;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 19999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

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
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 7;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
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
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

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
  huart1.Init.BaudRate = K210_UART_BAUDRATE;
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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(Light_GPIO_Port, Light_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : Light_Pin */
  GPIO_InitStruct.Pin = Light_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(Light_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : KEY_2_Pin KEY_1_Pin */
  GPIO_InitStruct.Pin = KEY_2_Pin|KEY_1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    K210_ReceiveByte(k210_rx_byte);
    HAL_UART_Receive_IT(&huart1, &k210_rx_byte, 1);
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
