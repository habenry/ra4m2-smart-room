# BOM

The machine-readable list is `hardware/bom.csv`. Prices are intentionally omitted.

| Category | Item | Model / specification | Qty | Note |
|---|---|---|---|---|
| controller | RA4M2 board | RA4M2_MINI-V1.2 | 3 | host / sensor / actuator |
| sensor | temperature & humidity | AHT20, I2C, 3.3 V | 2 | one spare |
| sensor | LDR | GL5528 | 4 | one spare |
| sensor | resistor | 10 kΩ, 1 %, 1/4 W | 20 | LDR divider and spares |
| sensor | door switch | MC-38, wired normally-open | 2 | one spare |
| actuator | fan | 5 V, 4010, 2-wire, 0.086 A | 2 | one spare |
| actuator | MOS module | D4184, low-level trigger | 2 | fan and light |
| actuator | light | 5 V COB, 1 W, 150 mA | 2 | one spare |
| actuator | buzzer | active, 3.3–5 V, low-level trigger | 2 | door / alarm |
| display | OLED | 0.96 inch, SSD1306, 128×64, I2C | 3 | on-board |
| voice | voice module | SU-03T, offline UART | 1 | local commands |
| voice | speaker | 8 Ω, 1 W | 1 | voice prompt |
| power | USB-C cable | 1 m, data-capable | 3 | power and debug |
| power | USB charger | 5 V, 2 A or 5 V, 3 A multi-port | 1 | shared supply |
| wiring | breadboard | MB-102, 400 points | 4 | prototyping |
| wiring | jumper wires | female-female / male-female | 5 packs | modules and boards |
| passive | capacitor | 100 µF/16 V + 0.1 µF/50 V | 1 set | fan filtering |
| passive | diode | 1N4148 | 5 | optional flyback |
| structure | enclosure | cardboard or foam board, 40×30×30 cm | 1 | room model |
| structure | hinge / magnet / tape | small hinge, magnets, zip ties, tape | 1 set | assembly |
| tool | multimeter | DT9205A or equivalent | 1 | shared |
| tool | logic analyzer | 24 MHz, 8-channel USB | 1 | optional |
| debugger | SWD probe | J-Link or DAP-Link | 1 | borrow or buy |
