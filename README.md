# ra4m2-smart-room

A distributed smart-room controller built around three RA4M2 boards and an offline voice module.

## Overview

The system separates sensing, decision-making and actuation:

- **host** 鈥?0.96-inch OLED, scene logic, voice commands, link management
- **sensor node** 鈥?AHT20 temperature/humidity, LDR illuminance, door switch
- **actuator node** 鈥?fan PWM, light output, local RTC display

The three boards use point-to-point UART links. The final product is fully local and does not depend on a cloud service.

## Features

- four scenes: auto, home, night, away
- door-triggered lighting and ventilation
- temperature-proportional fan control with minimum-run and soft-start
- local voice commands for light, fan and standby
- full-screen listening / action feedback on the host OLED
- door-open timeout alarm and actuator watchdog
- PC dashboard for live CSV plots

## Repository layout

```text
firmware/        prebuilt .srec files for the three boards
src/             e2 studio / FSP projects
hardware/        BOM, wiring diagrams and product photos
docs/            project notes, test notes and PR records
tools/dashboard/ PC serial dashboard
```

## Quick start

1. Review `docs/wiring.md`.
2. Flash `firmware/host/host-v1.0-final.srec` to the host board.
3. Flash `firmware/env/env-v1.2.srec` to the sensor node.
4. Flash `firmware/act/act-v1.2.srec` to the actuator node.
5. Follow `docs/user-guide.md` for the voice module and dashboard.

## Branches

- `main` 鈥?integration baseline
- `feature/env-sensing`
- `feature/actuator-control`
- `feature/ui-dashboard`
- `feature/voice-assistant`
- `release/*` 鈥?historical checkpoints

## License

This repository is provided for demonstration and evaluation use. Third-party libraries retain their original licenses.

