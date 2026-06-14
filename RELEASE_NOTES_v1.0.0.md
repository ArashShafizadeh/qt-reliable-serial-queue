# v1.0.0 – Initial Public Release

Initial public release of **Qt Reliable Serial Queue**, a reusable ACK-based serial command pipeline for Qt and C++ applications.

## Features

- FIFO serial command queue
- One command in flight at a time
- Command-ID-based ACK matching
- Configurable ACK timeout
- Configurable retry limit
- Clean failure handling and automatic queue continuation
- CRC16-protected generic command and ACK frames
- Real `QSerialPort` transport
- Mock transport with ACK delay and loss simulation
- Qt Widgets monitoring dashboard
- Queue table, live log, and statistics
- Text and hexadecimal payload input
- Burst command generator
- C++17 core independent of Qt
- Unit tests for queue progression, retries, failures, unmatched ACKs, and protocol validation

## Notes

- The protocol is generic and intended as a reference implementation.
- No private hardware protocol, packet IDs, production addresses, or company-specific logic are included.
- The mock transport allows the complete reliability flow to be demonstrated without a connected device.
