# Qt Reliable Serial Queue

A reusable Qt and C++ component for sending serial commands one at a time, waiting for matching acknowledgements, retrying after timeouts, and failing cleanly after a configurable retry limit.

It is designed for embedded devices, laboratory instruments, FPGA controllers, industrial serial links, and other applications where commands must be delivered reliably over an asynchronous byte stream.

> This repository uses a generic public demonstration protocol. It contains no private hardware command map, production packet IDs, device addresses, or company-specific logic.

## Highlights

- FIFO command queue
- Exactly one in-flight command at a time
- ACK matching by 32-bit command ID
- Configurable ACK timeout per command
- Configurable retry limit
- Retry and failure events
- Strict handling of unmatched or delayed ACKs
- CRC16-CCITT protected command and ACK frames
- Incremental receive-buffer parsing
- Real `QSerialPort` transport
- Built-in mock device for testing without hardware
- Configurable mock ACK delay and packet loss
- Qt Widgets dashboard with command table, statistics, and live protocol log
- Dependency-free C++17 queue and protocol core
- Core unit tests
- Qt 5 and Qt 6 support

## Why this pattern matters

Writing directly to a serial port is easy. Reliable command delivery is harder:

1. A command may be written successfully but never processed by the device.
2. An ACK may arrive late, be duplicated, or belong to a different command.
3. Retrying forever can freeze a production workflow.
4. Sending multiple commands simultaneously can make responses ambiguous.

This project solves those problems with a small state machine:

```text
Queued → Sent → Waiting for ACK
                    │
                    ├─ matching ACK → Completed → send next
                    └─ timeout → Retry → timeout → Failed → send next
```

## Demo modes

### Mock device

Runs without serial hardware. It can:

- delay acknowledgements
- drop every Nth acknowledgement
- demonstrate timeout and retry behavior
- verify queue progression and failure recovery

### Real serial port

Select a COM/TTY device and baud rate, then use the same reliable queue with `QSerialPort`.

## Generic wire format

### Command frame

```text
0xAA | version | command_id:u32 | payload_length:u16 | payload | crc16:u16
```

### ACK frame

```text
0x55 | version | command_id:u32 | status:u8 | crc16:u16
```

All integer fields are little-endian. The format is intentionally generic and easy to replace with another public or private protocol.

## Build

### Qt application

```bash
cmake -S . -B build
cmake --build build --config Release
```

Required Qt modules:

- Core
- Widgets
- SerialPort

### Core tests without Qt

```bash
cmake -S . -B build-core -DQRSQ_BUILD_QT_DEMO=OFF
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
```

## Use cases

- FPGA control software
- Embedded-device configuration
- Laboratory instruments
- Motor and actuator controllers
- Industrial serial protocols
- Firmware update command pipelines
- Telemetry and data-acquisition control channels

## Screenshot

![Qt Reliable Serial Queue dashboard](docs/screenshots/main-window-preview.png)

> The image is an illustrative preview based on the included Qt layout. Replace it with a real screenshot after building the application.

## License

MIT
