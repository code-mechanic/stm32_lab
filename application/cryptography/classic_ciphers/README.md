# Classic Ciphers Application (STM32G474RE)

Exercises classical encryption and decryption between a host PC and the STM32G474RE over USART2 (ST-Link Virtual COM Port, `115200 8N1`).

## Supported Ciphers

| Cipher                    | CLI Name                              | Wire ID | Default Key                  |
| ------------------------- | ------------------------------------- | ------- | ---------------------------- |
| Caesar                    | `caesar`                              | `1`     | `3` (shift `0..25`)          |
| ROT13                     | `rot13`                               | `2`     | `13` (fixed)                 |
| Monoalphabetic            | `mono` (`monoalphabetic`)             | `3`     | `DFGHJKLOPQRUVWXYZABCETSMNI` |
| Polyalphabetic (Vigenere) | `poly` (`polyalphabetic`, `vigenere`) | `4`     | `KEY`                        |

## Frame Format (Little-Endian)

| Offset | Size | Field         | Description                                        |
| -----: | ---: | ------------- | -------------------------------------------------- |
|    `0` |  `4` | `magic`       | ASCII `"CRYP"` (`0x43 0x52 0x59 0x50`)             |
|    `4` |  `1` | `cipher_type` | Wire ID (`1..4`)                                   |
|    `5` |  `1` | `key_len`     | Valid bytes in `key[]`                             |
|    `6` |  `2` | `payload_len` | Encrypted payload length (`uint16` LE, max `1024`) |
|    `8` | `32` | `key`         | Cipher key bytes (zero-padded)                     |
|   `40` |  `N` | `payload`     | Encrypted payload bytes                            |

## Build & Flash

```bash
make build APP=cryptography/classic_ciphers
make stflash APP=cryptography/classic_ciphers   # or: make flash APP=cryptography/classic_ciphers
```

## Host Tools

1. **Generate an encrypted image (`Header + Ciphertext`):**

```bash
python3 application/cryptography/classic_ciphers/tools/image_gen.py \
    application/cryptography/classic_ciphers/tools/sample.txt --cipher caesar --key 3 -o out.bin
```

2. **Transmit the image over UART and view the MCU output:**

```bash
python3 application/cryptography/classic_ciphers/tools/uart_tx.py out.bin --port /dev/ttyACM0 --baud 115200
```

Use `--dry-run` with `uart_tx.py` to inspect the header and payload without hardware attached.
