# pr-01 env-sensing

## Summary

- add AHT20 temperature/humidity sensing
- add LDR illuminance input
- add door sensor with debounce
- keep the wire protocol compatible with the base firmware

## Notes

- NTC is removed from the final hardware; the NTC fields stay in the frame for compatibility but are marked invalid.
- ADC initialization follows the FSP `open -> scan-cfg -> scan-start` sequence.
