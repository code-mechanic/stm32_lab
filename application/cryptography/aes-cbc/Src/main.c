/**
 * @file    main.c
 * @brief   STM32G474RE AES-128-CBC encrypt/decrypt verification using STCryptoLib (CMOX).
 *
 * Step-by-step verification against NIST SP 800-38A Appendix F.2.1
 * (CBC-AES128.Encrypt) and F.2.2 (CBC-AES128.Decrypt):
 *   1. Initialize STCryptoLib (cmox_initialize)
 *   2. Print Key, IV, Plaintext, and Expected Ciphertext
 *   3. Encrypt Plaintext with AES-128-CBC (cmox_cipher_encrypt)
 *   4. Verify Computed Ciphertext vs. Expected Ciphertext (cmox_utils_compare)
 *   5. Decrypt Computed Ciphertext with AES-128-CBC (cmox_cipher_decrypt)
 *   6. Verify Decrypted Plaintext vs. Original Plaintext (cmox_utils_compare)
 *   7. Finalize STCryptoLib (cmox_finalize) and report overall result
 *
 * All details are printed over USART2 (115200 8N1).
 */

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "main.h"
#include "log.h"
#include "cmox_init.h"
#include "cipher/cmox_cbc.h"
#include "utils/cmox_utils_compare.h"

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

#define AES_KEY_SIZE_BYTES       (16U)
#define AES_IV_SIZE_BYTES        (16U)
#define AES_BLOCK_SIZE_BYTES     (16U)
#define AES_DATA_SIZE_BYTES      (64U)

#define LOG_TAG                  "AES-CBC"

// +--------------------------------------------------------------------------+
// |                             Private Typedef enums                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

/*
 * Test vectors from NIST Special Publication 800-38A,
 * Appendix F.2.1: CBC-AES128.Encrypt
 */
static const uint8_t g_aes_key[AES_KEY_SIZE_BYTES] = {
    0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
    0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
};

static const uint8_t g_aes_iv[AES_IV_SIZE_BYTES] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
};

static const uint8_t g_aes_plaintext[AES_DATA_SIZE_BYTES] = {
    /* Block #1 */
    0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96,
    0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a,
    /* Block #2 */
    0xae, 0x2d, 0x8a, 0x57, 0x1e, 0x03, 0xac, 0x9c,
    0x9e, 0xb7, 0x6f, 0xac, 0x45, 0xaf, 0x8e, 0x51,
    /* Block #3 */
    0x30, 0xc8, 0x1c, 0x46, 0xa3, 0x5c, 0xe4, 0x11,
    0xe5, 0xfb, 0xc1, 0x19, 0x1a, 0x0a, 0x52, 0xef,
    /* Block #4 */
    0xf6, 0x9f, 0x24, 0x45, 0xdf, 0x4f, 0x9b, 0x17,
    0xad, 0x2b, 0x41, 0x7b, 0xe6, 0x6c, 0x37, 0x10
};

static const uint8_t g_aes_expected_cipher[AES_DATA_SIZE_BYTES] = {
    /* Block #1 */
    0x76, 0x49, 0xab, 0xac, 0x81, 0x19, 0xb2, 0x46,
    0xce, 0xe9, 0x8e, 0x9b, 0x12, 0xe9, 0x19, 0x7d,
    /* Block #2 */
    0x50, 0x86, 0xcb, 0x9b, 0x50, 0x72, 0x19, 0xee,
    0x95, 0xdb, 0x11, 0x3a, 0x91, 0x76, 0x78, 0xb2,
    /* Block #3 */
    0x73, 0xbe, 0xd6, 0xb8, 0xe3, 0xc1, 0x74, 0x3b,
    0x71, 0x16, 0xe6, 0x9e, 0x22, 0x22, 0x95, 0x16,
    /* Block #4 */
    0x3f, 0xf1, 0xca, 0xa1, 0x68, 0x1f, 0xac, 0x09,
    0x12, 0x0e, 0xca, 0x30, 0x75, 0x86, 0xe1, 0xa7
};

static uint8_t g_aes_computed_cipher[AES_DATA_SIZE_BYTES];
static uint8_t g_aes_decrypted_plain[AES_DATA_SIZE_BYTES];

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
static void print_hex_buffer(const char *label, const uint8_t *data, size_t len);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

int main(void)
{
    cmox_init_retval_t init_ret;
    cmox_cipher_retval_t cipher_ret;
    cmox_utils_retval_t cmp_ret;
    uint32_t fault_check = 0U;
    size_t computed_cipher_len = 0U;
    size_t decrypted_plain_len = 0U;
    uint8_t enc_verified = 0U;
    uint8_t dec_verified = 0U;
    uint8_t all_passed = 0U;

    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART2_UART_Init();

    log_init(uart_log_write, HAL_GetTick);
    log_set_level(LOG_LEVEL_INFO);

    log_raw("\r\n========================================================\r\n");
    LOG_I(LOG_TAG, "STM32 Lab - AES-128-CBC (NIST SP 800-38A F.2.1 / F.2.2)");
    LOG_U32(LOG_LEVEL_INFO, "CLK", "SYSCLK Hz = ", SystemCoreClock);
    log_raw("========================================================\r\n");

    /* ---------------------------------------------------------------------- */
    /* Step 1: Initialize STCryptoLib                                         */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 1: Initialize STCryptoLib ---\r\n");
    LOG_I(LOG_TAG, "Calling cmox_initialize(pInitArg = NULL)");
    init_ret = cmox_initialize(NULL);
    LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "cmox_initialize retval   = ", init_ret);
    LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Expected CMOX_INIT_SUCCESS = ", CMOX_INIT_SUCCESS);
    if (init_ret != CMOX_INIT_SUCCESS)
    {
        LOG_E(LOG_TAG, "Step 1 FAILED: STCryptoLib initialization error");
        Error_Handler();
    }

    /* ---------------------------------------------------------------------- */
    /* Step 2: Display Test Vectors (NIST SP 800-38A F.2.1)                   */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 2: Input Test Vectors (NIST SP 800-38A F.2.1) ---\r\n");
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Key length (bytes)       = ", AES_KEY_SIZE_BYTES);
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "IV length (bytes)        = ", AES_IV_SIZE_BYTES);
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Block size (bytes)       = ", AES_BLOCK_SIZE_BYTES);
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Data length (bytes)      = ", AES_DATA_SIZE_BYTES);
    print_hex_buffer("Key", g_aes_key, sizeof(g_aes_key));
    print_hex_buffer("IV", g_aes_iv, sizeof(g_aes_iv));
    print_hex_buffer("Plaintext (Original)", g_aes_plaintext, sizeof(g_aes_plaintext));
    print_hex_buffer("Expected Ciphertext", g_aes_expected_cipher, sizeof(g_aes_expected_cipher));

    /* ---------------------------------------------------------------------- */
    /* Step 3: Encrypt Plaintext using AES-128-CBC (F.2.1)                    */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 3: Encrypt (cmox_cipher_encrypt) ---\r\n");
    LOG_I(LOG_TAG, "  P_algo       = CMOX_AES_CBC_ENC_ALGO (AES-128-CBC fast)");
    LOG_I(LOG_TAG, "  P_pInput     = g_aes_plaintext");
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_inputLen   = ", (uint32_t)sizeof(g_aes_plaintext));
    LOG_I(LOG_TAG, "  P_pKey       = g_aes_key");
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_keyLen     = ", (uint32_t)sizeof(g_aes_key));
    LOG_I(LOG_TAG, "  P_pIv        = g_aes_iv");
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_ivLen      = ", (uint32_t)sizeof(g_aes_iv));
    LOG_I(LOG_TAG, "  P_pOutput    = g_aes_computed_cipher");
    LOG_I(LOG_TAG, "  P_pOutputLen = &computed_cipher_len");

    cipher_ret = cmox_cipher_encrypt(CMOX_AES_CBC_ENC_ALGO,
                                     g_aes_plaintext, sizeof(g_aes_plaintext),
                                     g_aes_key, sizeof(g_aes_key),
                                     g_aes_iv, sizeof(g_aes_iv),
                                     g_aes_computed_cipher, &computed_cipher_len);
    LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Encrypt retval           = ", cipher_ret);
    LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Expected CIPHER_SUCCESS  = ", CMOX_CIPHER_SUCCESS);
    LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Output length (bytes)    = ", (uint32_t)computed_cipher_len);

    if (cipher_ret != CMOX_CIPHER_SUCCESS)
    {
        LOG_E(LOG_TAG, "Step 3 FAILED: cmox_cipher_encrypt returned error");
    }
    else if (computed_cipher_len != sizeof(g_aes_expected_cipher))
    {
        LOG_E(LOG_TAG, "Step 3 FAILED: unexpected ciphertext length");
    }
    else
    {
        print_hex_buffer("Computed Ciphertext", g_aes_computed_cipher, computed_cipher_len);
    }

    /* ---------------------------------------------------------------------- */
    /* Step 4: Verify Computed Ciphertext vs. Expected Ciphertext             */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 4: Verify Ciphertext (cmox_utils_compare) ---\r\n");
    if ((cipher_ret == CMOX_CIPHER_SUCCESS) &&
        (computed_cipher_len == sizeof(g_aes_expected_cipher)))
    {
        LOG_I(LOG_TAG, "  P_pBuf1      = g_aes_computed_cipher");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_Len1       = ", (uint32_t)computed_cipher_len);
        LOG_I(LOG_TAG, "  P_pBuf2      = g_aes_expected_cipher");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_Len2       = ", (uint32_t)sizeof(g_aes_expected_cipher));
        LOG_I(LOG_TAG, "  P_pFaultCheck = &fault_check");

        fault_check = 0U;
        cmp_ret = cmox_utils_compare(g_aes_computed_cipher, (uint32_t)computed_cipher_len,
                                     g_aes_expected_cipher, (uint32_t)sizeof(g_aes_expected_cipher),
                                     &fault_check);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Compare retval           = ", cmp_ret);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Compare fault_check      = ", fault_check);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Expected AUTH_SUCCESS    = ", CMOX_UTILS_AUTH_SUCCESS);

        if ((cmp_ret == CMOX_UTILS_AUTH_SUCCESS) && (fault_check == CMOX_UTILS_AUTH_SUCCESS))
        {
            enc_verified = 1U;
            LOG_I(LOG_TAG, "Encrypt Verification: PASS (matches NIST SP 800-38A F.2.1)");
        }
        else
        {
            LOG_E(LOG_TAG, "Encrypt Verification: FAIL (ciphertext mismatch)");
        }
    }
    else
    {
        LOG_E(LOG_TAG, "Step 4 SKIPPED: encryption did not succeed");
    }

    /* ---------------------------------------------------------------------- */
    /* Step 5: Decrypt Computed Ciphertext using AES-128-CBC (F.2.2)          */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 5: Decrypt (cmox_cipher_decrypt) ---\r\n");
    if ((cipher_ret == CMOX_CIPHER_SUCCESS) &&
        (computed_cipher_len == sizeof(g_aes_expected_cipher)))
    {
        LOG_I(LOG_TAG, "  P_algo       = CMOX_AES_CBC_DEC_ALGO (AES-128-CBC fast)");
        LOG_I(LOG_TAG, "  P_pInput     = g_aes_computed_cipher");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_inputLen   = ", (uint32_t)computed_cipher_len);
        LOG_I(LOG_TAG, "  P_pKey       = g_aes_key");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_keyLen     = ", (uint32_t)sizeof(g_aes_key));
        LOG_I(LOG_TAG, "  P_pIv        = g_aes_iv");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_ivLen      = ", (uint32_t)sizeof(g_aes_iv));
        LOG_I(LOG_TAG, "  P_pOutput    = g_aes_decrypted_plain");
        LOG_I(LOG_TAG, "  P_pOutputLen = &decrypted_plain_len");

        cipher_ret = cmox_cipher_decrypt(CMOX_AES_CBC_DEC_ALGO,
                                         g_aes_computed_cipher, computed_cipher_len,
                                         g_aes_key, sizeof(g_aes_key),
                                         g_aes_iv, sizeof(g_aes_iv),
                                         g_aes_decrypted_plain, &decrypted_plain_len);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Decrypt retval           = ", cipher_ret);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Expected CIPHER_SUCCESS  = ", CMOX_CIPHER_SUCCESS);
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "Output length (bytes)    = ", (uint32_t)decrypted_plain_len);

        if (cipher_ret != CMOX_CIPHER_SUCCESS)
        {
            LOG_E(LOG_TAG, "Step 5 FAILED: cmox_cipher_decrypt returned error");
        }
        else if (decrypted_plain_len != sizeof(g_aes_plaintext))
        {
            LOG_E(LOG_TAG, "Step 5 FAILED: unexpected plaintext length");
        }
        else
        {
            print_hex_buffer("Decrypted Plaintext", g_aes_decrypted_plain, decrypted_plain_len);
        }
    }
    else
    {
        LOG_E(LOG_TAG, "Step 5 SKIPPED: encryption did not succeed");
    }

    /* ---------------------------------------------------------------------- */
    /* Step 6: Verify Decrypted Plaintext vs. Original Plaintext              */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 6: Verify Plaintext (cmox_utils_compare) ---\r\n");
    if ((enc_verified != 0U) &&
        (cipher_ret == CMOX_CIPHER_SUCCESS) &&
        (decrypted_plain_len == sizeof(g_aes_plaintext)))
    {
        LOG_I(LOG_TAG, "  P_pBuf1      = g_aes_decrypted_plain");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_Len1       = ", (uint32_t)decrypted_plain_len);
        LOG_I(LOG_TAG, "  P_pBuf2      = g_aes_plaintext");
        LOG_U32(LOG_LEVEL_INFO, LOG_TAG, "  P_Len2       = ", (uint32_t)sizeof(g_aes_plaintext));
        LOG_I(LOG_TAG, "  P_pFaultCheck = &fault_check");

        fault_check = 0U;
        cmp_ret = cmox_utils_compare(g_aes_decrypted_plain, (uint32_t)decrypted_plain_len,
                                     g_aes_plaintext, (uint32_t)sizeof(g_aes_plaintext),
                                     &fault_check);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Compare retval           = ", cmp_ret);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Compare fault_check      = ", fault_check);
        LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "Expected AUTH_SUCCESS    = ", CMOX_UTILS_AUTH_SUCCESS);

        if ((cmp_ret == CMOX_UTILS_AUTH_SUCCESS) && (fault_check == CMOX_UTILS_AUTH_SUCCESS))
        {
            dec_verified = 1U;
            LOG_I(LOG_TAG, "Decrypt Verification: PASS (matches original plaintext)");
        }
        else
        {
            LOG_E(LOG_TAG, "Decrypt Verification: FAIL (plaintext mismatch)");
        }
    }
    else
    {
        LOG_E(LOG_TAG, "Step 6 SKIPPED: decryption or prior step did not succeed");
    }

    /* ---------------------------------------------------------------------- */
    /* Step 7: Finalize STCryptoLib and Report Overall Result                 */
    /* ---------------------------------------------------------------------- */
    log_raw("\r\n--- Step 7: Finalize & Summary ---\r\n");
    init_ret = cmox_finalize(NULL);
    LOG_HEX32(LOG_LEVEL_INFO, LOG_TAG, "cmox_finalize retval     = ", init_ret);

    all_passed = ((enc_verified != 0U) && (dec_verified != 0U)) ? 1U : 0U;
    LOG_I(LOG_TAG, (enc_verified != 0U) ? "  Encrypt (F.2.1): PASS" : "  Encrypt (F.2.1): FAIL");
    LOG_I(LOG_TAG, (dec_verified != 0U) ? "  Decrypt (F.2.2): PASS" : "  Decrypt (F.2.2): FAIL");

    if (all_passed != 0U)
    {
        LOG_I(LOG_TAG, "Overall Result: PASS");
        HAL_GPIO_WritePin(LD2_GPIO_PORT, LD2_PIN, GPIO_PIN_SET);
    }
    else
    {
        LOG_E(LOG_TAG, "Overall Result: FAIL");
    }
    log_raw("========================================================\r\n");

    while (1)
    {
        if (all_passed == 0U)
        {
            HAL_GPIO_TogglePin(LD2_GPIO_PORT, LD2_PIN);
            HAL_Delay(200U);
        }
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

static void print_hex_buffer(const char *label, const uint8_t *data, size_t len)
{
    static const char hex_digits[] = "0123456789abcdef";
    char hex_pair[3];
    size_t i;

    log_raw("[INFO] [" LOG_TAG "] ");
    log_raw(label);
    log_raw(":\r\n");

    hex_pair[2] = '\0';
    for (i = 0U; i < len; i++)
    {
        if ((i % AES_BLOCK_SIZE_BYTES) == 0U)
        {
            log_raw("  ");
        }
        hex_pair[0] = hex_digits[(data[i] >> 4U) & 0x0FU];
        hex_pair[1] = hex_digits[data[i] & 0x0FU];
        log_raw(hex_pair);

        if (((i + 1U) % AES_BLOCK_SIZE_BYTES) == 0U)
        {
            log_raw("\r\n");
        }
    }

    if ((len % AES_BLOCK_SIZE_BYTES) != 0U)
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
