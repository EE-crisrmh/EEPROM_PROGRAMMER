/*
  at28c256 eeprom programmer - arduino nano firmware

  based on prototyping/code/eeprogrammer_third_test_code_d3missing
  what changed:
  - address now shifts out most significant bit first (the old order lost A0)
  - added an address line test (command A)
  - D3 has a pin (A3), so a good chip only needs DEAD_MASK set to 0x00

  serial monitor: 115200 baud, line ending "newline"
    A          address line test, overwrites 16 bytes
    T          write and verify the full chip, about 6 minutes, overwrites everything
    R AAAA     read one byte  (hex)
    W AAAA DD  write one byte (hex)
*/
#include <Arduino.h>

// the current test chip has a broken D3 leg, so bit 3 is ignored.
// set this to 0x00 when a good chip is installed.
const uint8_t DEAD_MASK = 0x08;

// 74hc164 shift registers. both /MR pins are tied to +5V on the breadboard.
const uint8_t SR_CLK = 2;
const uint8_t SR_DATA = 3;

// eeprom control pins, all active low
const uint8_t EEPROM_CE = 5;
const uint8_t EEPROM_OE = 6;
const uint8_t EEPROM_WE = 12;

// eeprom D0..D7
const uint8_t DATA_PINS[8] = {A0, A1, A2, A3, 8, 9, 10, 11};

const uint16_t EEPROM_SIZE = 0x8000;  // 32768 bytes

// ---- address ----

// the first bit shifted in ends up furthest down the chain (U3 Q7),
// so the top bit goes first and A0 goes last, landing on U2 Q0.
void setAddress(uint16_t addr) {
  for (int8_t i = 15; i >= 0; i--) {
    digitalWrite(SR_DATA, (addr >> i) & 1);
    digitalWrite(SR_CLK, HIGH);  // the 164 shifts on this rising edge
    digitalWrite(SR_CLK, LOW);
  }
}

// ---- data bus ----

void busInput() {
  for (uint8_t i = 0; i < 8; i++) pinMode(DATA_PINS[i], INPUT);
}

void busOutput(uint8_t value) {
  for (uint8_t i = 0; i < 8; i++) {
    if (DEAD_MASK & (1 << i)) continue;  // never drive the dead pin
    pinMode(DATA_PINS[i], OUTPUT);
    digitalWrite(DATA_PINS[i], (value >> i) & 1);
  }
}

uint8_t busRead() {
  uint8_t value = 0;
  for (uint8_t i = 0; i < 8; i++) {
    if (digitalRead(DATA_PINS[i])) value |= (1 << i);
  }
  return value & ~DEAD_MASK;
}

// ---- eeprom ----

uint8_t readByte(uint16_t addr) {
  setAddress(addr);
  busInput();                     // nano lets go of the bus first
  digitalWrite(EEPROM_CE, LOW);
  digitalWrite(EEPROM_OE, LOW);   // then the eeprom drives it
  delayMicroseconds(2);
  uint8_t value = busRead();
  digitalWrite(EEPROM_OE, HIGH);
  digitalWrite(EEPROM_CE, HIGH);
  return value;
}

void writeByte(uint16_t addr, uint8_t value) {
  setAddress(addr);
  digitalWrite(EEPROM_OE, HIGH);  // eeprom lets go of the bus first
  digitalWrite(EEPROM_CE, LOW);
  busOutput(value);               // then the nano drives it
  delayMicroseconds(2);
  digitalWrite(EEPROM_WE, LOW);   // address is captured here
  delayMicroseconds(2);
  digitalWrite(EEPROM_WE, HIGH);  // data is captured here
  delayMicroseconds(2);
  digitalWrite(EEPROM_CE, HIGH);
  busInput();
  delay(10);                      // datasheet max write cycle time
}

// ---- tests ----

void printHex(uint16_t value, uint8_t digits) {
  for (int8_t i = digits - 1; i >= 0; i--) Serial.print((value >> (4 * i)) & 0xF, HEX);
}

bool check(uint16_t addr, uint8_t expected) {
  expected &= ~DEAD_MASK;
  uint8_t got = readByte(addr);
  if (got == expected) return true;
  Serial.print(F("FAIL addr="));
  printHex(addr, 4);
  Serial.print(F(" exp="));
  printHex(expected, 2);
  Serial.print(F(" got="));
  printHex(got, 2);
  Serial.print(F(" wrong bits="));
  printHex(got ^ expected, 2);
  Serial.println();
  return false;
}

// tests address 0 plus one address per line (0001, 0002, 0004 ... 4000).
// every write happens before any read. if two addresses really point at the
// same byte, the later write destroys the earlier one and the read catches it.
uint16_t testAddress(uint8_t n) { return n == 0 ? 0 : (uint16_t)1 << (n - 1); }

// 16 different values that stay different even with bit 3 ignored
uint8_t testValue(uint8_t n) { return ((n & 0x08) << 1) | (n & 0x07) | 0xA0; }

void addressTest() {
  Serial.println(F("address line test"));
  uint8_t errors = 0;
  for (uint8_t n = 0; n < 16; n++) writeByte(testAddress(n), testValue(n));
  for (uint8_t n = 0; n < 16; n++) {
    if (!check(testAddress(n), testValue(n))) errors++;
  }
  Serial.println(errors ? F("ADDRESS TEST FAILED") : F("ADDRESS TEST PASS"));
}

uint8_t pattern(uint16_t addr) { return addr ^ (addr >> 8); }

void fullTest() {
  Serial.println(F("writing 32768 bytes, about 6 minutes"));
  for (uint16_t a = 0; a < EEPROM_SIZE; a++) {
    writeByte(a, pattern(a));
    if ((a & 0x0FFF) == 0x0FFF) {
      Serial.print(F("wrote up to "));
      printHex(a, 4);
      Serial.println();
    }
  }
  Serial.println(F("verifying"));
  uint8_t errors = 0;
  for (uint16_t a = 0; a < EEPROM_SIZE && errors < 32; a++) {
    if (!check(a, pattern(a))) errors++;
  }
  Serial.println(errors ? F("FULL TEST FAILED") : F("FULL TEST PASS"));
  if (DEAD_MASK) Serial.println(F("note: not every data bit was tested, see DEAD_MASK"));
}

// ---- serial commands ----

char line[24];
uint8_t lineLength = 0;

void handleLine() {
  unsigned int addr, value;
  char extra;
  char command = toupper(line[0]);
  if (command == 'A' && line[1] == 0) {
    addressTest();
  } else if (command == 'T' && line[1] == 0) {
    fullTest();
  } else if (command == 'R' && sscanf(line + 1, "%x %c", &addr, &extra) == 1 && addr < EEPROM_SIZE) {
    printHex(readByte(addr), 2);
    Serial.println();
  } else if (command == 'W' && sscanf(line + 1, "%x %x %c", &addr, &value, &extra) == 2 &&
             addr < EEPROM_SIZE && value <= 0xFF) {
    writeByte(addr, value);
    Serial.println(check(addr, value) ? F("ok") : F("write failed"));
  } else {
    Serial.println(F("commands: A | T | R AAAA | W AAAA DD"));
  }
}

void setup() {
  // set each control pin high before making it an output, so /WE never glitches low
  digitalWrite(EEPROM_WE, HIGH);
  digitalWrite(EEPROM_CE, HIGH);
  digitalWrite(EEPROM_OE, HIGH);
  pinMode(EEPROM_WE, OUTPUT);
  pinMode(EEPROM_CE, OUTPUT);
  pinMode(EEPROM_OE, OUTPUT);
  pinMode(SR_CLK, OUTPUT);
  pinMode(SR_DATA, OUTPUT);
  busInput();
  Serial.begin(115200);
  Serial.println(F("ready. commands: A | T | R AAAA | W AAAA DD"));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[lineLength] = 0;
      if (lineLength) handleLine();
      lineLength = 0;
    } else if (lineLength < sizeof(line) - 1) {
      line[lineLength++] = c;
    }
  }
}
