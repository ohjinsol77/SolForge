#include "Arduino.h"
#include "TAMC_GT911.h"
#include <Wire.h>

TAMC_GT911::TAMC_GT911(uint8_t _sda, uint8_t _scl, uint8_t _int, uint8_t _rst, uint16_t _width, uint16_t _height)
    : pinSda(_sda), pinScl(_scl), pinInt(_int), pinRst(_rst), width(_width), height(_height) {}

void TAMC_GT911::begin(uint8_t _addr) {
  addr = _addr;
  Wire.begin(pinSda, pinScl);
  reset();
}

void TAMC_GT911::reset() {
  pinMode(pinInt, OUTPUT);
  pinMode(pinRst, OUTPUT);
  digitalWrite(pinInt, 0);
  digitalWrite(pinRst, 0);
  delay(10);
  digitalWrite(pinInt, addr == GT911_ADDR2);
  delay(1);
  digitalWrite(pinRst, 1);
  delay(5);
  digitalWrite(pinInt, 0);
  delay(50);
  pinMode(pinInt, INPUT);
  delay(50);
  // The fixed 480x272 board ships calibrated. Do not rewrite the controller
  // checksum or configuration from an incomplete I2C snapshot.
}

void TAMC_GT911::setRotation(uint8_t rot) {
  rotation = rot;
}

void TAMC_GT911::read(void) {
  freshData = isTouched = false;
  touches = isLargeDetect = 0;
  uint8_t status;
  if (!readBlockData(&status, GT911_POINT_INFO, 1) || status == 0xff || !(status & 0x80)) return;
  isLargeDetect = (status >> 6) & 1;
  touches = status & 0x0f;
  // The keyboard cancels multi-touch. Only a single contact needs coordinates.
  if (touches == 1 && !isLargeDetect) {
    uint8_t data[7];
    if (!readBlockData(data, GT911_POINT_1, sizeof(data))) return;
    points[0] = readPoint(data);
    if (points[0].x >= width || points[0].y >= height) isLargeDetect = 1;
  }
  freshData = writeByteData(GT911_POINT_INFO, 0);
  isTouched = freshData && touches == 1 && !isLargeDetect;
}

TP_Point TAMC_GT911::readPoint(uint8_t *data) {
  uint16_t temp;
  uint8_t id = data[0];
  uint16_t x = data[1] + (data[2] << 8);
  uint16_t y = data[3] + (data[4] << 8);
  uint16_t size = data[5] + (data[6] << 8);
  switch (rotation) {
    case ROTATION_NORMAL:
      x = width - 1 - x;
      y = height - 1 - y;
      break;
    case ROTATION_LEFT:
      temp = x;
      x = width - y;
      y = temp;
      break;
    case ROTATION_INVERTED:
      break;
    case ROTATION_RIGHT:
      temp = x;
      x = y;
      y = height - temp;
      break;
    default:
      break;
  }
  return TP_Point(id, x, y, size);
}

bool TAMC_GT911::writeByteData(uint16_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(highByte(reg));
  Wire.write(lowByte(reg));
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool TAMC_GT911::readBlockData(uint8_t *buf, uint16_t reg, uint8_t size) {
  Wire.beginTransmission(addr);
  Wire.write(highByte(reg));
  Wire.write(lowByte(reg));
  if (Wire.endTransmission() != 0 || Wire.requestFrom(addr, size) != size) return false;
  for (uint8_t i = 0; i < size; ++i) {
    const int value = Wire.read();
    if (value < 0) return false;
    buf[i] = value;
  }
  return true;
}

TP_Point::TP_Point(void) {
  id = x = y = size = 0;
}

TP_Point::TP_Point(uint8_t _id, uint16_t _x, uint16_t _y, uint16_t _size) {
  id = _id;
  x = _x;
  y = _y;
  size = _size;
}

bool TP_Point::operator==(TP_Point point) {
  return ((point.x == x) && (point.y == y) && (point.size == size));
}

bool TP_Point::operator!=(TP_Point point) {
  return ((point.x != x) || (point.y != y) || (point.size != size));
}
