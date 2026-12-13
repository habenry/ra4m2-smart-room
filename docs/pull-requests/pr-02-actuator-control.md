# pr-02 actuator-control

## Summary

- add fan PWM control on the actuator node
- adapt the D4184 module, which is active-low on the tested batch
- add a high-level light output
- add a three-second command watchdog
- report actual fan/light state back to the host

## Notes

- The fan output is inverted in software because the module pulls the input low to turn on.
- The light output is not inverted.
