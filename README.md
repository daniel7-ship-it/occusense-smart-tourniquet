# OccuSense Smart Tourniquet

OccuSense is an Arduino Uno R3 prototype for sensor-controlled strap tension. It placed first in Mississippi State University's Spring 2026 Electrical Engineering Design Competition. Daniel Pridgen served as project manager and input/output subsystem lead.

[OccuSense portfolio case study](https://daniel-pridgen-engineering.danielpridgen7.chatgpt.site/work/occusense/)

## Firmware

[OccuSense.ino](OccuSense/OccuSense.ino) contains the Arduino Uno firmware for the OccuSense prototype. It reads the force sensor, handles button inputs, controls motor direction, and reports system status on the LCD. Project testing used simulation and bench fixtures.

| Input or event | Firmware response |
| --- | --- |
| Hold the green button for three seconds | Tighten toward ADC threshold 500. The LCD labels the target 120 mmHg. |
| Hold the orange button for three seconds | Tighten toward ADC threshold 1000. The LCD labels the target 170 mmHg. |
| The A0 reading reaches the selected threshold | Stop tightening and display **PRESSURE REACHED**. |
| Press the red button on D2 | Command three seconds of motor reversal, then stop the motor and display **RELEASED**. |
| Three minutes of inactivity | Turn off the indicator LEDs and LCD backlight and disable the motor driver. |

The mmHg values are prototype target labels. The sketch compares raw ADC counts and displays status messages. Compile with the Arduino AVR Boards package and the Wire, LiquidCrystal_I2C, and AceButton libraries.
