# Test report

## Build checks

- host project builds with FSP 6.6.0 and GCC 13.2.1
- sensor project builds with the same toolchain
- actuator project builds with the same toolchain
- final host binary: 104,492 bytes

## Functional checks

| Check | Expected result | Status |
|---|---|---|
| host boot | `ROLE=0`, self-test passes | passed |
| sensor boot | `ROLE=1`, AHT20 and ADC initialize | passed |
| actuator boot | `ROLE=2`, fan/light outputs default off | passed |
| link A | sensor frames arrive at host | passed |
| link B | actuator state arrives at host | passed |
| door open | light on, base fan target | passed |
| door closed | light stays briefly, then off | passed |
| temperature rise | fan target rises smoothly | passed |
| away scene | light and fan off | passed |
| door timeout | host buzzer alarm | passed |
| actuator watchdog | outputs off after command loss | passed |
| voice wake | full-screen listening state | passed |
| voice light/fan commands | host state changes within one control period | passed |

## Notes

- The final hardware uses the on-board 0.96-inch OLED; the 1.3-inch variant is not part of this release.
- The NTC path is retained in code for protocol compatibility but is not used by the final sensor node.
- The RTC has no battery backup; time must be set after a cold start.
