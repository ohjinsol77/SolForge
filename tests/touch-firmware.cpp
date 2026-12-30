#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
#include "TAMC_GT911.cpp"
#include "ObdLink.h"
#include "WirelessStore.h"
using std::min;
using std::max;
template<class T, class L, class H> T constrain(T value, L low, H high) { return min((T)high, max((T)low, value)); }
struct Preferences {
  uint32_t saved=0;
  bool begin(const char*, bool) { return true; }
  uint32_t getUInt(const char*,uint32_t) { return saved; }
  size_t putUInt(const char*,uint32_t n) { saved=n; return 4; }
  void end() {}
};
using esp_partition_mmap_handle_t = uint32_t;
struct esp_partition_t { size_t size; } partition;
constexpr int ESP_PARTITION_TYPE_DATA = 1, ESP_PARTITION_SUBTYPE_DATA_SPIFFS = 2;
constexpr int ESP_PARTITION_MMAP_DATA = 0, ESP_OK = 0;
std::vector<uint8_t> flash;
const esp_partition_t *esp_partition_find_first(int, int, const char *) { return &partition; }
int esp_partition_read(const esp_partition_t *, size_t offset, void *data, size_t length) {
  if (offset + length > flash.size()) return -1;
  std::memcpy(data, flash.data() + offset, length); return ESP_OK;
}
bool failMap = false;
int esp_partition_mmap(const esp_partition_t *, size_t offset, size_t length, int, const void **data, uint32_t *) {
  if (failMap) return -1;
  if (offset + length > flash.size()) return -1;
  *data = flash.data() + offset; return ESP_OK;
}
void esp_partition_munmap(uint32_t) {}
struct { void println(const char *) {} } Serial;
uint32_t clockMs = 1000;
uint32_t millis() { return clockMs; }
struct Hid {
  std::vector<uint16_t> sent;
  bool down = false;
  void press(uint16_t code) { sent.push_back(code); down = true; }
  void releaseAll() { down = false; }
  void release() { down = false; }
} Keyboard, ConsumerControl;
struct { bool freshData = true; int touches = 0; bool isLargeDetect = false; } touch;
bool samplePressed = false;
int16_t sampleX = 80, sampleY = 55;
bool readTouchPoint(int16_t &x, int16_t &y) { x = sampleX; y = sampleY; return samplePressed; }
static void wakeDisplay();
static void enterSettings();
static void enterObd();
static void handleSettingsTouchFrame(bool, int16_t, int16_t) {}
struct Arduino_Canvas {
  uint16_t pixels[480 * 272];
  uint16_t *getFramebuffer() { return pixels; }
  void fillRect(int, int, int, int, int) {}
  void fillRoundRect(int, int, int, int, int, int) {}
  void drawRect(int, int, int, int, int) {}
  int full = 0, rows = 0;
  void flush() { ++full; }
  void flushRows(int, int) { ++rows; }
} canvas, *gfx = &canvas;
struct Panel {
  int x, y, w, h, row, words;
  void startWrite() {}
  void writeAddrWindow(int a, int b, int c, int d) {
    x = a; y = b; w = c; h = d; row = 0;
    assert(x >= 0 && y >= 0 && x + w <= 480 && y + h <= 272 && !(x % 2 || w % 2));
  }
  void writePixels(uint16_t *data, int length) {
    assert(row < h && length == w && data == canvas.pixels + (y + row) * 480 + x);
    ++row; words += length;
  }
  void endWrite() { assert(row == h); }
} display, *panel = &display;
int drawn = 0;
void drawButton(int, int, bool, int = 0) { ++drawn; }
void drawBottomNavigation() {}
void renderSettingsScreen() {}
int pageBg(int) { return 0; }
int pageAccent(int) { return 0; }
int buttonFill(bool, int) { return 0; }
int activeThemeIndex();
int selectedInk();
#include "firmware-under-test.h"
static void wakeDisplay() { backlightOn = true; noteActivity(); }
static void enterSettings() { settingsScreen = SettingsScreen::Menu; touchHeld = false; }
namespace obd {
  uint8_t displayOrder[6]={255,255,255,255,255,255};
  std::atomic<State> state{Idle};
  std::atomic<int> choice{-1}, values[count];
  std::atomic<uint32_t> selected{0}, timestamps[count];
  uint32_t supported;
  bool monjaroFallback;
  char devices[4][36];
  unsigned deviceCount;
  void start(uint32_t saved) { state=Scanning; selected=saved; }
  void stop() { state=Idle; }
}
static void leaveSettings() { settingsScreen=SettingsScreen::Off; }
const char *uiText(const char *s,const char*) { return s; }
int activeThemeIndex() { return 0; }
int selectedInk() { return 0; }
int settingsPanelPressed() { return 0; }
int settingsPanel() { return 0; }
int settingsAccent() { return 0; }
int settingsAccentFill() { return 0; }
int settingsLine() { return 0; }
int settingsBg() { return 0; }
int textColor() { return 0; }
int rgb565(int,int,int) { return 0; }
void drawCenteredText(int,int,int,int,const char*,int,int,int) {}
void drawCenteredBuiltInText(int,int,int,int,const char*,int,int,int) {}
void drawThickLine(int,int,int,int,int,int) {}
void drawSettingsHeader(const char*) {}
void drawSettingsRow(int,const char*,bool,bool) {}
#include "ObdScreen.h"
InteractionConfig configuredActions{};
StoredTouchConfig testConfig{};

void reset() {
  clockMs = 1000;
  touch = {true, 0, false};
  samplePressed = false;
  sampleX = 80; sampleY = 55;
  currentPage = touchPage = 0;
  holdProgress = 0;
  navigationDirty = true;
  screenRotated180 = false;
  backlightOn = true;
  touchHeld = suppressUntilRelease = swipeDetected = touchMovedTooFar = holdExecuted = false;
  slideAnimating = hidActive = false;
  slideOffset = slideTarget = slideFrom = 0;
  pressedButton = touchStartButton = feedbackButton = -1;
  settingsScreen = SettingsScreen::Off;
  settingsPressActive = false;
  Keyboard = {}; ConsumerControl = {};
  testConfig = {};
  storedConfig = &testConfig;
  storedConfigValid = interactionConfigValid = true;
  configuredActions = {};
  interactionConfig = &configuredActions;
  testConfig.pages[0].buttons[0].keyCount = 1;
  testConfig.pages[0].buttons[0].keys[0] = 'a';
}
void frame(uint32_t after, bool down, int16_t x = 80, int16_t y = 55, bool fresh = true) {
  clockMs += after;
  samplePressed = down; sampleX = x; sampleY = y;
  touch.freshData = fresh; touch.touches = down ? 1 : 0;
  advanceAnimations(); handleTouchFrame();
}

struct SimFlash {
  std::vector<uint8_t> data=std::vector<uint8_t>(4*wireless::Stride,255);
  int fault=0;
  bool read(size_t a,void *p,size_t n){memcpy(p,data.data()+a,n);return true;}
  bool erase(size_t a,size_t n){memset(data.data()+a,255,n);return fault!=1;}
  bool write(size_t a,const void *p,size_t n){
    bool fail=(fault==2 && n==wireless::Size)||(fault==3 && n==sizeof(wireless::Record));
    memcpy(data.data()+a,p,fail?n/2:n);
    return !fail;
  }
  const uint8_t *map(size_t a){return data.data()+a;}
  void unmap(){}
};

static void journalTest(std::vector<uint8_t> bytes){
  using namespace wireless;
  SimFlash io;
  Journal j;
  memcpy(io.data.data(),bytes.data(),Size);
  j.scan(io); assert(!j.seq);
  Options opt{Format,3,3,8,1,0,1,0,{1,0,255,255,255,255}};
  seal(bytes.data(),opt);
  assert(valid(bytes.data()) && j.commit(io,bytes.data()));
  for(int step=1;step<=3;++step){
    io.fault=step;
    assert(!j.commit(io,bytes.data()));j.scan(io);assert(j.seq==1);
  }
  io.fault=0;
  for(int i=2;i<9;++i){
    opt.brightness=i;seal(bytes.data(),opt);
    assert(j.commit(io,bytes.data()));j.scan(io);
    assert(j.seq==unsigned(i) && j.previous==unsigned(i-1));
  }
  io.data[j.offset(8)+48]^=1;j.scan(io);assert(j.seq==7);
  io.data[12]^=1;j.scan(io);assert(!j.seq);
  bytes[100]^=1; assert(!valid(bytes.data()));bytes[100]^=1;
  opt.brightness=0;seal(bytes.data(),opt);assert(!valid(bytes.data()));
}

int main(int argc, char **argv) {
  TAMC_GT911 driver(1, 2, 3, 4, 480, 272);
  driver.begin(); driver.setRotation(ROTATION_INVERTED); driver.read();
  assert(driver.isTouched && driver.points[0].x == 80 && driver.points[0].y == 55);
  driver.setRotation(ROTATION_NORMAL); driver.read();
  assert(driver.points[0].x == 399 && driver.points[0].y == 216);
  Wire.shortRead = true; driver.read(); assert(!driver.isTouched && !driver.freshData);
  Wire.shortRead = false; Wire.ackError = true; driver.read();
  assert(!driver.isTouched && !driver.freshData);
  Wire.ackError = false; Wire.point[2] = 2; driver.read();
  assert(!driver.isTouched && driver.freshData && driver.isLargeDetect);
  int reads = Wire.reads;
  Wire.status = 0x82; driver.read();
  assert(!driver.isTouched && driver.touches == 2 && Wire.reads == reads);
  Wire.status = 0xff; driver.read(); assert(!driver.freshData);
  Wire.status = 0x80; driver.read(); assert(driver.freshData && !driver.isTouched);
  reset(); renderScreen();
  assert(canvas.full == 1 && drawn == 6);
  configuredActions.actions[0].mode = 1;
  frame(0, true); renderScreen(); renderScreen();
  assert(drawn == 7 && display.x == 10 && display.y == 9 && display.words == 148 * 96);
  frame(300, true); renderScreen();
  assert(drawn == 7 && display.x == 22 && display.y == 93 && display.words == 148 * 96 + 124 * 2);
  screenRotated180 = true;
  flushCardRegion(15, 14, 143, 94);
  flushCardRegion(-1, 0, 143, 94);
  assert(display.x == 322 && display.y == 164 && display.words == 148 * 96 + 144 * 94 + 248);
  slideOffset = 80; renderScreen(); slideOffset = 0; renderScreen();
  assert(canvas.rows == 2 && canvas.full == 1);

  reset(); frame(0, true); frame(40, false, 80, 55, false);
  assert(!touchHeld && suppressUntilRelease && Keyboard.sent.empty());
  frame(5, true); frame(5, false); assert(Keyboard.sent.empty());
  reset(); configuredActions.actions[0].mode = 2;
  frame(0, true); frame(590, true); frame(15, false, 80, 55, false);
  assert(!holdExecuted && Keyboard.sent.empty());
  frame(5, true); assert(holdExecuted && Keyboard.sent.size() == 1);
  // Exercise real bitmap clipping at every subpixel-alignment boundary and at 180 degrees.
  std::vector<uint16_t> pixels(128 * 2);
  for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = (uint16_t)(i + 1);
  for (int rotation : {0, 2}) for (int x = -140; x < 490; ++x) {
    std::vector<uint16_t> actual(480 * 272), expected(actual.size());
    if (rotation == 0) gfx_draw_bitmap_to_framebuffer(pixels.data(), 128, 2, actual.data(), x, 50, 480, 272);
    else gfx_draw_bitmap_to_framebuffer_rotate_2(pixels.data(), 128, 2, actual.data(), x, 50, 480, 272);
    for (int dy = 0; dy < 2; ++dy) for (int dx = 0; dx < 128; ++dx) {
      const int px = x + dx, py = 50 + dy;
      if (px < 0 || px >= 480) continue;
      const int index = rotation == 0 ? py * 480 + px : (271 - py) * 480 + 479 - px;
      expected[index] = pixels[dy * 128 + dx];
    }
    assert(actual == expected);
  }
  reset();
  assert(buttonHeight() == 96 && hitTestButton(0, 80, 104) == 0);
  frame(0, true); assert(pressedButton == 0 && Keyboard.sent.empty());
  frame(30, false); assert(Keyboard.sent == std::vector<uint16_t>{'a'});
  frame(21, false); assert(!Keyboard.down);
  frame(5, true); frame(25, false); assert(Keyboard.sent.size() == 2); // no 350ms lockout

  reset(); frame(0, true); frame(25, true, 80, 100); frame(20, false);
  assert(currentPage == 0 && !slideAnimating && Keyboard.sent.empty()); // vertical cancellation
  reset(); frame(0, true, 240, 55); frame(100, true, 150, 55);
  assert(slideOffset == -90 && currentPage == 0 && Keyboard.sent.empty());
  frame(10, false, 150, 55); assert(slideAnimating && currentPage == 0);
  frame(90, false); assert(slideOffset < -90);
  frame(100, false); assert(currentPage == 1 && slideOffset == 0 && !slideAnimating);

  reset(); frame(0, true); frame(100, true, 100, 55); frame(10, false, 100, 55);
  frame(200, false); assert(currentPage == 0 && slideOffset == 0 && Keyboard.sent.empty());
  reset(); frame(0, true, 240, 55); frame(300, true, 222, 55); frame(10, false, 222, 55);
  frame(200, false); assert(currentPage == 0 && Keyboard.sent.empty()); // short drag snaps back

  reset(); configuredActions.actions[0].mode = 1;
  configuredActions.actions[0].keyCount = 1; configuredActions.actions[0].keys[0] = 'b';
  frame(0, true); frame(590, true); assert(Keyboard.sent.empty() && holdProgress > 90);
  frame(11, true); assert(Keyboard.sent == std::vector<uint16_t>{'b'});
  frame(200, true); frame(20, false); assert(Keyboard.sent.size() == 1);
  reset(); configuredActions.actions[0].mode = 1;
  frame(0, true); frame(500, true, 80, 120); frame(200, true, 80, 120); frame(20, false);
  assert(Keyboard.sent.empty());

  reset(); configuredActions.actions[0].mode = 2;
  testConfig.pages[0].buttons[0].keyCount = 0;
  testConfig.pages[0].buttons[0].consumerUsage = 0xE9;
  frame(0, true); frame(601, true); frame(151, true);
  assert(ConsumerControl.sent == std::vector<uint16_t>({0xE9, 0xE9}));
  frame(30, false); frame(500, false); assert(ConsumerControl.sent.size() == 2 && !ConsumerControl.down);

  reset(); backlightOn = false;
  frame(0, true); frame(800, true); frame(20, false); assert(Keyboard.sent.empty());
  frame(20, true); frame(20, false); assert(Keyboard.sent.size() == 1);
  reset(); frame(0, true); frame(10, false, 80, 55, false);
  assert(touchHeld && Keyboard.sent.empty()); // missing frame is not an immediate release
  frame(10, true); frame(10, false); assert(Keyboard.sent.size() == 1);
  reset(); frame(0, true); touch.touches = 2; handleTouchFrame();
  frame(20, false); assert(Keyboard.sent.empty()); // multi-touch cancels
  reset(); currentPage = 2; frame(0, true, 395, 160); frame(20, false, 395, 160);
  assert(settingsScreen == SettingsScreen::Menu && Keyboard.sent.empty());
  reset(); currentPage = 2; configuredActions.actions[16].mode = 2;
  testConfig.pages[2].buttons[4].keyCount = 1;
  testConfig.pages[2].buttons[4].keys[0] = 'x';
  frame(0, true, 240, 160); frame(650, true, 240, 160); frame(20, false, 240, 160);
  assert(settingsScreen == SettingsScreen::Obd && Keyboard.sent.empty() && !holdExecuted);
  {
    using namespace obd;
    uint32_t raw;
    assert(parse("0100\rSEARCHING...\r41 00 00 18 00 01\r410008000000\r>",0,4,raw));
    assert(raw==0x08180001 && supportedBy(0,raw)==7);
    assert(supportedBy(0x40,0x40000000)==8);
    assert(!parse("NO DATA\r>",13,1,raw));
    assert(!parse("410D4\r>",13,1,raw));
    assert(!parse("410D44\r>",12,2,raw));
    assert(!parse("410DGG\r>",13,1,raw));
    assert(parse("410C1AF8",12,2,raw));
    char buf[16];
    format(1,raw,buf,sizeof(buf)); assert(!strcmp(buf,"1726"));
    format(3,13750,buf,sizeof(buf)); assert(!strcmp(buf,"13.75"));
    format(2,28,buf,sizeof(buf)); assert(!strcmp(buf,"-12"));
    assert(monjaroCandidate(12) && !monjaroCandidate(0x5b));
    state=Choose; deviceCount=1; drawObd(); obdTap(obdZone(200,65)); assert(choice==0);
    state=Live; supported=65535; selected=selection(supported,0);
    assert(selected==63);
    drawObd(); obdTap(obdZone(200,240)); assert(obdEditing);
    obdTap(obdZone(20,195)); assert(obdDraft==63); // seventh rejected
    obdTap(obdZone(20,60)); assert(obdDraft==62);
    obdTap(obdZone(200,240)); assert(obdPage==1);
    obdTap(obdZone(20,60)); assert(obdDraft==318);
    obdTap(obdZone(400,240)); assert(!obdEditing && selected==318);
    obdTap(0); assert(state==Idle && settingsScreen==SettingsScreen::Off);
    enterObd(); assert(selected==318 && selection(3,selected)==2);
    state=LinkError; drawObd(); assert(obdZone(100,240)==723);
    obdTap(0);
  }
  reset(); clockMs = UINT32_MAX - 10; frame(0, true); frame(5, false);
  frame(25, false); assert(!Keyboard.down); // wrap-safe HID release

  for (int i = 1; i < argc; ++i) {
    std::ifstream file(argv[i], std::ios::binary);
    flash.assign(std::istreambuf_iterator<char>(file), {});
    assert(flash.size() == 45056);
    if(wireless::word(flash.data()+wireless::Extra)==wireless::Format) assert(wireless::valid(flash.data()));
    journalTest(flash);
    partition.size = flash.size();
    storedConfigValid = interactionConfigValid = false;
    loadStoredConfig();
    assert(storedConfigValid && interactionConfigValid && interactionConfig->actions[0].mode == 1);
    std::cout << "Loaded " << argv[i] << " (language " << interactionConfig->language << ")\n";
    failMap = true; loadStoredConfig();
    assert(storedConfigValid && !interactionConfigValid && legacyCopy);
    failMap = false;
    flash[1500] ^= 1; // damaged text must invalidate the entire extension
    storedConfigValid = interactionConfigValid = false;
    loadStoredConfig(); assert(storedConfigValid && !interactionConfigValid);
    flash.resize(4096); partition.size = flash.size(); interactionConfig = nullptr;
    storedConfigValid = interactionConfigValid = false;
    loadStoredConfig(); assert(storedConfigValid && !interactionConfigValid); // v2 fallback
    flash[60] ^= 1;
    storedConfigValid = false; loadStoredConfig(); assert(!storedConfigValid);
  }
  std::cout << "Touch firmware: redraw, gesture, hold, repeat, wake, settings, rollover and config checks passed\n";
}
