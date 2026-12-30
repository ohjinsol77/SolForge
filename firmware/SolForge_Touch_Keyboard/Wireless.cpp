#include <Arduino.h>
#include <atomic>
#include <WiFi.h>
#include <DNSServer.h>
#include <esp_http_server.h>
#include <esp_partition.h>
#include <Preferences.h>
#include "Wireless.h"
#include "WirelessPage.h"

namespace wireless {
struct Flash {
  const esp_partition_t *part=nullptr;
  esp_partition_mmap_handle_t handle;
  bool read(size_t at,void *data,size_t n) {return esp_partition_read(part,at,data,n)==ESP_OK;}
  bool write(size_t at,const void *data,size_t n) {return esp_partition_write(part,at,data,n)==ESP_OK;}
  bool erase(size_t at,size_t n) {return esp_partition_erase_range(part,at,n)==ESP_OK;}
  const uint8_t *map(size_t at) {
    const void *p=nullptr;
    if(esp_partition_mmap(part,at,Size,ESP_PARTITION_MMAP_DATA,&p,&handle)!=ESP_OK) return nullptr;
    return (const uint8_t*)p;
  }
  void unmap() {esp_partition_munmap(handle);}
};
static Flash flash;
static Journal journal;
static httpd_handle_t server=nullptr;
static DNSServer *dns=nullptr;
static uint8_t *image=nullptr;
static char network[24],pass[16],info[160];
static std::atomic<uint32_t> last,finishAt;
static std::atomic<int> pending{-1};
int preview=-1;

Options saved;
const char *ssid(){return network;}
const char *password(){return pass;}
bool connected(){return server && WiFi.softAPgetStationNum();}
unsigned secondsLeft(){uint32_t elapsed=millis()-last.load();return elapsed>=300000?0:300-elapsed/1000;}
size_t current(){return Journal::offset(journal.seq);}

void boot() {

  flash.part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,nullptr);
  if(!flash.part || flash.part->size<4*Stride) {flash.part=nullptr;return;}
  journal.scan(flash);
  if(!journal.seq || !flash.read(current()+Extra,&saved,sizeof(saved))) return;
  Preferences p;
  if(!p.begin("gk",false)) return;
  uint32_t tag=journal.base^journal.seq;
  if(p.getUInt("wifiRev",~tag)!=tag) {
    // Commit the revision marker last so an interrupted import is retried.
    bool ok=p.putUChar("theme",saved.theme) && p.putUChar("bright",saved.brightness) &&
      p.putUChar("autoff",saved.timeout) && p.putBool("rot180",saved.rotated) &&
      p.putUInt("obdMask",saved.mask) && p.putBool("obdAuto",saved.automatic) &&
      p.putBytes("obdOrder",saved.order,6)==6;
    if(saved.forget) {
      if(p.isKey("obdPeer")) ok=p.remove("obdPeer") && ok;
      if(p.isKey("obdKnown")) ok=p.remove("obdKnown") && ok;
    }
    uint32_t token;
    if(ok && flash.read(current()+12,&token,4) && p.putUInt("themeToken",token)) p.putUInt("wifiRev",tag);

  }
  p.end();
}

static esp_err_t send(httpd_req_t *r,const char *body,const char *status="200 OK") {
  httpd_resp_set_status(r,status);
  httpd_resp_set_type(r,"text/plain; charset=utf-8");
  return httpd_resp_sendstr(r,body);
}
static esp_err_t route(httpd_req_t *r) {
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  httpd_resp_set_hdr(r,"X-Frame-Options","DENY");
  char host[40]={};
  httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host));
  if(strcmp(host,"192.168.4.1") && strcmp(host,"192.168.4.1:80")) {
    if(r->method!=HTTP_GET) return send(r,"host","403 Forbidden");
    httpd_resp_set_hdr(r,"Location","http://192.168.4.1/");
    return send(r,"","302 Found");
  }
  if(r->method==HTTP_GET && !strcmp(r->uri,"/")) {
    httpd_resp_set_type(r,"text/html; charset=utf-8");
    httpd_resp_set_hdr(r,"Content-Encoding","gzip");
    return httpd_resp_send(r,(const char*)wirelessPage,sizeof(wirelessPage));
  }
  // Custom header requires a same-origin client. No cross-origin preflight is allowed.
  char header[8]={};
  if(httpd_req_get_hdr_value_str(r,"X-SF",header,sizeof(header))!=ESP_OK || strcmp(header,"1"))
    return send(r,"denied","403 Forbidden");
  if(finishAt.load()) return send(r,"closing","409 Conflict");
  last=millis();
  if(r->method==HTTP_GET) {
    if(!strcmp(r->uri,"/info")) return send(r,info);
    if(!strcmp(r->uri,"/config") || !strcmp(r->uri,"/previous")) {
      bool prev=!strcmp(r->uri,"/previous");
      if(prev && !journal.previous) return send(r,"empty","404 Not Found");
      auto data=prev?flash.map(Journal::offset(journal.previous)):image;
      if(!data) return send(r,"read","500 Internal Server Error");
      httpd_resp_set_type(r,"application/octet-stream");
      auto result=httpd_resp_send(r,(const char*)data,Size);
      if(prev) flash.unmap();
      return result;
    }
    return send(r,"","404 Not Found");
  }
  if(!strcmp(r->uri,"/preview") && r->content_len==2) {
    uint8_t bytes[2];
    for(int pos=0;pos<2;) {
      int n=httpd_req_recv(r,(char*)bytes+pos,2-pos);
      if(n<=0) return ESP_FAIL;
      pos+=n;
    }
    if(bytes[0]>3 || bytes[1]<1 || bytes[1]>10) return send(r,"preview","400 Bad Request");
    pending=bytes[0]*16+bytes[1];
    return send(r,"ok");
  }
  if(!strcmp(r->uri,"/exit") && r->content_len==1) {
    char dummy;
    if(httpd_req_recv(r,&dummy,1)!=1) return ESP_FAIL;
    finishAt=millis()|1;
    return send(r,"ok");
  }
  if(strcmp(r->uri,"/save") || r->content_len!=Size) return send(r,"size","400 Bad Request");
  auto next=(uint8_t*)ps_malloc(Size);
  if(!next) return send(r,"memory","503 Service Unavailable");
  size_t pos=0;
  while(pos<Size && millis()-last.load()<15000) {
    int n=httpd_req_recv(r,(char*)next+pos,Size-pos);
    if(n<=0) break;
    pos+=n;
  }
  if(pos!=Size || !valid(next)) {free(next);return send(r,"invalid","400 Bad Request");}
  // Capture local changes (brightness, OBD etc.) before replacing the active image.
  auto old=journal.seq?flash.map(current()):nullptr;
  bool changed=!old || memcmp(old,image,Size);
  if(old) flash.unmap();
  bool ok=(!changed || !valid(image) || journal.commit(flash,image)) && journal.commit(flash,next);
  free(next);
  if(!ok) return send(r,"flash","500 Internal Server Error");
  finishAt=millis()|1;
  return send(r,"ok");
}

void end() {
  if(server) {httpd_stop(server);server=nullptr;}
  if(dns) {dns->stop();delete dns;dns=nullptr;}
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  free(image);image=nullptr;
  memset(pass,0,sizeof(pass));
  pending=-1;preview=-1;
}
bool begin(Options opts) {
  if(!flash.part || !psramFound() || ESP.getFreeHeap()<90000) return false;
  image=(uint8_t*)ps_malloc(Size);
  if(!image || !flash.read(current(),image,Size)) {free(image);image=nullptr;return false;}
  Preferences p;
  p.begin("gk",true);
  opts.mask=p.getUInt("obdMask",0);
  opts.automatic=p.getBool("obdAuto",false);
  memset(opts.order,255,6);
  if(p.getBytesLength("obdOrder")==6) p.getBytes("obdOrder",opts.order,6);
  snprintf(info,sizeof(info),"%u,%u,%s",unsigned(p.getUInt("obdKnown",0)),unsigned(journal.previous!=0),p.getString("obdPeer","").c_str());
  p.end();
  seal(image,opts);
  finishAt=0;last=millis();
  WiFi.persistent(false);

  snprintf(network,sizeof(network),"SolForge-%04X",unsigned(ESP.getEfuseMac()&65535));
  constexpr char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  // Seed the password while the RF entropy source is enabled.
  if(!WiFi.mode(WIFI_AP)) {end();return false;}
  for(int i=0;i<12;++i) pass[i]=alphabet[esp_random()&31];
  pass[12]=0;
  if(!WiFi.softAP(network,pass,1,false,1)) {end();return false;}

  dns=new DNSServer();
  if(!dns) {end();return false;}
  dns->start(53,"*",WiFi.softAPIP());
  httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();
  cfg.stack_size=7168;
  cfg.max_open_sockets=4;
  cfg.lru_purge_enable=true;
  cfg.recv_wait_timeout=3;
  cfg.send_wait_timeout=3;
  cfg.uri_match_fn=httpd_uri_match_wildcard;
  if(httpd_start(&server,&cfg)!=ESP_OK) {end();return false;}
  for(auto method:{HTTP_GET,HTTP_POST}) {
    httpd_uri_t h={};
    h.uri="/*";h.method=method;h.handler=route;
    if(httpd_register_uri_handler(server,&h)!=ESP_OK) {end();return false;}
  }
  return true;
}
bool tick() {
  preview=pending.exchange(-1);
  auto t=finishAt.load();
  return secondsLeft()==0 || (t && int32_t(millis()-t)>1500);
}
}
