# EmbedKit_PratikGite

## UART Frame Parser

**Author:** Pratik Gite  
**Language:** C (C99)  
**Compiler:** GCC

## 1. Project Overview

This project implements a UART byte-stream frame parser in C as part of the Embedded C Utility Library assignment from Embed Square Solutions Pvt. Ltd.

The parser receives UART data byte by byte, identifies valid frames using a finite state machine, verifies the checksum, and handles incomplete frames using a configurable inter-byte timeout.

The implementation uses standard C libraries and does not require embedded hardware, an RTOS, or external dependencies.

## 2. UART Frame Format

The UART frame format is:

| Field | Description |
|---|---|
| SOF | Start of frame (`0xAA`) |
| CMD | Command or message type identifier |
| LEN | Payload length (0 to 16 bytes) |
| PAYLOAD | Data bytes |
| CHECKSUM | XOR of CMD, LEN, and every payload byte |

**Checksum formula:**

```text
CHECKSUM = CMD ^ LEN ^ PAYLOAD[0] ^ ... ^ PAYLOAD[n-1]
```

The SOF byte is excluded from checksum calculation.

### Checksum Verification Note

For the example frame:

```text
CMD     = 0x01
LEN     = 0x03
PAYLOAD = 0x10 0x20 0x30
```

The XOR calculation is:

```text
0x01 ^ 0x03 ^ 0x10 ^ 0x20 ^ 0x30 = 0x02
```

Therefore, the checksum according to the specified XOR algorithm is **0x02**.

**Specification clarification:** The worked example in the assignment document mentions `0x22` for these same values. However, the stated XOR operation evaluates to `0x02`. This implementation follows the specified XOR algorithm and uses `0x02` as the checksum.

## 3. Features

- Byte-by-byte UART frame parsing.
- Finite state machine implementation.
- Maximum payload size of 16 bytes.
- XOR-based checksum calculation and validation.
- Configurable inter-byte timeout in milliseconds.
- Timeout checking before processing each incoming byte.
- Automatic parser reset after timeout.
- Reprocessing of the current byte after timeout recovery.
- Support for consecutive UART frames.
- Timeout checking can be disabled by setting the timeout to zero.
- Invalid payload length detection.

## 4. Source Files

| File | Description |
|---|---|
| `uart_parser.c` | Implements the UART frame parser using a finite state machine, XOR checksum validation, configurable timeout handling, recovery, and test cases. |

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

The `main()` function demonstrates the following four test cases:

### Test 1 – Clean Valid Frame

- Receives a complete valid UART frame.
- Verifies the XOR checksum.
- Expected result: Valid frame received successfully.

### Test 2 – Timeout and Recovery

- Starts receiving a frame but encounters an inter-byte gap greater than the configured timeout.
- Parser resets when the next byte arrives.
- The current byte is reprocessed as a possible start-of-frame marker.
- Expected result: Timeout detected and the subsequent valid frame received successfully.

### Test 3 – Back-to-Back Frames

- Receives two valid UART frames consecutively.
- Verifies both frames independently.
- Expected result: Both frames received successfully.

### Test 4 – Timeout Disabled

- Uses the same byte stream and timestamps as Test 2.
- Initializes the parser with a timeout value of zero.
- Expected result: No timeout occurs. The incoming bytes continue to be processed as part of the same frame, eventually resulting in a checksum error.

## 7. Repository Structure

```text
EmbedKit_PratikGite/
|
|-- uart_parser.c
|-- README.md
```

## 8. Dependencies

- GCC compiler
- C99-compatible compiler
- Standard C libraries:
  - `<stdio.h>`
  - `<stdint.h>`
  - `<string.h>`

No external libraries or embedded hardware are required.

## 9. Author

**Pratik Gite**  
Embedded C / Firmware Development
