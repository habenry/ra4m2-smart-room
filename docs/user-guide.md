# User guide

## 1. Flash the three boards

Use an SWD probe and the files under `firmware/`:

```text
firmware/host/host-v1.0-final.srec
firmware/env/env-v1.2.srec
firmware/act/act-v1.2.srec
```

After flashing, set the boot jumper back to RUN and press reset. The host should print a `ROLE=0` banner and the self-test result on its debug UART.

## 2. Connect the links

Follow `docs/wiring.md`. Keep the sensor and actuator grounds connected to the host ground.

## 3. Configure the voice module

Use the vendor tool for the offline module:

- UART1, 115200, 8N1
- wake word: `小新小新`
- wake output: `08`
- command bytes: `01` light on, `02` light off, `03` fan +20 %, `04` fan −20 %, `05` fan on, `06` fan off, `07` standby
- output format: raw hex byte, not the ASCII characters `0` and `1`

The display shows a full-screen listening state after wake, then a full-screen action label for a short time.

## 4. Normal operation

- Short press the host key: next page
- Long press: next scene
- Open the door: light and base ventilation
- Temperature rises: fan target rises smoothly
- Door open too long: buzzer alarm
- Away scene: outputs off

## 5. Optional PC dashboard

```text
cd tools/dashboard
python -m pip install -r requirements.txt
python dashboard.py -p COM6
```

Close any serial terminal that already owns the host COM port. The dashboard only reads the host CSV stream; it does not send commands.

## 6. Troubleshooting

| Symptom | Check |
|---|---|
| no host banner | debug UART, 115200, correct COM port |
| `LINK A/B --` | TX/RX crossover, GND, baud rate |
| temperature/humidity `--` | AHT20 power and I2C pins |
| no light | P409 output and light module polarity |
| fan always full/off | D4184 active-low output |
| voice ignored | wake byte 08, UART1 115200, B0/B1 wiring |
| time resets | RTC has no battery; set time after power-up |
