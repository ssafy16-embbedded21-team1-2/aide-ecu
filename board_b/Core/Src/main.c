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

/* USER CODE BEGIN PV */
/* 7단계 루프백 시험 (임시) */
volatile uint32_t CanTest_TxReqCount = 0u;   /* Can_Write가 CAN_OK를 반환한 횟수 */
volatile uint32_t CanTest_BusyCount  = 0u;   /* CAN_BUSY 횟수 */
static uint8_t    CanTest_Seq        = 0u;   /* 보낼 때마다 1씩 올라가는 번호 */

static const Can_IdType CanTest_Ids[3] = {0x100u, 0x300u, 0x200u};
static uint8_t          CanTest_IdIdx  = 0u;
volatile uint32_t       CanTest_TxCount[3] = {0u, 0u, 0u};   /* ID별 송신 성공 수 */

volatile uint16_t PwmTest_Duty = 0x0000u;
volatile uint8_t  PwmTest_Cmd  = 0u;              /* 1 = Idle, 2 = 현재 듀티 다시 적용 */
volatile Pwm_OutputStateType PwmTest_State;       /* GetOutputState 결과 */

/* 7-1 시험: 3초마다 다음 단계 */
static const uint16_t PwmTest_Profile[] = { 0x0000u, 0x4000u, 0x6000u, 0x8000u, 0x3333u, 0x0000u };
#define PWM_TEST_STEPS   (sizeof(PwmTest_Profile) / sizeof(PwmTest_Profile[0]))
volatile uint8_t PwmTest_Auto = 0u;    /* 1 = 자동 순서, 0 = 디버거로 직접 (6-2 방식) */
volatile uint8_t PwmTest_Step = 0u;    /* 지금 몇 번째 단계인지 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  Port_Init(&Port_Config);
  Can_Init(&Can_Config);
  (void)Can_SetControllerMode(CanConf_CanController_0, CAN_T_START);
  /* 7-3 B. 오버런 시험: 0x300 4개를 수신 처리 없이 연속 송신 */
  {
      uint8_t     burst[8] = {0xA5u, 0xA5u, 0xA5u, 0xA5u, 0xA5u, 0xA5u, 0xA5u, 0xA5u};
      Can_PduType pdu = { .swPduHandle = 1u, .length = 8u, .id = 0x300u, .sdu = burst };
      uint8_t     k;

      for (k = 0u; k < 3u; k++)
      {
          (void)Can_Write(CanConf_CanHardwareObject_Tx, &pdu);   /* 메일박스 3개 채움 */
      }
      HAL_Delay(2u);                  /* 3개 송신 끝 → FIFO0에 3개 (꽉 참) */
      Can_MainFunction_Write();       /* 송신 완료 처리 (Read는 일부러 안 부름) */

      (void)Can_Write(CanConf_CanHardwareObject_Tx, &pdu);       /* 4번째 */
      HAL_Delay(2u);                  /* 4번째 도착 → FIFO 넘침 → FOVR0 = 1 */
  }
  Pwm_Init(&Pwm_Config);
  uint32_t last10ms  = HAL_GetTick();
  uint32_t last100ms = HAL_GetTick();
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
	         static uint16_t applied   = 0xFFFFu;
	         static uint16_t stepTicks = 0u;

	         last10ms += 10u;
	         Can_MainFunction_Write();
	         Can_MainFunction_Read();
	         Can_MainFunction_BusOff();

	         /* Pwm 시험 */
	         if (PwmTest_Auto != 0u)
	         {
	             if (++stepTicks >= 300u)             /* 300 × 10 ms = 3초 */
	             {
	                 stepTicks = 0u;
	                 PwmTest_Step = (uint8_t)((PwmTest_Step + 1u) % PWM_TEST_STEPS);
	             }
	             PwmTest_Duty = PwmTest_Profile[PwmTest_Step];
	         }

	         if (PwmTest_Duty != applied)
	         {
	             applied = PwmTest_Duty;
	             Pwm_SetDutyCycle(PwmConf_PwmChannel_Fan, applied);
	         }

	         if (PwmTest_Cmd == 1u)
	         {
	             Pwm_SetOutputToIdle(PwmConf_PwmChannel_Fan);
	             PwmTest_Cmd = 0u;
	         }
	         else if (PwmTest_Cmd == 2u)
	         {
	             Pwm_SetDutyCycle(PwmConf_PwmChannel_Fan, PwmTest_Duty);
	             PwmTest_Cmd = 0u;
	         }

	         PwmTest_State = Pwm_GetOutputState(PwmConf_PwmChannel_Fan);
	     }

	     /* 100 ms마다 송신: ID를 0x100 → 0x300 → 0x200 순서로 */
	     if ((now - last100ms) >= 100u)
	     {
	         uint8_t     data[8];
	         uint8_t     i;
	         Can_PduType pdu;
	         Can_IdType  id = CanTest_Ids[CanTest_IdIdx];

	         last100ms += 100u;

	         for (i = 0u; i < 8u; i++)
	         {
	             /* 0x100만 순번 규칙 (7-2 검사 유지), 나머지는 0xA5 */
	             data[i] = (id == 0x100u) ? (uint8_t)(CanTest_Seq + i) : 0xA5u;
	         }
	         pdu.swPduHandle = 0u;
	         pdu.length      = 8u;
	         pdu.id          = id;
	         pdu.sdu         = data;

	         if (Can_Write(CanConf_CanHardwareObject_Tx, &pdu) == CAN_OK)
	         {
	             CanTest_TxReqCount++;
	             CanTest_TxCount[CanTest_IdIdx]++;
	             if (id == 0x100u)
	             {
	                 CanTest_Seq++;        /* 0x100을 보낼 때만 순번 증가 */
	             }
	             CanTest_IdIdx = (uint8_t)((CanTest_IdIdx + 1u) % 3u);
	         }
	         else
	         {
	             CanTest_BusyCount++;
	         }
	     }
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
