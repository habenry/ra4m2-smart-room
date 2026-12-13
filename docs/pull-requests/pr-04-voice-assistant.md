# pr-04 voice-assistant

## Summary

- add the offline voice module on the host UART
- add single-byte command parsing and a short repeat filter
- add a 30-second manual override for light and fan
- add full-screen listening and action pages
- add the door-open timeout alarm and final product documentation

## Notes

- The wake event uses byte `0x08`; command bytes are `0x01` through `0x07`.
- Voice commands override scene control only for a limited time, then the normal scene logic resumes.
- The module configuration is stored on the module, not in the host firmware.
