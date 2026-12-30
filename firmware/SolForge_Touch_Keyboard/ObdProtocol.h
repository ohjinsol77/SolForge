#pragma once
#include <stdint.h>
#include <stdio.h>
#include <ctype.h>

namespace obd {
// Standard SAE J1979 current data only. Never infer traction SOC from 015B.
struct Item { uint8_t pid, bytes; const char *ko, *en, *unit; };
constexpr Item items[] = {
  {0x0D,1,"차량 속도","Speed","km/h"}, {0x0C,2,"엔진 회전수","Engine speed","rpm"},
  {0x05,1,"냉각수 온도","Coolant","C"}, {0x42,2,"제어기 전압","ECU voltage","V"},
  {0x2F,1,"연료 잔량","Fuel level","%"}, {0x5C,1,"엔진 오일 온도","Oil temp","C"},
  {0x04,1,"엔진 부하","Engine load","%"}, {0x0F,1,"흡기 온도","Intake temp","C"},
  {0x46,1,"외기 온도","Ambient temp","C"}, {0x11,1,"스로틀 위치","Throttle","%"},
  {0x0B,1,"흡기 절대압","Manifold MAP","kPa"}, {0x10,2,"흡입 공기량","Air flow","g/s"},
  {0x33,1,"대기압","Barometer","kPa"}, {0x5E,2,"연료 소모율","Fuel rate","L/h"},
  {0x1F,2,"시동 후 시간","Run time","s"}, {0x49,1,"가속 페달 D","Pedal D","%"}
};
constexpr unsigned count = sizeof(items)/sizeof(items[0]);
constexpr unsigned limit = 6;
// Monjaro standard engine readings, in display order. No private ECU identifiers.
constexpr uint8_t monjaroPids[] = {0x0D,0x0C,0x05,0x04,0x11};
inline bool monjaroCandidate(uint8_t pid) {
  for (auto code : monjaroPids) if (code==pid) return true;
  return false;
}
inline int nibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  c = toupper((unsigned char)c);
  return c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
// ELM headers and echo off. Reject malformed lines, negative responses and
// responses to an earlier query. Combine support masks across responding ECUs.
inline bool parse(const char *s, uint8_t pid, int bytes, uint32_t &value) {
  bool found = false;
  value = 0;
  while (*s) {
    uint8_t line[8] = {};
    int n = 0;
    bool valid = true;
    while (*s && *s != '\r' && *s != '\n' && *s != '>') {
      char c = *s++;
      if (c == ' ' || c == '\t') continue;
      int d = nibble(c);
      if (d < 0 || n >= 16) { valid = false; continue; }
      line[n/2] = (line[n/2] << 4) | d;
      ++n;
    }
    if (*s) ++s;
    if (!valid || n != 2*(bytes+2) || line[0] != 0x41 || line[1] != pid) continue;
    uint32_t raw = 0;
    for (int i = 0; i < bytes; ++i) raw = (raw << 8) | line[i+2];
    value |= raw;
    found = true;
    if (bytes != 4) break;
  }
  return found;
}
inline uint32_t supportedBy(int base, uint32_t bitmap) {
  uint32_t result = 0;
  for (unsigned i = 0; i < count; ++i) {
    int bit = items[i].pid - base;
    if (bit > 0 && bit <= 32 && (bitmap & (1UL << (32-bit)))) result |= 1UL << i;
  }
  return result;
}
inline uint32_t selection(uint32_t mask, uint32_t saved) {
  uint32_t result = saved & mask;
  if (result && __builtin_popcount(result) <= limit) return result;
  result = 0;
  for (unsigned i = 0; i < count && __builtin_popcount(result) < limit; ++i)
    result |= mask & (1UL << i);
  return result;
}
inline void format(unsigned index, uint32_t raw, char *dst, size_t size) {
  switch (items[index].pid) {
    case 0x05: case 0x0F: case 0x46: case 0x5C:
      snprintf(dst,size,"%d",int(raw)-40); break;
    case 0x0C: snprintf(dst,size,"%u",unsigned((raw+2)/4)); break;
    case 0x42: snprintf(dst,size,"%.2f",raw/1000.0); break;
    case 0x10: snprintf(dst,size,"%.2f",raw/100.0); break;
    case 0x5E: snprintf(dst,size,"%.2f",raw/20.0); break;
    case 0x04: case 0x11: case 0x2F: case 0x49:
      snprintf(dst,size,"%.1f",raw*100.0/255); break;
    default: snprintf(dst,size,"%u",unsigned(raw));
  }
}
}
