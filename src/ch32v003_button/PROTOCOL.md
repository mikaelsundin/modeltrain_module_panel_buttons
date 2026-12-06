# LED/Button Bus Protocol

## Overview

A lightweight protocol for controlling LED outputs and events.

### Features

- Variable-length packets
- Start-of-packet detection using bit 7
- CRC-7 packet protection
- Command and event packet types
- Supports up to 64 command/event identifiers

---

# Packet Format
All packets begin with a header byte where bit 7 is always set.

```
Bit:  7 6 5 4 3 2 1 0
      1 C A A A A A A
```

| Field   | Bits | Description                 |
|---------|------|-----------------------------|
| Start   | 7    | Packet start, always 1      |
| C       | 6    | Packet type cmd(0)/event(1) |
| AAAAAA  | 5..0 | Command ID or Event ID      |


All packets are terminated with a CRC-7 byte.

---

# Command Packets

Format:

```
[HDR] [LEN] [DATA0] ... [DATAn] [CRC7]
```

| Field   | Description             |
|---------|-------------------------|
| HDR     | Header byte             |
| LEN     | Number of data bytes    |
| DATA    | Command payload         |
| CRC7    | CRC-7 of entire packet  |

---

## Command IDs

### 0x00 - Write LEDs

Updates LED states for one or more boards.

Request:

```
[HDR=0x80] [LEN] [LED0] [LED1] ... [CRC7]
```

Payload:

| Byte  | Description       |
|-------|-------------------|
| LED0  | Board 0 LED state |
| LED1  | Board 1 LED state |
| ...   | Additional boards |

---

### 0x01 - Set Brightness

Sets global LED brightness.

Request:

```
[HDR=0x81] [LEN=1] [brightness] [CRC7]
```

Payload:

| Value  | Description |
|--------|-------------|
| 0..127 | Brightness  |

---

# Event Packets
Generated when a board state changed.

Format:

```
[HDR] [BOARD_ID] [CRC7]
```

| Field     | Description   |
|-----------|---------------|
| HDR       | Event header  |
| BOARD_ID  | 7bit board-id |
| CRC7      | CRC-7         |

---

# Events

##System-EVENTS (0x00..0x0F)
EVENT_SYS_STARTUP = 0x00,

##Button 0 (0x10..0x1F)
EVENT_BUTTON0_DOWN         = 0x10,
EVENT_BUTTON0_UP           = 0x11,
EVENT_BUTTON0_LONG_PRESS   = 0x12,
EVENT_BUTTON0_DOUBLE_CLICK = 0x13,

##Button 1 (0x20..0x2F)
EVENT_BUTTON1_DOWN         = 0x20,
EVENT_BUTTON1_UP           = 0x21,
EVENT_BUTTON1_LONG_PRESS   = 0x22,
EVENT_BUTTON1_DOUBLE_CLICK = 0x23,

