#!/usr/bin/env python3
"""Generate a framed Header + Ciphertext binary image from a plaintext .txt file.

Frame format (little-endian, 40-byte header followed by encrypted payload):
    Offset  Size  Field        Description
    ------  ----  -----------  -----------------------------------------------
    0       4     magic        ASCII "CRYP"
    4       1     cipher_type  1=Caesar, 2=ROT13, 3=Monoalphabetic, 4=Polyalphabetic
    5       1     key_len      Number of valid bytes in key[]
    6       2     payload_len  Encrypted payload length in bytes (uint16 LE)
    8       32    key          Cipher key bytes (zero-padded)
    40      N     payload      Encrypted payload bytes
"""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

MAGIC = b"CRYP"
HEADER_FORMAT = "<4sBBH32s"
HEADER_SIZE = struct.calcsize(HEADER_FORMAT)
MAX_KEY_LEN = 32
MAX_PAYLOAD_LEN = 1024
ALPHABET_LEN = 26

CIPHER_CAESAR = 1
CIPHER_ROT13 = 2
CIPHER_MONO = 3
CIPHER_POLY = 4

# Default keys matching the worked examples in es_cryptography.md
DEFAULT_CAESAR_SHIFT = 3
DEFAULT_ROT13_SHIFT = 13
DEFAULT_MONO_KEY = "DFGHJKLOPQRUVWXYZABCETSMNI"
DEFAULT_POLY_KEY = "KEY"

CIPHER_ALIASES: dict[str, int] = {
    "caesar": CIPHER_CAESAR,
    "rot13": CIPHER_ROT13,
    "mono": CIPHER_MONO,
    "monoalpha": CIPHER_MONO,
    "monoalphabetic": CIPHER_MONO,
    "poly": CIPHER_POLY,
    "polyalpha": CIPHER_POLY,
    "polyalphabetic": CIPHER_POLY,
    "vigenere": CIPHER_POLY,
}

CIPHER_NAMES: dict[int, str] = {
    CIPHER_CAESAR: "Caesar",
    CIPHER_ROT13: "ROT13",
    CIPHER_MONO: "Monoalphabetic",
    CIPHER_POLY: "Polyalphabetic (Vigenere)",
}


def _shift_char(ch: int, shift: int) -> int:
    k = shift % ALPHABET_LEN
    if 65 <= ch <= 90:  # 'A'..'Z'
        return 65 + ((ch - 65 + k) % ALPHABET_LEN)
    if 97 <= ch <= 122:  # 'a'..'z'
        return 97 + ((ch - 97 + k) % ALPHABET_LEN)
    return ch


def encrypt_caesar(data: bytes, shift: int) -> bytes:
    return bytes(_shift_char(b, shift) for b in data)


def encrypt_rot13(data: bytes) -> bytes:
    return encrypt_caesar(data, DEFAULT_ROT13_SHIFT)


def validate_mono_key(key: str) -> bytes:
    upper = key.upper()
    if len(upper) != ALPHABET_LEN:
        raise ValueError(
            f"Monoalphabetic key must be exactly {ALPHABET_LEN} letters (got {len(upper)})"
        )
    if not upper.isascii() or not upper.isalpha():
        raise ValueError("Monoalphabetic key must contain only ASCII letters A-Z")
    if len(set(upper)) != ALPHABET_LEN:
        raise ValueError("Monoalphabetic key must be a permutation of all 26 unique letters")
    return upper.encode("ascii")


def encrypt_mono(data: bytes, key_bytes: bytes) -> bytes:
    table = [b - 65 for b in key_bytes]
    out = bytearray(len(data))
    for i, b in enumerate(data):
        if 65 <= b <= 90:
            out[i] = 65 + table[b - 65]
        elif 97 <= b <= 122:
            out[i] = 97 + table[b - 97]
        else:
            out[i] = b
    return bytes(out)


def validate_poly_key(key: str) -> bytes:
    upper = key.upper()
    if not (1 <= len(upper) <= MAX_KEY_LEN):
        raise ValueError(
            f"Polyalphabetic key length must be 1..{MAX_KEY_LEN} (got {len(upper)})"
        )
    if not upper.isascii() or not upper.isalpha():
        raise ValueError("Polyalphabetic key must contain only ASCII letters A-Z")
    return upper.encode("ascii")


def encrypt_poly(data: bytes, key_bytes: bytes) -> bytes:
    shifts = [b - 65 for b in key_bytes]
    key_len = len(shifts)
    out = bytearray(len(data))
    ki = 0
    for i, b in enumerate(data):
        if (65 <= b <= 90) or (97 <= b <= 122):
            out[i] = _shift_char(b, shifts[ki % key_len])
            ki += 1
        else:
            out[i] = b
    return bytes(out)


def resolve_key(cipher_id: int, raw_key: str | None) -> bytes:
    if cipher_id == CIPHER_CAESAR:
        shift = DEFAULT_CAESAR_SHIFT if raw_key is None else int(raw_key)
        if not (0 <= shift < ALPHABET_LEN):
            raise ValueError(f"Caesar shift must be in 0..25 (got {shift})")
        return bytes([shift])

    if cipher_id == CIPHER_ROT13:
        if raw_key is not None and int(raw_key) != DEFAULT_ROT13_SHIFT:
            raise ValueError(f"ROT13 key must be {DEFAULT_ROT13_SHIFT} (got {raw_key})")
        return bytes([DEFAULT_ROT13_SHIFT])

    if cipher_id == CIPHER_MONO:
        return validate_mono_key(DEFAULT_MONO_KEY if raw_key is None else raw_key)

    if cipher_id == CIPHER_POLY:
        return validate_poly_key(DEFAULT_POLY_KEY if raw_key is None else raw_key)

    raise ValueError(f"Unsupported cipher id: {cipher_id}")


def encrypt_payload(cipher_id: int, key_bytes: bytes, plaintext: bytes) -> bytes:
    if cipher_id == CIPHER_CAESAR:
        return encrypt_caesar(plaintext, key_bytes[0])
    if cipher_id == CIPHER_ROT13:
        return encrypt_rot13(plaintext)
    if cipher_id == CIPHER_MONO:
        return encrypt_mono(plaintext, key_bytes)
    if cipher_id == CIPHER_POLY:
        return encrypt_poly(plaintext, key_bytes)
    raise ValueError(f"Unsupported cipher id: {cipher_id}")


def build_header(cipher_id: int, key_bytes: bytes, payload_len: int) -> bytes:
    if not (0 <= payload_len <= 0xFFFF):
        raise ValueError(f"Payload length out of uint16 range: {payload_len}")
    padded_key = key_bytes.ljust(MAX_KEY_LEN, b"\x00")
    return struct.pack(HEADER_FORMAT, MAGIC, cipher_id, len(key_bytes), payload_len, padded_key)


def format_key(cipher_id: int, key_bytes: bytes) -> str:
    if cipher_id in (CIPHER_CAESAR, CIPHER_ROT13):
        return str(key_bytes[0])
    return key_bytes.decode("ascii")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Encrypt a .txt file and pack [Header + Encrypted Payload] into a binary image."
    )
    parser.add_argument("input", type=Path, help="Input plaintext .txt file")
    parser.add_argument(
        "-c",
        "--cipher",
        required=True,
        choices=sorted(CIPHER_ALIASES.keys()),
        help="Cipher method to use",
    )
    parser.add_argument(
        "-k",
        "--key",
        default=None,
        help=(
            f"Optional cipher key. Defaults: caesar={DEFAULT_CAESAR_SHIFT}, "
            f"rot13={DEFAULT_ROT13_SHIFT}, mono={DEFAULT_MONO_KEY}, poly={DEFAULT_POLY_KEY}"
        ),
    )
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        default=None,
        help="Output binary image path (default: <input_stem>_<cipher>.bin)",
    )
    parser.add_argument(
        "--max-payload",
        type=int,
        default=MAX_PAYLOAD_LEN,
        help=f"Maximum allowed payload length in bytes (default: {MAX_PAYLOAD_LEN})",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    if not args.input.is_file():
        print(f"Error: input file not found: {args.input}", file=sys.stderr)
        return 1

    if args.input.suffix.lower() != ".txt":
        print(f"Warning: input file does not have a .txt extension: {args.input}", file=sys.stderr)

    plaintext = args.input.read_bytes()
    if len(plaintext) > args.max_payload:
        print(
            f"Error: input size ({len(plaintext)} bytes) exceeds max payload "
            f"({args.max_payload} bytes)",
            file=sys.stderr,
        )
        return 1

    cipher_id = CIPHER_ALIASES[args.cipher]
    try:
        key_bytes = resolve_key(cipher_id, args.key)
    except ValueError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    ciphertext = encrypt_payload(cipher_id, key_bytes, plaintext)
    header = build_header(cipher_id, key_bytes, len(ciphertext))
    image = header + ciphertext

    out_path = args.output
    if out_path is None:
        out_path = args.input.with_name(f"{args.input.stem}_{args.cipher}.bin")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(image)

    print(f"Cipher      : {CIPHER_NAMES[cipher_id]} (id={cipher_id})")
    print(f"Key         : {format_key(cipher_id, key_bytes)} (len={len(key_bytes)})")
    print(f"Header size : {HEADER_SIZE} bytes (magic={MAGIC.decode('ascii')})")
    print(f"Payload size: {len(ciphertext)} bytes")
    print(f"Total image : {len(image)} bytes -> {out_path}")
    print(f"Plaintext   : {plaintext.decode('utf-8', errors='replace')!r}")
    print(f"Ciphertext  : {ciphertext.decode('utf-8', errors='replace')!r}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
