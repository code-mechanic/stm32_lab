/**
 * @file    main.c
 * @brief   STM32G474RE Cryptography UART receiver application.
 *
 * Receives framed packets over USART2 (115200 8N1) consisting of a 40-byte
 * crypto_header_t ("CRYP" magic, cipher type, key length, payload length, key)
 * followed by encrypted payload bytes. Decrypts the payload using lib_crypto
 * and prints the header details, encrypted content, and decrypted content back
 * over USART2.
 */

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "main.h"
#include "log.h"
#include "crypto.h"

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

#define CRYPTO_MAX_PAYLOAD_LEN   (1024U)
#define UART_SYNC_TIMEOUT_MS     (100U)
#define UART_HEADER_TIMEOUT_MS   (2000U)
#define UART_PAYLOAD_TIMEOUT_MS  (5000U)

#define LOG_TAG                  "CRYPTO"

// +--------------------------------------------------------------------------+
// |                             Private Typedef enums                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

static uint8_t g_header_buf[CRYPTO_HEADER_SIZE];
static uint8_t g_cipher_buf[CRYPTO_MAX_PAYLOAD_LEN];
static uint8_t g_plain_buf[CRYPTO_MAX_PAYLOAD_LEN];

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

UART_HandleTypeDef huart2;

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void uart_log_write(const uint8_t *data, uint16_t len);
static void uart_clear_rx_errors(void);
static uint8_t uart_receive_header(crypto_header_t *hdr);
static void print_header_info(const crypto_header_t *hdr);
static void print_payload_text(const char *label, const uint8_t *data, uint16_t len);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

int main(void)
{
    crypto_header_t hdr;
    crypto_status_t status;
    HAL_StatusTypeDef hal_status;
    uint32_t frame_count = 0U;

    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART2_UART_Init();

    log_init(uart_log_write, HAL_GetTick);
    log_set_level(LOG_LEVEL_INFO);

    log_raw("\r\n========================================\r\n");
    LOG_I(LOG_TAG, "STM32 Lab - Cryptography (STM32G474RE)");
    LOG_U32(LOG_LEVEL_INFO, "CLK", "SYSCLK Hz = ", SystemCoreClock);
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Max payload bytes = ", CRYPTO_MAX_PAYLOAD_LEN);
    LOG_I(LOG_TAG, "Waiting for CRYP frame on USART2...");
    log_raw("========================================\r\n");

    while (1)
    {
        if (uart_receive_header(&hdr) == 0U)
        {
            continue;
        }

        if (hdr.payload_len > CRYPTO_MAX_PAYLOAD_LEN)
        {
            LOG_U32(LOG_LEVEL_ERROR, LOG_TAG, "Payload too large: ", hdr.payload_len);
            continue;
        }

        if (hdr.payload_len > 0U)
        {
            hal_status = HAL_UART_Receive(&huart2, g_cipher_buf, hdr.payload_len,
                                          UART_PAYLOAD_TIMEOUT_MS);
            if (hal_status != HAL_OK)
            {
                uart_clear_rx_errors();
                LOG_E(LOG_TAG, "Payload receive failed or timed out");
                continue;
            }
        }

        status = crypto_decrypt(&hdr, g_cipher_buf, g_plain_buf);
        if (status != CRYPTO_OK)
        {
            LOG_E(LOG_TAG, crypto_status_str(status));
            continue;
        }

        frame_count++;
        HAL_GPIO_TogglePin(LD2_GPIO_PORT, LD2_PIN);

        log_raw("\r\n----------------------------------------\r\n");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Frame #", frame_count);
        print_header_info(&hdr);
        print_payload_text("Encrypted", g_cipher_buf, hdr.payload_len);
        print_payload_text("Decrypted", g_plain_buf, hdr.payload_len);
        log_raw("----------------------------------------\r\n");
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

/**
 * @brief System Clock Configuration (HSI 16 MHz -> PLL -> 170 MHz SYSCLK)
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
    RCC_OscInitStruct.PLL.PLLN = 85;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    HAL_GPIO_WritePin(LD2_GPIO_PORT, LD2_PIN, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin = LD2_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LD2_GPIO_PORT, &GPIO_InitStruct);
}

static void MX_USART2_UART_Init(void)
{
    huart2.Instance = VCP_UART_INSTANCE;
    huart2.Init.BaudRate = VCP_UART_BAUDRATE;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }
}

static void uart_clear_rx_errors(void)
{
    __HAL_UART_CLEAR_FLAG(&huart2, UART_CLEAR_OREF | UART_CLEAR_FEF | UART_CLEAR_NEF);
}

/**
 * @brief Synchronize on "CRYP" magic bytes and receive + validate the 40-byte header.
 *
 * @param hdr Output decoded header.
 * @return 1 if a valid header was received, 0 otherwise.
 */
static uint8_t uart_receive_header(crypto_header_t *hdr)
{
    static const uint8_t magic[CRYPTO_MAGIC_LEN] = {
        CRYPTO_MAGIC_0, CRYPTO_MAGIC_1, CRYPTO_MAGIC_2, CRYPTO_MAGIC_3
    };
    uint8_t match_idx = 0U;
    uint8_t byte = 0U;
    HAL_StatusTypeDef hal_status;
    crypto_status_t status;

    while (match_idx < CRYPTO_MAGIC_LEN)
    {
        hal_status = HAL_UART_Receive(&huart2, &byte, 1U, UART_SYNC_TIMEOUT_MS);
        if (hal_status == HAL_TIMEOUT)
        {
            continue;
        }
        if (hal_status != HAL_OK)
        {
            uart_clear_rx_errors();
            match_idx = 0U;
            continue;
        }

        if (byte == magic[match_idx])
        {
            g_header_buf[match_idx] = byte;
            match_idx++;
        }
        else if (byte == magic[0])
        {
            g_header_buf[0] = byte;
            match_idx = 1U;
        }
        else
        {
            match_idx = 0U;
        }
    }

    hal_status = HAL_UART_Receive(&huart2, &g_header_buf[CRYPTO_MAGIC_LEN],
                                  (uint16_t)(CRYPTO_HEADER_SIZE - CRYPTO_MAGIC_LEN),
                                  UART_HEADER_TIMEOUT_MS);
    if (hal_status != HAL_OK)
    {
        uart_clear_rx_errors();
        LOG_E(LOG_TAG, "Header receive failed or timed out");
        return 0U;
    }

    status = crypto_parse_header(g_header_buf, CRYPTO_HEADER_SIZE, hdr);
    if (status != CRYPTO_OK)
    {
        LOG_E(LOG_TAG, crypto_status_str(status));
        return 0U;
    }

    return 1U;
}

static void print_header_info(const crypto_header_t *hdr)
{
    char key_str[CRYPTO_MAX_KEY_LEN + 1U];
    uint8_t i;

    LOG_I(LOG_TAG, crypto_cipher_name(hdr->cipher_type));
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Payload len = ", hdr->payload_len);

    if ((hdr->cipher_type == CRYPTO_CIPHER_CAESAR) ||
        (hdr->cipher_type == CRYPTO_CIPHER_ROT13))
    {
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Key (shift) = ", hdr->key[0]);
    }
    else
    {
        for (i = 0U; i < hdr->key_len; i++)
        {
            key_str[i] = (char)hdr->key[i];
        }
        key_str[hdr->key_len] = '\0';
        log_raw("[INFO] [CRYPTO] Key = ");
        log_raw(key_str);
        log_raw("\r\n");
    }
}

static void print_payload_text(const char *label, const uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint8_t prev = 0U;
    static const uint8_t crlf[2] = { (uint8_t)'\r', (uint8_t)'\n' };

    log_raw("[INFO] [CRYPTO] ");
    log_raw(label);
    log_raw(":\r\n");

    for (i = 0U; i < len; i++)
    {
        uint8_t ch = data[i];
        if ((ch == (uint8_t)'\n') && (prev != (uint8_t)'\r'))
        {
            uart_log_write(crlf, 2U);
        }
        else
        {
            uart_log_write(&ch, 1U);
        }
        prev = ch;
    }

    if ((len == 0U) || (data[len - 1U] != (uint8_t)'\n'))
    {
        log_raw("\r\n");
    }
}

// +--------------------------------------------------------------------------+
// |                           Private Callback Handlers                      |
// +--------------------------------------------------------------------------+

static void uart_log_write(const uint8_t *data, uint16_t len)
{
    (void)HAL_UART_Transmit(&huart2, data, len, HAL_MAX_DELAY);
}
