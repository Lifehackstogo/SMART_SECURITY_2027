# SMART SECURITY 2027

**Lifehackstogo — ESP32 laser tripwire, dual ultrasonic detection and Wi-Fi control**

A compact DIY electronics demonstration using an ESP32 DevKit, a laser and light-dependent resistor (LDR), two HC-SR04 sensors, three status LEDs, an active buzzer with driver, and an SG90 servo. The ESP32 hosts a live smartphone dashboard without a separate router or cloud service.

> **Release note:** This complete sketch was reconstructed from the documented working demo, wiring diagram and recorded settings on 16 December 2026. Its state logic has been checked against the documented behavior; it is not the original byte-for-byte sketch. Verify the wiring and compile/upload it on your own ESP32 before using it. It is an educational prototype, not a certified alarm, access-control or safety system.

## Features

- Two ultrasonic sensors measure distance independently. An object closer than 20 cm to either sensor produces a WARNING.
- The LDR monitors the laser beam. A voltage below 1.50 V produces a latched ALARM while armed.
- Green, yellow and red LEDs indicate the state. The buzzer operates continuously during ALARM.
- SG90 servo changes from 0° to 90° during ALARM.
- Smartphone dashboard shows the live state, both distances, LDR voltage and alarm counter.
- ARM, DISARM and RESET are controlled through the local Wi-Fi dashboard.
- The alarm is counted once per latched event; RESET retains the count.

## Wiring diagram

![SMART LASER SECURITY 2027 wiring diagram](Wiring_Diagram.png)

The PNG is 3600 × 2500 pixels and can be opened or downloaded for a detailed view.

## Bill of materials

| Quantity | Component |
|---:|---|
| 1 | ESP32 DevKit (classic ESP32-WROOM-32) |
| 1 | FLS 18 L4 laser sender, operated at 12 V DC in the demo; verify model/laser class before use |
| 1 | LDR (photoresistor) |
| 2 | HC-SR04 ultrasonic modules (5 V) |
| 1 each | Green, yellow and red LED |
| 3 | 330 Ω LED series resistors |
| 3 | 10 kΩ resistors (one LDR pull-down, two ECHO series resistors) |
| 2 | 15 kΩ resistors (two ECHO pull-down resistors) |
| 1 | Active 5 V buzzer with suitable high-active 3.3 V-compatible driver |
| 1 | SG90 5 V servo motor |
| 1 each | Suitable regulated 12 V and 5 V DC supplies |
| — | Breadboard, jumpers, terminals and a fixed, enclosed optical path |

## GPIO assignments

All numbers are ESP32 **GPIO numbers**, not physical header pin numbers.

| Component | Signal | ESP32 GPIO |
|---|---|---:|
| LDR voltage divider | Analog input | 34 |
| HC-SR04 #1 (left) | TRIG | 16 |
| HC-SR04 #1 (left) | ECHO via divider | 35 |
| HC-SR04 #2 (right) | TRIG | 17 |
| HC-SR04 #2 (right) | ECHO via divider | 32 |
| Green LED | Output via 330 Ω | 26 |
| Yellow LED | Output via 330 Ω | 33 |
| Red LED | Output via 330 Ω | 25 |
| Buzzer driver | HIGH-active input | 27 |
| SG90 servo | PWM / signal (orange) | 13 |

### Power and level shifting

- Connect all DC grounds together. Keep the +12 V, +5 V and +3.3 V positive rails separate.
- Laser sender: brown to +12 V, blue to GND. Insulate unused white and black wires separately. Confirm the exact model and its wiring before applying power.
- LDR: connect one end to the ESP32's 3.3 V rail and the other end to GPIO34. Connect a 10 kΩ resistor from GPIO34 to GND. The laser only illuminates the LDR optically; the laser output is not wired to the ADC.
- Each HC-SR04 uses +5 V and GND. Connect TRIG directly to the assigned GPIO. Connect ECHO through a 10 kΩ series resistor; at the GPIO node connect a 15 kΩ resistor to GND. A nominal 5 V ECHO signal therefore becomes 5 × 15 / (10 + 15) = 3.0 V.
- Each LED uses its own 330 Ω series resistor from the assigned GPIO, with its cathode to GND.
- The buzzer needs a 5 V powered driver with a 3.3 V compatible, active-high logic input and common GND. Do not power an unknown buzzer directly from a GPIO. If using a discrete transistor driver, select it for the actual buzzer current and add flyback protection for an inductive load as required.
- SG90: orange signal to GPIO13, red to a suitably rated separate 5 V supply, brown to common GND. Ensure free mechanical movement and adequate current during startup and stall.
- ESP32: power via USB or the board's specified 5 V/VIN input. Check your board before using external 5 V and USB simultaneously; avoid backfeeding the USB port.
- Use only regulated low-voltage DC power. Never feed a 5 V ECHO signal or a 12 V sensor output directly into any ESP32 GPIO.

### Laser safety

Before powering the transmitter, verify its labeling, laser class and manufacturer instructions. Use the lowest suitable class and a physically enclosed beam path with a secure, non-reflective beam stop. Avoid reflections and never direct a laser toward people, animals, or eyes. If the class or safe operating conditions cannot be established, do not energize it. An LDR threshold is affected by ambient light and alignment.

## Firmware installation

1. Install Arduino IDE and the ESP32 boards package by Espressif Systems.
2. Install **ESP32Servo** via the Arduino Library Manager (choose a release compatible with the installed ESP32 board core).
3. Open `SMART_SECURITY_2027.ino` inside the `SMART_SECURITY_2027` folder.
4. Select **ESP32 Dev Module** (for a classic ESP32 DevKit) and the correct serial port.
5. Check every GPIO, all resistor dividers and power connections with the hardware unpowered. Verify the sensor voltages before connecting GPIOs and never exceed the allowed input range.
6. Compile the sketch. Upload only after confirming the hardware configuration and safely enclosing the laser beam.
7. Open Serial Monitor at 115200 baud. The dashboard address is printed when Wi-Fi starts.

## Smartphone connection

| Setting | Default demonstration value |
|---|---|
| Wi-Fi network (SSID) | `Lifehackstogo-Security` |
| Wi-Fi password | `Security2027` |
| Dashboard | `http://192.168.4.1/` |

On your phone, connect to the ESP32's Wi-Fi network and open the dashboard address in your browser. If the phone warns that the network has no internet access, stay connected to the local Wi-Fi network.

Change the public demo password in the sketch before deploying. The controls are accessible to devices on the ESP32 access point; there is no individual login, encrypted web interface or remote internet service.

## Operating states

| State | Condition | Green | Yellow | Red | Buzzer | Servo |
|---|---|---|---|---|---|---|
| DISARMED | DISARM pressed | Off | Off | Off | Off | 0° |
| SAFE | Armed, laser clear, no valid distance below 20 cm | On | Off | Off | Off | 0° |
| WARNING | Armed, laser clear, either valid distance below 20 cm | Off | On | Off | Off | 0° |
| ALARM | Armed, laser interrupted, or alarm latched | Off | Off | On | On | 90° |

ALARM has priority over WARNING. Restoring the laser beam alone does not clear an alarm. Press RESET after restoring the beam, or DISARM to silence and clear the alarm. RESET does not erase the alarm counter. It is stored in RAM and returns to zero when the ESP32 restarts. On startup the system is armed, matching the original demonstration.

## Calibration

The documented demo measurements were approximately **3.2 V with the laser reaching the LDR** and **0 V with the beam interrupted**. The chosen comparison threshold is **1500 mV (1.50 V)**. The left ultrasonic sensor had a safe reference around **23.5 cm**. The warning limit for both sensors is **20.0 cm**.

Calibrate these values on your own hardware:

- Observe the displayed laser voltage in the clear and interrupted states; also verify the actual divider voltage with a multimeter.
- Set `laserThreshold` between the two reliably measured levels. The ESP32 ADC can saturate and readings vary with hardware and ambient light.
- Set `warningDistance` below the normal clear-path distance but above the closest expected intrusion distance. Use a flat reflective target and observe both measurements.
- Sensors are triggered alternately every 70 ms (each approximately every 140 ms) to limit ultrasonic interference. A timed-out measurement is displayed as NO ECHO and does not trigger proximity WARNING. NO ECHO does not establish that the space is secure.
- Keep the 0° and 90° servo endpoints within the mechanism's mechanical travel. The sketch uses 50 Hz PWM and the original attach range of 500–2400 µs.

## Verification checklist

- [ ] SAFE: beam clear and both valid distances above the warning limit.
- [ ] WARNING: move a flat object closer than 20 cm to either ultrasonic sensor while the beam remains clear.
- [ ] ALARM: interrupt the enclosed beam; red LED, buzzer and 90° servo activate; count increases once.
- [ ] Restore the beam: alarm remains latched.
- [ ] RESET: alarm clears with the beam restored, without resetting the count.
- [ ] Try RESET while the beam is interrupted: alarm remains active.
- [ ] DISARM: all LEDs and buzzer turn off, servo returns to 0°.
- [ ] ARM with beam clear: system resumes monitoring. ARM with beam interrupted: alarm latches immediately.

This demonstration uses a polling loop with a bounded ultrasonic measurement timeout. It may miss very brief interruptions, lose power, lose optical alignment, or read invalid echoes. Do not depend on it for protection of people or property.

## Project files

- `SMART_SECURITY_2027.ino` — ESP32 firmware including the full HTML/CSS/JavaScript dashboard.
- `Wiring_Diagram.png` — high-resolution circuit and connection diagram.
- `README.md` — documentation and setup instructions.

## References

- [Espressif Arduino-ESP32 ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html)
- [Espressif Arduino-ESP32 Wi-Fi API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html)
- [ESP32 datasheet](https://documentation.espressif.com/ESP32_datasheet_en.pdf)
- [ESP32Servo library](https://github.com/madhephaestus/ESP32Servo)
- [Laser safety information (FDA)](https://www.fda.gov/radiation-emitting-products/laser-products-and-instruments/frequently-asked-questions-about-lasers)

**Lifehackstogo** — DIY electronics • ESP32 • smart sensors • automation.
