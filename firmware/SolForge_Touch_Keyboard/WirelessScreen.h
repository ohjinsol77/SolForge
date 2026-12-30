#pragma once
static bool wifiReady;
static unsigned wifiSeconds;
static bool wifiConnected;
static uint8_t wifiQr[49*49/8+1];
static int wifiSize;

static void openWireless() {
  releaseHid();
  settingsScreen=SettingsScreen::Wireless;
  wifiReady=!obd::busy() && wireless::begin({wireless::Format,0,buttonTheme,backlightLevel,autoOffIndex,uint8_t(screenRotated180)});
  wifiSize=0;
  if(!wifiReady) return;
  char payload[90];
  snprintf(payload,sizeof(payload),"WIFI:T:WPA;S:%s;P:%s;;",wireless::ssid(),wireless::password());
  esp_qrcode_config_t cfg=ESP_QRCODE_CONFIG_DEFAULT();
  cfg.max_qrcode_version=8;
  cfg.display_func=[](esp_qrcode_handle_t qr) {
    wifiSize=esp_qrcode_get_size(qr);
    if(wifiSize>49) {wifiSize=0;return;}
    memset(wifiQr,0,sizeof(wifiQr));
    for(int y=0;y<wifiSize;y++) for(int x=0;x<wifiSize;x++) {
      int i=y*wifiSize+x;
      if(esp_qrcode_get_module(qr,x,y)) wifiQr[i/8]|=1<<(i%8);
    }
  };
  esp_qrcode_generate(&cfg,payload);
  memset(payload,0,sizeof(payload));
}

static void closeWireless() {
  if(wifiReady) {
    wireless::end();
    wifiReady=false;
    memset(wifiQr,0,sizeof(wifiQr));
    wireless::boot();
    loadStoredConfig(wireless::current());
    loadDeviceSettings();
    applyScreenOrientation();
    applyBacklightDuty();
  }
  navigationDirty=true;
  leaveSettings();
}

static void drawWireless() {
  drawSettingsHeader(uiText("무선 설정","Wireless setup"));
  wifiSeconds=wireless::secondsLeft();
  wifiConnected=wireless::connected();
  if(!wifiReady) {
    drawCenteredText(0,90,480,48,uiText("시작 실패. 잠시 후 다시 시도하세요","Unavailable. Please retry shortly."),1,textColor(),settingsBg());
  } else {
    if(wifiSize) {
      int scale=168/(wifiSize+8),d=wifiSize*scale;
      gfx->fillRect(10,48,168,168,0xffff);
      for(int i=0;i<wifiSize*wifiSize;i++) if(wifiQr[i/8]&(1<<(i%8)))
        gfx->fillRect(94-d/2+i%wifiSize*scale,132-d/2+i/wifiSize*scale,scale,scale,0);
    }
    drawCenteredText(180,50,300,30,uiText("Wi-Fi 연결 후 브라우저 열기","Join Wi-Fi, then open browser"),1,textColor(),settingsBg());
    drawCenteredBuiltInText(180,82,300,26,wireless::ssid(),2,textColor(),settingsBg());
    char line[40];
    snprintf(line,sizeof(line),"PW  %s",wireless::password());
    drawCenteredBuiltInText(180,111,300,26,line,2,textColor(),settingsBg());
    drawCenteredBuiltInText(180,145,300,26,"http://192.168.4.1",2,settingsAccent(),settingsBg());
    snprintf(line,sizeof(line),"%s  %02u:%02u",wifiConnected?uiText("연결됨","Connected"):uiText("연결 대기","Waiting"),wifiSeconds/60,wifiSeconds%60);
    drawCenteredText(180,176,300,34,line,1,textColor(),settingsBg());
  }
  drawSettingsRow(224,uiText("무선 설정 종료","Exit wireless setup"),false,settingsPressedZone==750);
}

static void pollWireless() {
  if(!wifiReady) return;
  if(wireless::tick()) { closeWireless(); return; }
  if(wireless::preview>=0) {
    buttonTheme=wireless::preview/16;
    backlightLevel=wireless::preview%16;
    applyBacklightDuty();
    uiDirty=true;
  }
  if(wireless::secondsLeft()!=wifiSeconds || wireless::connected()!=wifiConnected) uiDirty=true;
}
