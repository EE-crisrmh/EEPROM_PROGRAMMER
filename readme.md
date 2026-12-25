# at28c256 eeprom programmer (macos-friendly)

a standalone eeprom programmer for fast rom iteration on a 6502 computer, without relying on windows-only tools.
it uses an **arduino nano** and **2x 74hc164 shift registers** to drive the eeprom address bus, write bytes in parallel, and read them back to verify.

<img width="841" height="505" alt="Screenshot 2026-12-25 at 7 55 59 AM" src="https://github.com/user-attachments/assets/b2ce81d7-2b45-4081-a07b-50f0fe2d5771" />

<img width="718" height="369" alt="Screenshot 2026-12-25 at 8 02 40 AM" src="https://github.com/user-attachments/assets/1a1c5a75-09f9-4226-8959-fc3429eed5fc" />


## status

| stage | state |
| --- | --- |
| nano firmware and serial commands | working |
| reading from the eeprom on breadboard | working |
| address lines on breadboard | being re-checked |
| writing + verify on breadboard | not passing yet, waiting on a replacement eeprom (current chip has a broken D3 leg and a suspect /we pin) |
| schematic | in progress |
| pcb layout | in progress |
| macos host tool | planned |
| enclosure | planned |

what each breadboard prototype proved is in [prototyping](prototyping/readme.md).

## why this exists

i purchased a tl48 programmer but the workflow was not reliable on my mac. rather than depend on windows software, i am building a dedicated programmer that:

- works over standard usb serial
- supports full-chip programming + verify
- fits the actual needs of a 6502 rom development loop

## how it works

- the **arduino nano** handles all control and timing, and talks to the computer over usb.
- the **shift registers** turn 2 nano pins into the 15 address lines the eeprom needs.
- the **data bus** (8 lines) connects directly to the nano for writes and reads.
- the **control signals** (/we, /oe, /ce) decide who drives the data bus and when a byte is written.

## testing the breadboard

upload `software/firmware/eeprom_programmer/eeprom_programmer.ino`, then open the serial monitor at 115200 baud with the line ending set to newline.

| command | what it does |
| --- | --- |
| `B` | bus test, checks that the eeprom is driving the data wires |
| `H` | hold read mode, for measuring pins with a multimeter |
| `A` | address line test, overwrites 16 bytes |
| `T` | write and verify the full chip, overwrites everything |
| `R AAAA` | read one byte (hex) |
| `W AAAA DD` | write one byte (hex) |

## repo layout

| folder | what is in it |
| --- | --- |
| `docs/` | finished project documentation |
| `prototyping/` | breadboard-era notes, test code, schematics and photos |
| `hardware/` | pcb files: `kicad`, `gerbers`, `bom`, `assembly`, `docs`, `images` |
| `software/` | `firmware` for the nano, `host` for the mac tool, `tests` |
| `mechanical/` | enclosure: `cad`, `print`, `docs`, `images` |
| `future_plans/` | roadmap, serial protocol draft and software tasks |

the schematics in `prototyping/` are kept as history and have known wiring errors. do not build from them.

## host tool (planned)

the goal is a small cli tool that feels like this:

```bash
eeprom flash firmware.bin
eeprom verify firmware.bin
eeprom read dump.bin
eeprom info
```

want to help build it? start with [software_tasks.md](future_plans/software_tasks.md).
