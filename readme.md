# at28c256 eeprom programmer

![license: mit](https://img.shields.io/badge/license-mit-blue)
![kicad 9](https://img.shields.io/badge/kicad-9-314cb0)
![board: 2 layer](https://img.shields.io/badge/board-2%20layer-2e7d32)
![status: in development](https://img.shields.io/badge/status-in%20development-orange)

a usb programmer for the at28c256 parallel eeprom, built to load roms for a 6502 computer from a mac. an **arduino nano** and **two 74hc164 shift registers** drive the full 15-bit address bus using only 2 nano pins.

<img width="841" alt="3d render of the pcb" src="https://github.com/user-attachments/assets/b2ce81d7-2b45-4081-a07b-50f0fe2d5771" />

## status

| stage | state |
| --- | --- |
| nano firmware and serial commands | working |
| reading from the eeprom (breadboard) | working |
| address lines (breadboard) | being re-checked |
| write + verify (breadboard) | not passing yet, waiting on a replacement eeprom |
| schematic | done, 0 erc errors |
| pcb layout | done, 0 drc errors, gerbers exported |
| pcb assembly and bring-up | next |
| mac command-line tool | planned |
| enclosure | planned |

the current eeprom has a broken D3 leg and a bad connection at /we, so writes still need to be proven with a new chip. the full story is in [prototyping](prototyping/readme.md).

## how it works

```mermaid
flowchart LR
    mac[mac] <-->|usb serial| nano[arduino nano]
    nano -->|data + clock, 2 pins| sr1[74hc164 #1]
    sr1 -->|Q7 chains into| sr2[74hc164 #2]
    sr1 -->|A0-A7| rom[at28c256 eeprom]
    sr2 -->|A8-A14| rom
    nano <-->|D0-D7| rom
    nano -->|/ce /oe /we| rom
```

**writing a byte**

1. the nano shifts out 16 bits, most significant bit first. /we stays high, so the eeprom ignores the address lines while they change.
2. /ce goes low to select the chip, and /oe stays high so the eeprom does not drive the data bus.
3. the nano puts the byte on the data bus.
4. /we pulses low: the address is captured on the falling edge and the data on the rising edge.
5. the nano waits 10 ms for the eeprom to finish the write.

**reading a byte**

the nano shifts out the address, lets go of the data bus, then pulls /ce and /oe low and reads the 8 data lines.

only one side drives the data bus at a time. the first prototype got this wrong (/oe was tied to ground), which caused bus contention.

## hardware

<img width="718" alt="pcb layout in kicad" src="https://github.com/user-attachments/assets/1a1c5a75-09f9-4226-8959-fc3429eed5fc" />

2 layers, about 145 x 71 mm, all through-hole so it can be soldered by hand.

| ref | part | qty |
| --- | --- | --- |
| A1 | arduino nano (atmega328p) | 1 |
| U1, U3 | 74hc164 shift register, dip-14 | 2 |
| U2 | at28c256 eeprom in a 28-pin wide socket | 1 |
| R1-R5 | 10k resistor | 5 |
| C1-C4 | 0.1 uF ceramic capacitor | 4 |
| C5 | 10 uF capacitor | 1 |

**design choices**

- **shift registers:** the eeprom needs 15 address, 8 data and 3 control lines, which is more pins than the nano has. shifting the address costs speed but brings that down to 2 pins.
- **pull-ups on /ce, /oe and /we:** the nano's pins float during a reset. the 10k resistors hold these lines high so a reset cannot cause a stray write.
- **ground plane:** the bottom layer is mostly ground, stitched to the top with vias, so signals have a short return path.
- **no length matching:** the address traces differ by about 0.5 ns, while the firmware waits 2 us before pulsing /we.
- **test points:** /ce, /oe, /we, 5V and gnd are broken out as large pads, because debugging the breadboard came down to measuring exactly those lines.

design files: [kicad](hardware/kicad/) | [gerbers](hardware/gerbers/) | [bom](hardware/bom/) | [datasheets](hardware/docs/datasheets.md)

## using it

1. unplug usb, then insert the eeprom. match pin 1, the notch faces away from the nano.
2. upload [eeprom_programmer.ino](software/firmware/eeprom_programmer/eeprom_programmer.ino) with the arduino ide.
3. open the serial monitor at 115200 baud with the line ending set to newline.

| command | what it does |
| --- | --- |
| `B` | bus test, checks that the eeprom is driving the data lines |
| `H` | hold read mode, for measuring pins with a multimeter |
| `A` | address line test, overwrites 16 bytes |
| `T` | write and verify the full chip, **overwrites everything** |
| `R AAAA` | read one byte (hex) |
| `W AAAA DD` | write one byte (hex) |

the firmware currently ignores data bit D3 because of the broken test chip. with a good eeprom, set `DEAD_MASK` to `0x00` first.

## prototypes

| prototype 1 (feb 2026) | prototype 2 (dec 2026) |
| --- | --- |
| <img src="prototyping/images/breadboard_prototype_1.jpeg" height="260" alt="first breadboard prototype"> | <img src="prototyping/images/breadboard_prototype_2.jpeg" height="260" alt="second breadboard prototype"> |
| proved the shift register chain and serial control | proved the read side and found the failed write connection |

what each one proved, and what went wrong, is in [prototyping](prototyping/readme.md).

## why i built it

i bought an xgecu t48 programmer, but the workflow was not reliable on my mac. building my own gives me a tool that fits a 6502 rom workflow, and it is how i am learning parallel memory, bus timing and pcb design from the ground up.

## repo layout

| folder | what is in it |
| --- | --- |
| `hardware/` | kicad project, gerbers, bom and datasheets |
| `software/` | nano firmware, and later the mac tool and tests |
| `prototyping/` | breadboard notes, test code, old schematics and photos |
| `mechanical/` | enclosure files (planned) |
| `future_plans/` | roadmap, serial protocol draft and software tasks |
| `docs/` | finished project documentation |

the schematics in `prototyping/` have known wiring errors and are kept as history. build from `hardware/` instead.

## next: a mac command-line tool

```bash
eeprom flash firmware.bin
eeprom verify firmware.bin
eeprom read dump.bin
eeprom info
```

want to help build it? start with [software_tasks.md](future_plans/software_tasks.md).

## license

[mit](license)
