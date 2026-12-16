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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "Port.h"
#include "Can.h"
#include "Pwm.h"
#include "Com.h"
#include "FanCtrl.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BOARDB_LOG       1   /* 1 = UART2(115200) log: state changes + every 500 ms */
#define BOARDB_SELFTEST  0   /* 1 = loopback scenario: fake A_FAN_CMD (0x100). MUST be 0 on the real bus */
#define LOG_PERIOD_MS    500u
#define SELFTEST_STEP_MS 2000u
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#if BOARDB_LOG
static void Log_Write(const char *s)
{
    (void)HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 50u);
}

static void Log_Status(uint32_t now, const char *tag)
{
    char                buf[128];
    Can_ErrorStatusType err = {0};

    (void)Can_GetErrorStatus(CanConf_CanController_0, &err);
    (void)snprintf(buf, sizeof(buf),
                   "[%6lu] %-6s st=%u duty=%3u fault=0x%02X inv=%lu | tx=%lu conf=%lu fail=%lu | tec=%u rec=%u\r\n",
                   (unsigned long)now, tag,
                   (unsigned)FanCtrl_State, (unsigned)FanCtrl_AppliedDuty, (unsigned)FanCtrl_FaultFlags,
                   (unsigned long)FanCtrl_InvalidCmdCount,
                   (unsigned long)Com_TxOkCount, (unsigned long)Com_TxConfCount, (unsigned long)Com_TxFailCount,
                   (unsigned)err.tec, (unsigned)err.rec);
    Log_Write(buf);
}
#endif

#if BOARDB_SELFTEST
/* mode: 0 = send nothing, 1 = valid, 2 = duty 101, 3 = repeat last alive */
typedef struct { uint8_t mode; uint8_t duty; const char *name; } SelfTest_StepType;

static const SelfTest_StepType SelfTest_Steps[] =
{
    { 1u, 60u, "valid 60%      -> RUN 60" },
    { 1u,  0u, "valid 0%       -> STOP" },
    { 0u,  0u, "no command     -> FAILSAFE after 300 ms" },
    { 1u, 60u, "resume 60%     -> RUN after 3 frames" },
    { 2u,  0u, "duty 101       -> ignored, FAILSAFE" },
    { 1u, 40u, "valid 40%      -> RUN 40 after 3 frames" },
    { 3u, 40u, "repeat alive   -> ignored, FAILSAFE" },
    { 1u, 60u, "valid 60%      -> RUN 60 after 3 frames" },
};
#define SELFTEST_NUM_STEPS  (sizeof(SelfTest_Steps) / sizeof(SelfTest_Steps[0]))

static uint8_t SelfTest_Alive = 0u;

static void SelfTest_SendCmd(const SelfTest_StepType *step)
{
    uint8_t     data[8] = {0u};
    Can_PduType pdu;

    if (step->mode == 0u)
    {
        return;
    }
    data[0] = (step->mode == 2u) ? 101u : step->duty;
    if (step->mode == 3u)
    {
        data[7] = (uint8_t)(SelfTest_Alive - 1u);   /* same value as the last frame */
    }
    else
    {
        data[7] = SelfTest_Alive++;
    }

    pdu.swPduHandle = 0xFFu;    /* not a ComStack PDU: CanIf ignores its confirmation */
    pdu.length      = 8u;
    pdu.id          = 0x100u;   /* A_FAN_CMD, received back through loopback */
    pdu.sdu         = data;
    (void)Can_Write(CanConf_CanHardwareObject_Tx, &pdu);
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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  Port_Init(&Port_Config);
  Can_Init(&Can_Config);
  Pwm_Init(&Pwm_Config);
  Com_Init();
  FanCtrl_Init();
  (void)Can_SetControllerMode(CanConf_CanController_0, CAN_T_START);   /* last: join the bus */

  uint32_t last10ms = HAL_GetTick();
#if BOARDB_LOG
  uint32_t lastLog   = HAL_GetTick();
  uint8_t  lastState = 0xFFu;
  Log_Write("\r\n=== AIDE board B start ===\r\n");
#endif
#if BOARDB_SELFTEST
  uint32_t testStart = HAL_GetTick();
  uint32_t last100ms = HAL_GetTick();
  uint8_t  lastStep  = 0xFFu;
#endif
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

	  /* USER CODE BEGIN 3 */
	     uint32_t now = HAL_GetTick();

	     /* 10 ms 태스크 흉내 (OS가 붙으면 Os_Tasks.c로 옮김) */
	     if ((now - last10ms) >= 10u)
	     {
	         last10ms += 10u;
	         Can_MainFunction_Read();      /* receive: Can -> CanIf -> PduR -> Com */
	         FanCtrl_MainFunction();       /* decide: command check, FAILSAFE, PWM */
	         Com_MainFunctionTx();         /* 100 ms: B_FAN_STATUS -> Can_Write */
	         Can_MainFunction_Write();     /* tx confirmation */
	         Can_MainFunction_BusOff();

#if BOARDB_LOG
	         if (FanCtrl_State != lastState)
	         {
	             lastState = FanCtrl_State;
	             Log_Status(now, "CHANGE");
	         }
#endif
	     }

#if BOARDB_SELFTEST
	     /* 100 ms: fake A_FAN_CMD, scenario step changes every 2 s */
	     if ((now - last100ms) >= 100u)
	     {
	         uint8_t step = (uint8_t)(((now - testStart) / SELFTEST_STEP_MS) % SELFTEST_NUM_STEPS);

	         last100ms += 100u;
	         if (step != lastStep)
	         {
	             lastStep = step;
#if BOARDB_LOG
	             {
	                 char buf[80];
	                 (void)snprintf(buf, sizeof(buf), "[%6lu] ---- step %u: %s\r\n",
	                                (unsigned long)now, (unsigned)step, SelfTest_Steps[step].name);
	                 Log_Write(buf);
	             }
#endif
	         }
	         SelfTest_SendCmd(&SelfTest_Steps[step]);
	     }
#endif

#if BOARDB_LOG
	     if ((now - lastLog) >= LOG_PERIOD_MS)
	     {
	         lastLog += LOG_PERIOD_MS;
	         Log_Status(now, "");
	     }
#endif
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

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
