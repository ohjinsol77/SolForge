#pragma once
#include "WirelessStore.h"
namespace wireless {
size_t current();
void boot();
bool begin(Options opts);
void end();
bool tick();
const char *ssid();
const char *password();
bool connected();
unsigned secondsLeft();
extern int preview;


}
