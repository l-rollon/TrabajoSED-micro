/* main.c - Juego del cerrojo */
#include "main.h"
/* USER CODE BEGIN Includes */
#include <stdlib.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PTD */
typedef enum {
  S0_APAGADO, S1_INICIO, S2_PREPARADO,
  S3_CALIENTE, S3_FRIO, S3_CORRECTO,
  S4_ABRE, S5_CIERRE, S6_SIN_INTENTOS
} Estado;
/* USER CODE END PTD */

/* USER CODE BEGIN PD */
/* ---------- Parametros ajustables ---------- */
#define MAX_INTENTOS       5
#define UMBRAL_CALIENTE    8     /* suma de diferencias (0..36) */
#define TIEMPO_CIERRE_MS   2000
#define ANTIRREBOTE_MS     30

/* ---------- Pines ---------- */
#define BTN_OK_PORT        GPIOA
#define BTN_OK_PIN         GPIO_PIN_0     /* boton de la placa */
#define BTN_POWER_PORT     GPIOB
#define BTN_POWER_PIN      GPIO_PIN_1     /* boton externo a 3V */

#define LED_ABIERTO        GPIO_PIN_12    /* verde   */
#define LED_ON             GPIO_PIN_13    /* naranja */
#define LED_CALIENTE       GPIO_PIN_14    /* rojo    */
#define LED_FRIO           GPIO_PIN_15    /* azul    */
/* USER CODE END PD */

ADC_HandleTypeDef hadc1;

/* USER CODE BEGIN PV */
/* Globales para poder verlas en "Live Expressions" */
Estado CurrentState = S0_APAGADO;
uint8_t D[4], guessD[4];
uint8_t intentos;
uint8_t FlagLock1;   /* 1 = cerrojo abierto */

static const uint32_t canal[4] = {
  ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_3, ADC_CHANNEL_8
};
static uint32_t tCierre;
static volatile uint8_t irqOK, irqPower;
static volatile uint32_t tOK, tPower;
/* USER CODE END PV */

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);

/* USER CODE BEGIN 0 */
/* ---------- Interrupciones de los botones ---------- */
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
  if (pin == BTN_OK_PIN)    { irqOK = 1;    tOK = HAL_GetTick(); }
  if (pin == BTN_POWER_PIN) { irqPower = 1; tPower = HAL_GetTick(); }
}

/* Valida la pulsacion si el pin sigue a 1 tras el antirrebote */
static uint8_t Pulsado(volatile uint8_t *irq, volatile uint32_t *t,
                       GPIO_TypeDef *port, uint16_t pin)
{
  if (*irq && (HAL_GetTick() - *t) >= ANTIRREBOTE_MS) {
    *irq = 0;
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET;
  }
  return 0;
}

/* ---------- Potenciometros: 12 bits -> digito 0..9 ---------- */
static void LeerDigitos(uint8_t *destino)
{
  ADC_ChannelConfTypeDef cfg = {0};
  cfg.Rank = 1;
  cfg.SamplingTime = ADC_SAMPLETIME_84CYCLES;

  for (int i = 0; i < 4; i++) {
    cfg.Channel = canal[i];
    if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK) Error_Handler();
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK) Error_Handler();
    destino[i] = (HAL_ADC_GetValue(&hadc1) * 10) / 4096;
    HAL_ADC_Stop(&hadc1);
  }
}

static uint8_t Distancia(void)
{
  uint8_t suma = 0;
  for (int i = 0; i < 4; i++) suma += abs(D[i] - guessD[i]);
  return suma;
}

/* ---------- Salidas ---------- */
static void Led(uint16_t pin, uint8_t encendido)
{
  HAL_GPIO_WritePin(GPIOD, pin, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Salidas(void)
{
  uint8_t parpadeo = (HAL_GetTick() / 250) % 2;
  uint8_t verde = 0, naranja = 1, rojo = 0, azul = 0;

  switch (CurrentState) {
    case S0_APAGADO:      naranja = 0; break;
    case S1_INICIO:       naranja = parpadeo; break;
    case S2_PREPARADO:    break;
    case S3_CALIENTE:     rojo = 1; break;
    case S3_FRIO:         azul = 1; break;
    case S3_CORRECTO:     rojo = 1; azul = 1; break;
    case S4_ABRE:         verde = 1; break;
    case S5_CIERRE:       verde = parpadeo; break;
    case S6_SIN_INTENTOS: rojo = parpadeo; azul = parpadeo; break;
  }

  FlagLock1 = (CurrentState == S4_ABRE || CurrentState == S5_CIERRE);

  Led(LED_ABIERTO, verde);
  Led(LED_ON, naranja);
  Led(LED_CALIENTE, rojo);
  Led(LED_FRIO, azul);
}

/* ---------- Maquina de estados ---------- */
static void Cerrojo_Init(void)
{
  CurrentState = S0_APAGADO;
  Salidas();
}

static void Cerrojo_Update(void)
{
  uint8_t POWER = Pulsado(&irqPower, &tPower, BTN_POWER_PORT, BTN_POWER_PIN);
  uint8_t pressOK = Pulsado(&irqOK, &tOK, BTN_OK_PORT, BTN_OK_PIN);

  if (POWER) {
    pressOK = 0;  /* POWER tiene prioridad */
    switch (CurrentState) {
      case S0_APAGADO: CurrentState = S1_INICIO; break;
      case S4_ABRE:    CurrentState = S5_CIERRE; tCierre = HAL_GetTick(); break;
      case S5_CIERRE:  break;  /* el cierre debe completarse */
      default:         CurrentState = S0_APAGADO; break;
    }
  }

  switch (CurrentState) {
    case S1_INICIO:
      if (pressOK) {
        LeerDigitos(D);
        intentos = MAX_INTENTOS;
        CurrentState = S2_PREPARADO;
      }
      break;

    case S2_PREPARADO:
      if (pressOK) {
        LeerDigitos(guessD);
        intentos--;
        uint8_t d = Distancia();
        if (d == 0)                    CurrentState = S3_CORRECTO;
        else if (d <= UMBRAL_CALIENTE) CurrentState = S3_CALIENTE;
        else                           CurrentState = S3_FRIO;
      }
      break;

    case S3_CALIENTE:
    case S3_FRIO:
      if (pressOK) CurrentState = (intentos > 0) ? S2_PREPARADO : S6_SIN_INTENTOS;
      break;

    case S3_CORRECTO:
      if (pressOK) CurrentState = S4_ABRE;
      break;

    case S5_CIERRE:
      if (HAL_GetTick() - tCierre >= TIEMPO_CIERRE_MS) CurrentState = S0_APAGADO;
      break;

    case S6_SIN_INTENTOS:
      if (pressOK) CurrentState = S1_INICIO;
      break;

    default:
      break;
  }

  Salidas();
}
/* USER CODE END 0 */

int main(void)
{
  HAL_Init();              /* HAL y SysTick (1 ms) */
  SystemClock_Config();    /* reloj */
  MX_GPIO_Init();          /* LEDs y botones */
  MX_ADC1_Init();          /* potenciometros */

  /* USER CODE BEGIN 2 */
  Cerrojo_Init();    /* estado inicial: apagado */
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    Cerrojo_Update();      /* maquina de estados */
  }
  /* USER CODE END 3 */
}

/* Oscilador interno HSI a 16 MHz */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  osc.HSIState = RCC_HSI_ON;
  osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  osc.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

  clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV1;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0) != HAL_OK) Error_Handler();
}

static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef cfg = {0};

  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK) Error_Handler();

  cfg.Channel = ADC_CHANNEL_1;
  cfg.Rank = 1;
  cfg.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK) Error_Handler();
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /* LEDs PD12..PD15 */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15,
                    GPIO_PIN_RESET);
  gpio.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &gpio);

  /* Botones: PA0 (OK) y PB1 (POWER) */
  gpio.Mode = GPIO_MODE_IT_RISING;
  gpio.Pull = GPIO_PULLDOWN;
  gpio.Pin = GPIO_PIN_0;
  HAL_GPIO_Init(GPIOA, &gpio);
  gpio.Pin = GPIO_PIN_1;
  HAL_GPIO_Init(GPIOB, &gpio);

  HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);
  HAL_NVIC_SetPriority(EXTI1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
