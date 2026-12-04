# Embed Kit – Embedded C Utility Library

**Name:** Ruqaiyya Ansari

## Modules

- `uart_parser.c` - UART frame parser using a state machine, with inter-byte timeout.

## UART Frame Parser

Implementation of the UART Frame Parser assignment using C.

The program processes incoming bytes using a state machine, verifies frame checksums and handles inter-byte timeouts. It also demonstrates frame recovery and back-to-back frame reception through test cases.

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


- Test 1 checksum is 0x02, not 0x22 as given in the problem statement (0x01 ^ 0x03 ^ 0x10 ^ 0x20 ^ 0x30 = 0x02).
- Test 2 in the problem statement lists 10 timestamps for 9 bytes, so 9 timestamps are used.
- If LEN is greater than 16, the parser resets and returns -1, as no separate error code is defined.
