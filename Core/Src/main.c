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
#include "string.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TELEMETRY_INTERVAL 1000  // 1 second in milliseconds
   // Example pin for buzzer     // Example port for buzzer
#define BUFFER_SIZE 128

#define BUZZER_PORT LD3_GPIO_Port
#define BUZZER_PIN LD3_Pin
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
#if defined ( __ICCARM__ ) /*!< IAR Compiler */
#pragma location=0x2007c000
ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
#pragma location=0x2007c0a0
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

#elif defined ( __CC_ARM )  /* MDK ARM Compiler */

__attribute__((at(0x2007c000))) ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
__attribute__((at(0x2007c0a0))) ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

#elif defined ( __GNUC__ ) /* GNU Compiler */

ETH_DMADescTypeDef DMARxDscrTab[ETH_RX_DESC_CNT] __attribute__((section(".RxDecripSection"))); /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef DMATxDscrTab[ETH_TX_DESC_CNT] __attribute__((section(".TxDecripSection")));   /* Ethernet Tx DMA Descriptors */
#endif

ETH_TxPacketConfig TxConfig;

ETH_HandleTypeDef heth;

UART_HandleTypeDef huart3;

PCD_HandleTypeDef hpcd_USB_OTG_FS;

/* USER CODE BEGIN PV */
uint32_t lastTelemetry = 0;
char rxBuffer[BUFFER_SIZE];
uint8_t rxIndex = 0;
uint8_t commandReady = 0;

// System state variables
uint8_t buzzer_state = 0;
uint8_t led_states[4] = {0, 0, 0, 0};  // LED1, LED2, LED3, LED4
uint8_t dc_output_state = 0;
uint8_t power_mode = 0;  // 0 = GRID, 1 = BATTERY
char system_status[32] = "OK";

// Simulated telemetry data (replace with actual sensor readings)
float current_1p = 12.5f;
float current_3p[3] = {12.1f, 12.3f, 12.7f};
float voltage_1p = 230.2f;
float voltage_3p[3] = {229.8f, 230.1f, 230.5f};
float power_1p = 2875.0f;
float power_3p[3] = {2850.0f, 2875.0f, 2900.0f};
uint8_t soc = 87;  // State of Charge
uint8_t soh = 94;  // State of Health
uint8_t battery_level = 87;
float energy_consumed = 125.7f;
float temp_batt = 28.5f;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ETH_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_USB_OTG_FS_PCD_Init(void);
/* USER CODE BEGIN PFP */
void processCommand(char* cmd);
void sendTelemetryData(void);
uint32_t millis(void);
void formatTimestamp(char* buffer, size_t bufferSize);
void updateTelemetryValues(void);
void setLED(uint8_t led_num, uint8_t state);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
  * @brief  Format current timestamp
  * @param  buffer: Buffer to store formatted timestamp
  * @param  bufferSize: Size of the buffer
  * @retval None
  */
void formatTimestamp(char* buffer, size_t bufferSize) {
    // Simple timestamp based on system ticks (replace with RTC if available)
    uint32_t seconds = HAL_GetTick() / 1000;
    uint32_t minutes = seconds / 60;
    uint32_t hours = minutes / 60;

    seconds %= 60;
    minutes %= 60;
    hours %= 24;

    snprintf(buffer, bufferSize, "2025-08-03 %02lu:%02lu:%02lu", hours, minutes, seconds);
}

/**
  * @brief  Update telemetry values (simulate sensor readings)
  * @retval None
  */
void updateTelemetryValues(void) {
    // Simulate varying sensor readings (replace with actual sensor code)
    static uint32_t update_counter = 0;
    update_counter++;

    // Simulate small variations in readings
    current_1p = 12.5f + (float)(update_counter % 10) * 0.1f - 0.5f;
    voltage_1p = 230.2f + (float)(update_counter % 20) * 0.05f - 0.5f;
    power_1p = current_1p * voltage_1p;

    // Update 3-phase values
    for(int i = 0; i < 3; i++) {
        current_3p[i] = current_1p + (float)(i - 1) * 0.2f;
        voltage_3p[i] = voltage_1p + (float)(i - 1) * 0.3f;
        power_3p[i] = current_3p[i] * voltage_3p[i];
    }

    // Simulate battery discharge
    if(power_mode == 1 && soc > 0) {  // Battery mode
        if(update_counter % 60 == 0) {  // Decrease SOC every minute
            soc--;
            battery_level = soc;
        }
    }

    // Update temperature (simulate heating/cooling)
    temp_batt = 28.5f + (float)(update_counter % 30) * 0.2f - 3.0f;

    // Update energy consumed
    energy_consumed += (power_1p / 1000.0f) / 3600.0f;  // Convert W to kWh per second
}

/**
  * @brief  Control LED state
  * @param  led_num: LED number (1-4)
  * @param  state: LED state (0=OFF, 1=ON)
  * @retval None
  */
void setLED(uint8_t led_num, uint8_t state) {
    GPIO_TypeDef* port;
    uint16_t pin;

    switch(led_num) {
        case 1: port = LD1_GPIO_Port; pin = LD1_Pin; break;
        case 2: port = LD2_GPIO_Port; pin = LD2_Pin; break;
        case 3: port = LD3_GPIO_Port; pin = LD3_Pin; break;
        case 4: port = LD1_GPIO_Port; pin = LD1_Pin; break;
        default: return;
    }

    HAL_GPIO_WritePin(port, pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
    led_states[led_num - 1] = state;
}

/**
  * @brief  Custom millis function using HAL_GetTick()
  * @retval Current time in milliseconds
  */
uint32_t millis(void) {
    return HAL_GetTick();
}



/**
  * @brief  Process incoming serial commands
  * @param  cmd: Command string to process
  * @retval None
  */
void processCommand(char* cmd) {
    // System Commands
    if (strncmp(cmd, "OPA00", 5) == 0) {
        // Ping response
        HAL_UART_Transmit(&huart3, (uint8_t*)"OPA00_ACK\r\n", 10, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA17", 5) == 0) {
        // Request status
        HAL_UART_Transmit(&huart3, (uint8_t*)"OPA17_STATUS_OK\r\n", 17, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPD0202", 7) == 0) {
        // Request diagnostics
        HAL_UART_Transmit(&huart3, (uint8_t*)"DIAGNOSTICS_OK\r\n", 16, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA20", 5) == 0) {
        // Reset system
        HAL_UART_Transmit(&huart3, (uint8_t*)"SYSTEM_RESET\r\n", 14, HAL_MAX_DELAY);
        HAL_Delay(100);
        NVIC_SystemReset();
    }
    else if (strncmp(cmd, "OPA21", 5) == 0) {
        // Set time (format: OPA21:2025-08-03 14:30:25)
        HAL_UART_Transmit(&huart3, (uint8_t*)"TIME_SET\r\n", 10, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA40", 5) == 0) {
        // Acknowledge alarm
        strcpy(system_status, "OK");
        HAL_UART_Transmit(&huart3, (uint8_t*)"ALARM_ACK\r\n", 11, HAL_MAX_DELAY);
    }
    // Buzzer Commands
    else if (strncmp(cmd, "OPA01", 5) == 0) {
        // Turn on buzzer
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
        buzzer_state = 1;
        HAL_UART_Transmit(&huart3, (uint8_t*)"BUZZER_ON\r\n", 11, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA02", 5) == 0) {
        // Turn off buzzer
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
        buzzer_state = 0;
        HAL_UART_Transmit(&huart3, (uint8_t*)"BUZZER_OFF\r\n", 12, HAL_MAX_DELAY);
    }
    // Power Commands
    else if (strncmp(cmd, "OPA03", 5) == 0) {
        // Query power source
        char response[32];
        snprintf(response, sizeof(response), "POWER_SOURCE:%s\r\n",
                 power_mode ? "BATTERY" : "GRID");
        HAL_UART_Transmit(&huart3, (uint8_t*)response, strlen(response), HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA04", 5) == 0) {
        // DC output on
        HAL_GPIO_WritePin(LD2_GPIO_Port,LD2_Pin, GPIO_PIN_SET);
        dc_output_state = 1;
        HAL_UART_Transmit(&huart3, (uint8_t*)"DC_OUTPUT_ON\r\n", 14, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA05", 5) == 0) {
        // DC off, AC on
        HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
        dc_output_state = 0;
        HAL_UART_Transmit(&huart3, (uint8_t*)"DC_OFF_AC_ON\r\n", 14, HAL_MAX_DELAY);
    }
    // LED Commands (ON)
    else if (strncmp(cmd, "OPA06", 5) == 0) {
        setLED(1, 1);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED1_ON\r\n", 9, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA07", 5) == 0) {
        setLED(2, 1);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED2_ON\r\n", 9, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA08", 5) == 0) {
        setLED(3, 1);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED3_ON\r\n", 9, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA09", 5) == 0) {
        setLED(4, 1);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED4_ON\r\n", 9, HAL_MAX_DELAY);
    }
    // LED Commands (OFF)
    else if (strncmp(cmd, "OPA10", 5) == 0) {
        setLED(1, 0);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED1_OFF\r\n", 10, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA11", 5) == 0) {
        setLED(2, 0);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED2_OFF\r\n", 10, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA12", 5) == 0) {
        setLED(3, 0);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED3_OFF\r\n", 10, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA13", 5) == 0) {
        setLED(4, 0);
        HAL_UART_Transmit(&huart3, (uint8_t*)"LED4_OFF\r\n", 10, HAL_MAX_DELAY);
    }
    // Power Mode Commands
    else if (strncmp(cmd, "OPA14", 5) == 0) {
        // Switch to battery mode
        power_mode = 1;
        HAL_UART_Transmit(&huart3, (uint8_t*)"BATTERY_MODE\r\n", 14, HAL_MAX_DELAY);
    }
    else if (strncmp(cmd, "OPA15", 5) == 0) {
        // Switch to grid mode
        power_mode = 0;
        HAL_UART_Transmit(&huart3, (uint8_t*)"GRID_MODE\r\n", 11, HAL_MAX_DELAY);
    }
    else {
        // Unknown command
        HAL_UART_Transmit(&huart3, (uint8_t*)"UNKNOWN_CMD\r\n", 13, HAL_MAX_DELAY);
    }
}


/**
  * @brief  Send comprehensive telemetry data over UART in JSON format
  * @retval None
  */
void sendTelemetryData(void) {
    char telemetryBuffer[1024];  // Large buffer for JSON data
    char timestamp[32];

    // Update telemetry values
    updateTelemetryValues();

    // Format timestamp
    formatTimestamp(timestamp, sizeof(timestamp));

    // Create JSON telemetry message according to README specification
    // NEW (single line JSON):
    int len = snprintf(telemetryBuffer, sizeof(telemetryBuffer),
        "{\"Current_1P\":%.2f,\"Current_3P\":[%.2f,%.2f,%.2f],\"Voltage_1P\":%.2f,\"Voltage_3P\":[%.2f,%.2f,%.2f],\"Power_1P\":%.1f,\"Power_3P\":[%.1f,%.1f,%.1f],\"SOC\":%d,\"SOH\":%d,\"Battery_Level\":%d,\"Energy_Consumed\":%.2f,\"Temp_Batt\":%.1f,\"System_Status\":\"%s\",\"Power_Mode\":\"%s\",\"DC_Output\":%s,\"Buzzer_State\":%s,\"LED_States\":[%d,%d,%d,%d],\"Timestamp\":\"%s\"}\r\n",
        // Same parameters as before:
        current_1p,
        current_3p[0], current_3p[1], current_3p[2],
        voltage_1p,
        voltage_3p[0], voltage_3p[1], voltage_3p[2],
        power_1p,
        power_3p[0], power_3p[1], power_3p[2],
        soc, soh, battery_level,
        energy_consumed, temp_batt,
        system_status,
        power_mode ? "BATTERY" : "GRID",
        dc_output_state ? "true" : "false",
        buzzer_state ? "true" : "false",
        led_states[0], led_states[1], led_states[2], led_states[3],
        timestamp
    );

    // In sendTelemetryData(), after the snprintf but before HAL_UART_Transmit:
    if (len > 0 && len < sizeof(telemetryBuffer)) {
        // Send a simple debug message first
        char debug[50];
        sprintf(debug, "JSON_LENGTH:%d\r\n", len);
        HAL_UART_Transmit(&huart3, (uint8_t*)debug, strlen(debug), HAL_MAX_DELAY);

        // Then send the actual JSON
        HAL_UART_Transmit(&huart3, (uint8_t*)telemetryBuffer, len, HAL_MAX_DELAY);
    }

    // Send telemetry data
    if (len > 0 && len < sizeof(telemetryBuffer)) {
        HAL_UART_Transmit(&huart3, (uint8_t*)telemetryBuffer, len, HAL_MAX_DELAY);
    }
}

/**
  * @brief  UART Receive Complete Callback
  * @param  huart: UART handle
  * @retval None
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART3) {
        uint8_t receivedChar;

        // Get the received character
        receivedChar = rxBuffer[rxIndex];

        // Check for end of command (newline or carriage return)
        if (receivedChar == '\n' || receivedChar == '\r') {
            if (rxIndex > 0) {
                rxBuffer[rxIndex] = '\0';  // Null terminate the string
                commandReady = 1;          // Set flag to process command in main loop
            }
            rxIndex = 0;  // Reset buffer index
        } else {
            // Add character to buffer if there's space
            if (rxIndex < BUFFER_SIZE - 1) {
                rxIndex++;
            } else {
                rxIndex = 0;  // Reset if buffer full
            }
        }

        // Continue receiving next character
        HAL_UART_Receive_IT(&huart3, (uint8_t*)&rxBuffer[rxIndex], 1);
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
  MX_ETH_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  /* USER CODE BEGIN 2 */
  // Start UART interrupt reception
  HAL_UART_Receive_IT(&huart3, (uint8_t*)&rxBuffer[rxIndex], 1);

  // Send startup message
  HAL_UART_Transmit(&huart3, (uint8_t*)"STM32 Command Handler Ready\r\n", 29, HAL_MAX_DELAY);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	    // Check for incoming commands (equivalent to Serial.available())
	    if (commandReady) {
	        processCommand(rxBuffer);
	        commandReady = 0;  // Reset flag
	    }

	    // Send telemetry periodically
	    if (millis() - lastTelemetry > TELEMETRY_INTERVAL) {
	        //HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
	        sendTelemetryData();
	        lastTelemetry = millis();
	    }
	    // Small delay to prevent overwhelming the system
	    //HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);

	    // Add this temporarily in your main loop for testing

	    HAL_Delay(1);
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 96;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ETH Initialization Function
  * @param None
  * @retval None
  */
static void MX_ETH_Init(void)
{

  /* USER CODE BEGIN ETH_Init 0 */

  /* USER CODE END ETH_Init 0 */

   static uint8_t MACAddr[6];

  /* USER CODE BEGIN ETH_Init 1 */

  /* USER CODE END ETH_Init 1 */
  heth.Instance = ETH;
  MACAddr[0] = 0x00;
  MACAddr[1] = 0x80;
  MACAddr[2] = 0xE1;
  MACAddr[3] = 0x00;
  MACAddr[4] = 0x00;
  MACAddr[5] = 0x00;
  heth.Init.MACAddr = &MACAddr[0];
  heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
  heth.Init.TxDesc = DMATxDscrTab;
  heth.Init.RxDesc = DMARxDscrTab;
  heth.Init.RxBuffLen = 1524;

  /* USER CODE BEGIN MACADDRESS */

  /* USER CODE END MACADDRESS */

  if (HAL_ETH_Init(&heth) != HAL_OK)
  {
    Error_Handler();
  }

  memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));
  TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
  TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
  TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;
  /* USER CODE BEGIN ETH_Init 2 */

  /* USER CODE END ETH_Init 2 */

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
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief USB_OTG_FS Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_OTG_FS_PCD_Init(void)
{

  /* USER CODE BEGIN USB_OTG_FS_Init 0 */

  /* USER CODE END USB_OTG_FS_Init 0 */

  /* USER CODE BEGIN USB_OTG_FS_Init 1 */

  /* USER CODE END USB_OTG_FS_Init 1 */
  hpcd_USB_OTG_FS.Instance = USB_OTG_FS;
  hpcd_USB_OTG_FS.Init.dev_endpoints = 6;
  hpcd_USB_OTG_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_OTG_FS.Init.dma_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_OTG_FS.Init.Sof_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.vbus_sensing_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.use_dedicated_ep1 = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_OTG_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_OTG_FS_Init 2 */

  /* USER CODE END USB_OTG_FS_Init 2 */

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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD1_Pin|LD3_Pin|LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(USB_PowerSwitchOn_GPIO_Port, USB_PowerSwitchOn_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : USER_Btn_Pin */
  GPIO_InitStruct.Pin = USER_Btn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USER_Btn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD1_Pin LD3_Pin LD2_Pin */
  GPIO_InitStruct.Pin = LD1_Pin|LD3_Pin|LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_PowerSwitchOn_Pin */
  GPIO_InitStruct.Pin = USB_PowerSwitchOn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(USB_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_OverCurrent_Pin */
  GPIO_InitStruct.Pin = USB_OverCurrent_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USB_OverCurrent_GPIO_Port, &GPIO_InitStruct);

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
