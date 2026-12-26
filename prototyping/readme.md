# prototyping

breadboard history of the eeprom programmer: what each prototype was for, what it proved and what it did not.

| | prototype 1 | prototype 2 |
| --- | --- | --- |
| when | feb 2026 | dec 2026 |
| serial commands | working | working |
| 16-bit shift register chain | tested with leds | rebuilt, address pins still to be measured |
| eeprom drives the data bus | yes, when enabled | yes, and goes quiet when disabled |
| /ce, /oe, /we controlled by the nano | added partway through | from the start |
| write + verify | failed | not passing yet |

## prototype 1 (feb 2026)

<img src="images/breadboard_prototype_1.jpeg" width="420" alt="breadboard prototype 1">

first build of the idea: an arduino nano, two chained 74hc164 shift registers and an at28c256 on one breadboard. the goal was to find out if 2 nano pins could drive the full address bus while the nano reads and writes bytes in parallel.

**what it proved**

- the two shift registers pass bits across the chain as one 16-bit register, checked with leds
- the nano can take read and write commands over usb serial
- the eeprom drives the data bus when it is enabled

**what went wrong and what it taught**

- /oe was tied to ground, so the eeprom and the nano could drive the data bus at the same time (bus contention). fix: put /ce and /oe under nano control.
- the eeprom has a broken D3 leg, so the firmware ignores that bit.
- every address read back the same value (0x77), and write + verify never passed.
- a short during a rebuild overheated the board, so it was put back together in stages.

a version with a bare atmega328p instead of the nano was also started in kicad, but not finished.

notes: [feb 18](notes/second_code_notes.md), [feb 19](notes/third_code_notes.md), [feb 24](notes/fourth_code_notes.md), [design changes](notes/design_changes.md)

## prototype 2 (dec 2026)

<img src="images/breadboard_prototype_2.jpeg" width="420" alt="breadboard prototype 2">

a full rewire of the same design with /ce, /oe and /we each on their own nano pin, plus new firmware with built-in tests. the goal is to prove the circuit before making a pcb.

**what it proved so far**

- the eeprom drives the data bus when enabled and lets go when disabled, checked with the bus test (`B`)
- the bus contention from prototype 1 is designed out: only one side drives the data bus at a time

**what it found**

- the old firmware sent the address bits in the wrong order, so A0 was always 0 and only half of the chip could be reached. the new firmware sends the most significant bit first.
- writes do not stick: every address in the address test (`A`) read back as blank.
- /we measured 5V at the nano but 0V at the eeprom leg, which points to a bad connection at that pin or socket hole. together with the broken D3 leg, that is why the eeprom is being replaced.

**still to prove**

- [ ] each address line reaches the right eeprom pin
- [ ] address test (`A`) passes with a new eeprom
- [ ] full-chip write + verify (`T`) passes with all 8 data bits
