#pragma once
// Included after the keyboard's themed header and text helpers.
static bool obdEditing;
static unsigned obdPage;
static uint32_t obdDraft, obdSaved;
static obd::State obdDrawn = obd::Idle;
static uint32_t obdFrame;
static bool obdSaveError;

static void enterObd() {
  releaseHid();
  settingsScreen = SettingsScreen::Obd;
  settingsPressActive = false;
  settingsPressedZone = -1;
  obdEditing = false;
  obdSaved = 0;
  if (settingsPrefs.begin("gk",true)) {
    obdSaved = settingsPrefs.getUInt("obdMask",0);
    settingsPrefs.end();
  }
  obd::start(obdSaved);
  noteActivity();
  uiDirty = true;
}

static int obdIndex(uint32_t mask, int slot, bool ordered=false) {
  if(ordered) for(auto i:obd::displayOrder) if(i<obd::count && (mask&(1UL<<i))) {
    if(slot--==0) return i;
    mask &= ~(1UL<<i);
  }
  for (unsigned i=0; i<obd::count; ++i)
    if ((mask & (1UL<<i)) && slot-- == 0) return i;
  return -1;
}

static int16_t obdZone(int x,int y) {
  if (obdDrawn != obd::state.load()) return -1;
  if (y>=226) {
    if (obdEditing) return x<160 ? 720 : x<320 ? 721 : 722;
    if (obdDrawn==obd::Live || obdDrawn==obd::Idle || obdDrawn==obd::LinkError ||
        obdDrawn==obd::NoData || obdDrawn==obd::NotFound) return 723;
  }
  if (y<46 || y>=222) return -1;
  int row = (y-46)/44;
  if (obdDrawn==obd::Choose && unsigned(row)<obd::deviceCount) return 700+row;
  if (obdEditing) return 710+row*2+(x>=240);
  return -1;
}

static void obdTap(int zone) {
  using namespace obd;
  if (zone==1 || (zone==0 && !obdEditing)) {
    stop();
    leaveSettings();
    return;
  }
  if (zone==0) { obdEditing=false; return; }
  if (state.load()!=obdDrawn) return;
  if (obdDrawn==Choose && zone>=700 && zone<=703 && choice<0) choice=zone-700;
  if (zone==723) {
    if (obdDrawn!=Live) { start(obdSaved); return; }
    obdDraft=selected.load();
    obdPage=0;
    obdEditing=true;
    obdSaveError=false;
    return;
  }
  if (!obdEditing || obdDrawn!=Live) return;
  if (zone>=710 && zone<718) {
    int i=obdIndex(supported,obdPage*8+zone-710);
    if (i>=0 && ((obdDraft & (1UL<<i)) || __builtin_popcount(obdDraft)<limit))
      obdDraft ^= 1UL<<i;
  } else if (zone==720 && obdPage) --obdPage;
  else if (zone==721 && __builtin_popcount(supported)>(obdPage+1)*8) ++obdPage;
  else if (zone==722 && obdDraft) {
    if (obdSaved!=obdDraft) {
      obdSaveError=true;
      if (settingsPrefs.begin("gk",false)) {
        obdSaveError=settingsPrefs.putUInt("obdMask",obdDraft)!=sizeof(uint32_t);
        settingsPrefs.end();
      }
      if (obdSaveError) return;
    }
    selected=obdSaved=obdDraft;
    obdEditing=false;
  }
}

static void obdButton(int x,int w,int zone,const char *label,bool enabled=true) {
  uint16_t fill=settingsPressedZone==zone && enabled ? settingsPanelPressed() : settingsPanel();
  gfx->fillRoundRect(x+4,226,w-8,42,8,fill);
  drawCenteredText(x,226,w,42,label,1,enabled ? settingsAccent() : settingsLine(),fill);
}

static void drawObd() {
  using namespace obd;
  obdDrawn=state.load();
  obdFrame=millis();
  if (obdDrawn!=Live) obdEditing=false;
  char title[56];
  if (obdEditing) snprintf(title,sizeof(title),uiText("표시 항목 %d/6   %d/%d","Show %d/6   %d/%d"),
      __builtin_popcount(obdDraft),int(obdPage)+1,(__builtin_popcount(supported)+7)/8);
  else if (obdDrawn==Live) snprintf(title,sizeof(title),uiText("%s   지원 항목 %d개","%s   %d supported"),
      monjaroFallback ? "Geely Monjaro" : "OBD",__builtin_popcount(supported));
  else snprintf(title,sizeof(title),"OBD   /   Bluetooth LE");
  drawSettingsHeader(obdEditing && obdSaveError ? uiText("저장 실패","Save failed") : title);
  if (obdEditing) {
    for (int slot=0; slot<8; ++slot) {
      int i=obdIndex(supported,obdPage*8+slot);
      if (i<0) break;
      int x=slot%2*240+4, y=46+slot/2*44;
      bool checked=obdDraft & (1UL<<i);
      auto fill=checked ? settingsAccentFill() : settingsPanel();
      auto ink=checked ? selectedInk() : textColor();
      gfx->fillRoundRect(x,y,232,40,7,fill);
      gfx->drawRect(x+12,y+11,18,18,ink);
      if (checked) {
        drawThickLine(x+15,y+20,x+20,y+25,2,ink);
        drawThickLine(x+20,y+25,x+27,y+15,2,ink);
      }
      drawCenteredText(x+32,y,196,40,uiText(items[i].ko,items[i].en),1,ink,fill);
    }
    obdButton(0,160,720,uiText("이전","Prev"),obdPage>0);
    obdButton(160,160,721,uiText("다음","Next"),__builtin_popcount(supported)>(obdPage+1)*8);
    obdButton(320,160,722,uiText("저장","Save"),obdDraft!=0);
  } else if (obdDrawn==Live) {
    for (int slot=0; slot<6; ++slot) {
      int i=obdIndex(selected.load(),slot,true);
      if (i<0) break;
      int x=slot%2*240+4,y=46+slot/2*59;
      auto fill=settingsPanel();
      gfx->fillRoundRect(x,y,232,55,8,fill);
      char label[56],value[16]="--";
      snprintf(label,sizeof(label),"%s (%s)",uiText(items[i].ko,items[i].en),items[i].unit);
      drawCenteredText(x,y+2,232,21,label,1,textColor(),fill);
      int raw=values[i].load();
      if (raw>=0 && millis()-timestamps[i].load()<4000) format(i,raw,value,sizeof(value));
      drawCenteredBuiltInText(x,y+24,232,29,value,3,settingsAccent(),fill);
    }
    obdButton(0,480,723,uiText("표시 항목 선택","Choose readings"));
  } else if (obdDrawn==Choose) {
    for (unsigned i=0;i<deviceCount;++i)
      drawSettingsRow(46+i*44,devices[i],false,settingsPressedZone==700+i);
  } else {
    const char *msg=uiText("연결 종료","Disconnected");
    switch (obdDrawn) {
      case Scanning: msg=uiText("KONNWEI 기기 검색 중","Scanning for KONNWEI"); break;
      case Linking: msg=uiText("BLE 연결 중","Connecting via BLE"); break;
      case Probe: msg=uiText("차량 지원 항목 확인 중","Checking supported PIDs"); break;
      case Closing: msg=uiText("연결 종료 중","Disconnecting"); break;
      case NotFound: msg=uiText("기기 없음. 휴대폰 연결 해제 후 재시도","No adapter. Disconnect phone and retry."); break;
      case LinkError: msg=uiText("BLE 또는 ELM 통신 실패","BLE or ELM communication failed"); break;
      case NoData: msg=uiText("차량 응답 없음. READY 상태 확인","No readings. Check vehicle READY."); break;
      case LowMemory: msg=uiText("BLE 초기화 실패. PSRAM 확인","BLE init failed. Check PSRAM."); break;
      default: break;
    }
    drawCenteredText(0,88,480,50,msg,1,textColor(),settingsBg());
    if (obdZone(240,246)==723) obdButton(0,480,723,uiText("다시 검색","Scan again"));
  }
}
