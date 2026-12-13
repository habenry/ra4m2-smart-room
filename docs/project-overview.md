# Project overview

## Goal

Build a small, local-first room controller that demonstrates a complete embedded chain: sensing, communication, decision-making, actuation and user feedback.

## Nodes

| Node | Board | Responsibilities |
|---|---|---|
| host | RA4M2 | OLED UI, scene logic, voice command handling, UART links |
| sensor | RA4M2 | AHT20 temperature/humidity, LDR, door switch, local status OLED |
| actuator | RA4M2 | fan PWM, light output, RTC date/time, state feedback |

## Control strategy

### Scenes

- **auto** — door opens: light on, base ventilation; door closes: light stays on briefly, then off
- **home** — light on, base ventilation plus temperature demand
- **night** — light off, fan limited to a quiet range
- **away** — light and fan off

### Fan target

The temperature target rises linearly between the start and full-speed thresholds. In auto with the door open, and in home mode, a base ventilation value is added. If the target is non-zero it is kept above a minimum run value so a small fan can start reliably. A short kick is applied when starting from zero, followed by a bounded ramp.

### Voice

An offline module sends single-byte commands over UART:

| Byte | Command |
|---|---|
| 0x08 | wake |
| 0x01 | light on |
| 0x02 | light off |
| 0x03 | fan +20% |
| 0x04 | fan -20% |
| 0x05 | fan on |
| 0x06 | fan off |
| 0x07 | standby |

Each command refreshes a 30-second manual override. The host shows a full-screen listening or action state.

## Safety

- door open beyond the timeout triggers the host buzzer
- temperature/humidity over-limit triggers the buzzer
- actuator turns outputs off after three seconds without a valid command
- frame parser rejects bad length/CRC frames

## Data

The host prints a CSV line over its debug UART once per second. The optional dashboard plots temperature/humidity, fan command/actual and door state, and stores a log.
