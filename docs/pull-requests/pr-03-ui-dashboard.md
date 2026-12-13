# pr-03 ui-dashboard

## Summary

- add the four-page host dashboard
- add inverse title bars and page counters
- add the 0.96-inch SSD1306 layout
- add local status pages for the sensor and actuator nodes

## Notes

- The display refresh is split into one page per loop so the I2C transfer does not block link handling.
- The host keeps the existing scene logic and alarm behavior.
