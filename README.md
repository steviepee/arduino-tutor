# arduino-tutor

A structured knowledge base and example library for learning C++ and Arduino,
targeting Controllino MAXI/MEGA and Raspberry Pi integration.

---

## Docs

| File | Contents |
|---|---|
| [docs/00-cpp-vs-javascript.md](docs/00-cpp-vs-javascript.md) | C++ mental map for JS developers — types, scope, pointers, gotchas |
| [docs/01-arduino-core-api.md](docs/01-arduino-core-api.md) | Core Arduino functions: I/O, timing, Serial, Wire, SPI, EEPROM |
| [docs/02-common-pitfalls.md](docs/02-common-pitfalls.md) | 12 mistakes that waste the most time, with fixes |
| [docs/03-patterns.md](docs/03-patterns.md) | Essential patterns: timers, FSM, debounce, ISR flag, serial parser, structs |
| [docs/04-controllino.md](docs/04-controllino.md) | Controllino MAXI/MEGA reference: pin naming, relays, analog I/O, RTC, RS485/Modbus |
| [docs/05-raspberry-pi-integration.md](docs/05-raspberry-pi-integration.md) | RPi ↔ Controllino: USB serial, UART, I2C, MQTT — with Python code |
| [docs/06-libraries.md](docs/06-libraries.md) | Key libraries: MQTT, JSON, Modbus, sensors, audio, motors |
| [docs/07-toolchain.md](docs/07-toolchain.md) | arduino-cli, sketch structure, .h/.cpp split, debugging, memory usage |

## Examples

| Sketch | What It Shows |
|---|---|
| [examples/01-basics/blink_no_delay.ino](examples/01-basics/blink_no_delay.ino) | Non-blocking blink — the first pattern to learn |
| [examples/02-timing/multi_timer.ino](examples/02-timing/multi_timer.ino) | Multiple independent timers running simultaneously |
| [examples/03-serial/serial_command_parser.ino](examples/03-serial/serial_command_parser.ino) | Receive text commands from RPi or terminal |
| [examples/04-interrupts/pir_interrupt.ino](examples/04-interrupts/pir_interrupt.ino) | PIR sensor via hardware interrupt + ISR flag pattern |
| [examples/05-i2c/i2c_scanner.ino](examples/05-i2c/i2c_scanner.ino) | Scan for all I2C devices on the bus |
| [examples/06-controllino/controllino_basic.ino](examples/06-controllino/controllino_basic.ino) | Controllino template: I/O, relay, analog read, RTC |
| [examples/07-patterns/haunted_room_fsm.ino](examples/07-patterns/haunted_room_fsm.ino) | Full haunted house room controller — state machine |

---

## Suggested Learning Order

1. Read [00-cpp-vs-javascript.md](docs/00-cpp-vs-javascript.md) — map your JS knowledge to C++
2. Read [01-arduino-core-api.md](docs/01-arduino-core-api.md) — know the core functions
3. Read [02-common-pitfalls.md](docs/02-common-pitfalls.md) — avoid the common time-wasters
4. Study + run [blink_no_delay.ino](examples/01-basics/blink_no_delay.ino) — internalize non-blocking timing
5. Read [03-patterns.md](docs/03-patterns.md) — the FSM and timer patterns are your main tools
6. Study [haunted_room_fsm.ino](examples/07-patterns/haunted_room_fsm.ino) — apply the FSM to real use
7. Read [04-controllino.md](docs/04-controllino.md) when you have hardware in hand
8. Read [05-raspberry-pi-integration.md](docs/05-raspberry-pi-integration.md) when connecting to the Pi

---

## Hardware Checklist

- [ ] Confirm Controllino model (MAXI or MEGA) — check label on board
- [ ] Confirm Raspberry Pi model — run `cat /proc/device-tree/model` on the Pi
- [ ] Note what sensors/actuators the haunted house system uses (PIR, relays, servos, audio boards, etc.)
