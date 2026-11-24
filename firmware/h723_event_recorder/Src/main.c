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
#include <string.h>
#include "app_m1.h"
#include "timebase.h"
#include "boot_id.h"
#include "button.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 应用层版本号：改代码后手动递增，用于串口自报与后续回归对比 */
#define APP_FW_VERSION      "0.5.1"
/* 串口发送超时：故意给小值，VCP 没接/没打开时也不会把 LED 心跳拖得太慢 */
#define APP_LOG_TIMEOUT_MS  20U
/* 主循环周期（ms）：窗口状态机/按键/串口触发的处理粒度 */
#define APP_LOOP_DELAY_MS   10U
/* LED 闪烁分频：50 × 10 ms = 500 ms 翻转一次（1 Hz 心跳） */
#define APP_LED_TOGGLE_LOOPS 50U
/* 速率统计打印分频：200 × 10 ms = 2 s */
#define APP_STATS_LOOPS     200U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

UART_HandleTypeDef huart3;

/* USER CODE BEGIN PV */
/* 复位后从 0 开始递增；串口日志里的计数跨复位归零，用来证明真的重新启动了 */
static uint32_t g_boot_tick = 0U;
/* 采样源速率统计的基线（上一次打印时的序号/时间，每 ~2 s 更新一次） */
static uint64_t g_last_stats_ts_us = 0ULL;
static uint32_t g_last_stats_seq = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
/* USER CODE BEGIN PFP */
static void app_log_str(const char *text);
static void app_log_u32(uint32_t value);
static void app_log_u64(uint64_t value);
static void app_log_hex32(uint32_t value);
static uint32_t app_uart_poll_byte(uint8_t *out);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*
 * M0 只做两件事：LED 心跳 + USART3 文本日志。
 * 这里刻意用阻塞式 HAL_UART_Transmit + 手写十进制转换：
 *   - 不引入 printf/newlib，减少代码体积和重定向复杂度；
 *   - 阻塞发送、超时 20 ms，行为可预期，板子没接串口时 LED 也不会卡死。
 * 后续 M1 再把日志改成非阻塞/环形缓冲。
 */
static void app_log_str(const char *text)
{
  (void)HAL_UART_Transmit(&huart3, (const uint8_t *)text,
                          (uint16_t)strlen(text), APP_LOG_TIMEOUT_MS);
}

static void app_log_u32(uint32_t value)
{
  char buf[11];              /* 10 位十进制 + '\0' */
  uint32_t pos = sizeof(buf) - 1U;

  buf[pos] = '\0';
  do
  {
    buf[--pos] = (char)('0' + (value % 10U));
    value /= 10U;
  } while (value != 0U);

  app_log_str(&buf[pos]);
}

static void app_log_u64(uint64_t value)
{
  char buf[21];              /* 20 位十进制 + '\0' */
  uint32_t pos = sizeof(buf) - 1U;

  buf[pos] = '\0';
  do
  {
    buf[--pos] = (char)('0' + (uint32_t)(value % 10U));
    value /= 10U;
  } while (value != 0U);

  app_log_str(&buf[pos]);
}

static void app_log_hex32(uint32_t value)
{
  static const char hexdigits[] = "0123456789ABCDEF";
  char buf[9];               /* 8 位十六进制 + '\0' */
  uint32_t i;

  for (i = 0U; i < 8U; i++)
  {
    buf[7U - i] = hexdigits[value & 0xFU];
    value >>= 4U;
  }
  buf[8] = '\0';
  app_log_str(buf);
}

/*
 * M1-T4：轮询 USART3 接收寄存器，取一个字节（不启用 RX 中断，避免与 CubeMX 生成的中断表纠缠）。
 * 返回 1 表示读到一个字节；'T' 作为“调试触发窗口”的命令（仅 M1，正式协议在 M2/M3）。
 */
static uint32_t app_uart_poll_byte(uint8_t *out)
{
  if ((huart3.Instance->ISR & USART_ISR_RXNE_RXFNE) != 0U)
  {
    *out = (uint8_t)(huart3.Instance->RDR);
    return 1U;
  }
  if ((huart3.Instance->ISR & USART_ISR_ORE) != 0U)
  {
    (void)huart3.Instance->ISR;
    (void)huart3.Instance->RDR;
  }
  return 0U;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  uint32_t tb_rc;
  uint32_t boot_id_val;
  uint32_t src_rc;
  app_m1_src_stats_t src_st;
  app_m1_window_info_t win_info;
  uint64_t src_now;
  uint64_t src_dts;
  uint32_t src_dseq;
  uint32_t src_rate;
  uint64_t now_us;
  uint32_t events;
  uint8_t rx_byte;
  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
  /*
   * M1-T1：时间基准（TIM2 1 MHz，64 位微秒）+ 启动标识（RTC 备份寄存器 + UID）。
   * 启动横幅在初始化之后打印，带上 boot_id / 定时器时钟 / 初始化返回码，
   * 便于串口侧直接核对（不用调试器也能看）。
   */
  tb_rc = timebase_init();
  boot_id_val = boot_id_init();

  app_log_str("\r\n");
  app_log_str("BOOT H723_EventRecorder M1 fw=" APP_FW_VERSION " boot=0x");
  app_log_hex32(boot_id_val);
  app_log_str(" bk=");
  app_log_u32(boot_id_backup_ok());
  app_log_str(" tbclk=");
  app_log_u32(timebase_timer_clock_hz());
  app_log_str(" tb_rc=");
  app_log_u32(tb_rc);
  app_log_str("\r\n");

  /* M1 应用层初始化（环形缓存；窗口状态机在 T4 加入） */
  app_m1_init();

#if APP_M1_BOOT_RING_SELFTEST
  /*
   * T2 遗留诊断（默认关闭）：环形缓存自检，灌 5000 条验证覆盖/按序号读取/统计。
   * 需要复现 T2 证据时把 app_m1.h 里 APP_M1_BOOT_RING_SELFTEST 改为 1。
   */
  {
    app_m1_ring_selftest_t ring_st;
    (void)app_m1_ring_selftest(&ring_st);
    app_log_str("RINGSELFTEST cap=");
    app_log_u32(ring_st.capacity);
    app_log_str(" prod=");
    app_log_u32(ring_st.produced);
    app_log_str(" ovw=");
    app_log_u32(ring_st.overwritten);
    app_log_str(" cnt=");
    app_log_u32(ring_st.count);
    app_log_str(" max=");
    app_log_u32(ring_st.max_used);
    app_log_str(" lo=");
    app_log_u32(ring_st.oldest_seq);
    app_log_str(" hi=");
    app_log_u32(ring_st.newest_seq);
    app_log_str(" ok=");
    app_log_u32(ring_st.ok);
    app_log_str("\r\n");
  }
#endif

  /* M1-T3：启动 240 Hz 合成采样源（TIM6 → 环缓存） */
  src_rc = app_m1_start_source();
  app_log_str("SRCSTART rc=");
  app_log_u32(src_rc);
  app_log_str("\r\n");

  /* M1-T4：按键 B1（PC13 EXTI）就绪，窗口状态机进入 ARMED */
  button_init();
  app_log_str("EVTREADY trigger: button B1 or UART 'T'\r\n");

  g_last_stats_ts_us = timebase_now_us();
  g_last_stats_seq = 0U;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    g_boot_tick++;
    now_us = timebase_now_us();

    /* 触发源 1：UART 单字节 'T'（M1 调试命令；便于主机脚本自动重复触发） */
    if ((app_uart_poll_byte(&rx_byte) != 0U) && (rx_byte == (uint8_t)'T'))
    {
      app_m1_request_trigger(APP_M1_TRIG_UART);
    }

    /* 触发源 2：板载 B1（PC13 EXTI，主循环去抖） */
    if (button_take_press(now_us) != 0U)
    {
      app_m1_request_trigger(APP_M1_TRIG_BUTTON);
    }

    /* 推进窗口状态机；READY 时打印摘要并确认（T5 改为二进制帧导出） */
    events = app_m1_poll(now_us);
    if ((events & APP_M1_EVT_WINDOW_READY) != 0U)
    {
      app_m1_get_window(&win_info);
      app_log_str("EVT trig=");
      app_log_u32(win_info.last_trigger_reason);
      app_log_str(" pre=");
      app_log_u32(win_info.pre_count);
      app_log_str(" post=");
      app_log_u32(win_info.post_count);
      app_log_str(" total=");
      app_log_u32(win_info.total_count);
      app_log_str(" first=");
      app_log_u32(win_info.seq_first);
      app_log_str(" last=");
      app_log_u32(win_info.seq_last);
      app_log_str(" t0=");
      app_log_u64(win_info.trigger_ts_us);
      app_log_str(" t1=");
      app_log_u64(win_info.ready_ts_us);
      app_log_str(" lat=");
      app_log_u64(win_info.ready_ts_us - win_info.trigger_ts_us);
      app_log_str("us trunc=");
      app_log_u32(win_info.pre_truncated);
      app_log_str(" lost=");
      app_log_u32(win_info.post_lost);
      app_log_str(" ign=");
      app_log_u32(win_info.ignored_count);
      app_log_str(" n=");
      app_log_u32(win_info.trigger_count);
      app_log_str("\r\n");
      app_m1_ack_window();
    }

    /* LED：每 APP_LED_TOGGLE_LOOPS 次循环（500 ms）翻转一次 => 1 Hz 心跳 */
    if ((g_boot_tick % APP_LED_TOGGLE_LOOPS) == 0U)
    {
      HAL_GPIO_TogglePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin);
    }

    /* 采样统计：每 APP_STATS_LOOPS 次循环（2 s）打印一次 */
    if ((g_boot_tick % APP_STATS_LOOPS) == 0U)
    {
      app_m1_get_src_stats(&src_st);
      src_now = timebase_now_us();
      src_dts = src_now - g_last_stats_ts_us;
      if (src_dts > 0ULL)
      {
        src_dseq = src_st.produced - g_last_stats_seq;
        src_rate = (uint32_t)(((uint64_t)src_dseq * 1000000ULL) / src_dts);
        app_log_str("SRC seq=");
        app_log_u32(src_st.produced);
        app_log_str(" ovw=");
        app_log_u32(src_st.overwritten);
        app_log_str(" cnt=");
        app_log_u32(src_st.count);
        app_log_str(" isr=");
        app_log_u32(src_st.isr_count);
        app_log_str(" rate=");
        app_log_u32(src_rate);
        app_log_str("Hz t=");
        app_log_u64(src_now);
        app_log_str("us btn=");
        app_log_u32(button_press_count());
        app_log_str(" pc13=");
        app_log_u32(button_pc13_level());
        app_log_str(" pa0=");
        app_log_u32(button_pa0_level());
        app_log_str("\r\n");
        g_last_stats_ts_us = src_now;
        g_last_stats_seq = src_st.produced;
      }
    }

    HAL_Delay(APP_LOOP_DELAY_MS);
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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 12;
  RCC_OscInitStruct.PLL.PLLP = 1;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart3, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart3, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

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
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LD1_GREEN_Pin */
  GPIO_InitStruct.Pin = LD1_GREEN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD1_GREEN_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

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
