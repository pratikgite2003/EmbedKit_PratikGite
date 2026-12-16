# EmbedKit_PratikGite

## UART Frame Parser

**Author:** Pratik Gite  
**Language:** C (C99)  
**Compiler:** GCC

## 1. Project Overview

This project implements a UART byte-stream frame parser in C.

The parser receives UART data byte by byte, identifies valid frames using a finite state machine, verifies the checksum, and handles incomplete frames using a configurable inter-byte timeout.

## 2. UART Frame Format

The frame format is:

| Field | Description |
|---|---|
| SOF | Start of frame (`0xAA`) |
| CMD | Command byte |
| LEN | Payload length (maximum 16 bytes) |
| PAYLOAD | Data bytes |
| CHECKSUM | XOR of CMD, LEN, and all payload bytes |

**Checksum formula:**

`CHECKSUM = CMD ^ LEN ^ PAYLOAD[0] ^ ... ^ PAYLOAD[n-1]`

The SOF byte is excluded from checksum calculation.

## 3. Features

- Byte-by-byte UART frame parsing.
- Finite state machine implementation.
- Maximum payload size of 16 bytes.
- XOR-based checksum validation.
- Configurable inter-byte timeout.
- Timeout recovery and reprocessing of the current byte.
- Support for consecutive UART frames.
- Timeout can be disabled by setting it to zero.

## 4. Source Files

| File | Description |
|---|---|
| `uart_parser.c` | Contains parser state management, initialization, reset, checksum calculation, byte feeding, buffer processing, and test cases. |

## 5. Build Instructions

### Windows (PowerShell)

Compile:

```bash
gcc -Wall -std=c99 uart_parser.c -o uart_parser.exe
```

Run:

```powershell
.\uart_parser.exe
```

### Linux

Compile:

```bash
gcc -Wall -std=c99 uart_parser.c -o uart_parser
```

Run:

```bash
./uart_parser
```

## 6. Test Cases

The implementation includes tests for:

1. Clean valid UART frame.
2. Timeout during an incomplete frame and recovery.
3. Two valid frames received back-to-back.
4. Timeout disabled.

## 7. Repository Structure

```text
EmbedKit_PratikGite/
|
|-- uart_parser.c
|-- README.md
```

## 8. Author

**Pratik Gite**  
Embedded C / Firmware Development
