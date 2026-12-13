# Wiring

All links use 115200 baud, 8N1. Connect GND between every pair.

## Link A — host ↔ sensor node

| Host | Sensor node | Signal |
|---|---|---|
| P207 (U2-17) | P206 (U2-16) | host TX → sensor RX |
| P206 (U2-16) | P207 (U2-17) | host RX ← sensor TX |
| GND | GND | common ground |

## Link B — host ↔ actuator node

| Host | Actuator node | Signal |
|---|---|---|
| P101 (U1-11) | P100 (U1-10) | host TX → actuator RX |
| P100 (U1-10) | P101 (U1-11) | host RX ← actuator TX |
| GND | GND | common ground |

## Voice module — host

| Voice module | Host |
|---|---|
| B0 / UART1_TX | P301 (U1-18) |
| B1 / UART1_RX | P302 (U1-19), optional |
| GND | GND |
| VCC | 5 V |
| SPK+ / SPK− | 8 Ω 1 W speaker |

The voice module uses 5 V supply and 3.3 V UART levels. Flash the module through its own B6/B7 pads, not through these pins.

## Sensor node

| Device | Pin | Note |
|---|---|---|
| AHT20 SDA | P302 (U1-19) | software I2C |
| AHT20 SCL | P301 (U1-18) | software I2C |
| LDR divider | P015 (U1-13) | ADC AN013 |
| door switch | P002 (U1-4) | internal pull-up, switch to GND |
| OLED | on-board socket | P407/P408 |

## Actuator node

| Device | Pin | Note |
|---|---|---|
| fan PWM | P111 (U2-2) | GPT3, D4184 input |
| light | P409 (U2-3) | high-level light module |
| OLED | on-board socket | P407/P408 |

## Power

Use a 5 V supply with enough current for three boards, the fan and the light. A shared 5 V/2 A or 5 V/3 A source is sufficient; connect all grounds together.
