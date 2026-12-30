#pragma once
#include "ObdProtocol.h"
#include <atomic>
namespace obd {
enum State { Idle, Scanning, Choose, Linking, Probe, Live, NotFound, LinkError, NoData, LowMemory, Closing };
extern std::atomic<State> state;
extern std::atomic<int> choice;
extern std::atomic<uint32_t> selected;
extern std::atomic<int> values[count];
extern std::atomic<uint32_t> timestamps[count];
extern char devices[4][36];
extern unsigned deviceCount;
extern uint32_t supported;
extern bool monjaroFallback;
void start(uint32_t saved);
void stop();
bool busy();
extern uint8_t displayOrder[6];
}
