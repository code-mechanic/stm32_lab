# AES-CBC Application (STM32G474RE)

Verifies AES-128-CBC encryption and decryption using STMicroelectronics' STCryptoLib (`third_party/stm32_mw_stcryptolib`) against the official test vectors in NIST Special Publication 800-38A, Appendix **F.2.1 (`CBC-AES128.Encrypt`)** and **F.2.2 (`CBC-AES128.Decrypt`)**.

The reference specification is included in this folder: [nistspecialpublication800-38a.pdf](nistspecialpublication800-38a.pdf).

## Test Vector (F.2.1)

- **Key (128-bit):** `2b7e151628aed2a6abf7158809cf4f3c`
- **IV (128-bit):** `000102030405060708090a0b0c0d0e0f`
- **Plaintext (64 bytes, 4 blocks):**
  - Block #1: `6bc1bee22e409f96e93d7e117393172a`
  - Block #2: `ae2d8a571e03ac9c9eb76fac45af8e51`
  - Block #3: `30c81c46a35ce411e5fbc1191a0a52ef`
  - Block #4: `f69f2445df4f9b17ad2b417be66c3710`
- **Expected Ciphertext (64 bytes, 4 blocks):**
  - Block #1: `7649abac8119b246cee98e9b12e9197d`
  - Block #2: `5086cb9b507219ee95db113a917678b2`
  - Block #3: `73bed6b8e3c1743b7116e69e22229516`
  - Block #4: `3ff1caa1681fac09120eca307586e1a7`

## Build & Flash

```bash
make build APP=cryptography/aes-cbc
make stflash APP=cryptography/aes-cbc   # or: make flash APP=cryptography/aes-cbc
```

Output is printed over USART2 (ST-Link Virtual COM Port, `115200 8N1`). On success, LD2 (PA5) stays solidly lit; on failure, LD2 blinks rapidly.
