# Embed Kit – Embedded C Utility Library

**Name:** Ruqaiyya Ansari

## UART Frame Parser

This project implements a UART frame parser using C. The parser receives data one byte at a time and uses a state machine to identify and process complete frames.

It also checks the received checksum and handles inter-byte timeouts to recover from incomplete frames.

## Protocol Format

| Field | Description |
|---|---|
| SOF | Start of frame (0xAA) |
| CMD | Command identifier |
| LEN | Payload length (0–16 bytes) |
| PAYLOAD | Data bytes |
| CHECKSUM | XOR of CMD, LEN and payload bytes |

## Features

- Byte-by-byte frame parsing
- State machine implementation
- XOR checksum verification
- Configurable inter-byte timeout
- Recovery after timeout
- Support for payload lengths from 0 to 16 bytes

## Development Environment

- Operating System: Windows
- Editor: Visual Studio Code
- Language: C (C99)
- Compiler: GCC

## Build

```bash
gcc -Wall -std=c99 uart_parser.c -o uart_parser
```

## Run

```bash
.\uart_parser.exe
```

## Test Cases

1. Clean valid frame
2. Timeout handling and recovery
3. Two valid frames back-to-back
4. Timeout disabled
