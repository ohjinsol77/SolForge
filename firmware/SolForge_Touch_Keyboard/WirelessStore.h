#pragma once
#include <stdint.h>
#include <initializer_list>
#include <string.h>

namespace wireless {
constexpr size_t Size=45056, Extra=42920, Stride=65536;
struct Options {
  uint32_t magic, mask;
  uint8_t theme, brightness, timeout, rotated, automatic, forget;
  uint8_t order[6];
};
constexpr uint32_t Format=0x31465753;
inline uint32_t hash(const uint8_t *p,size_t n) {
  uint32_t h=2166136261U;
  while(n--) h=(h^*p++)*16777619U;
  return h;
}
inline uint32_t word(const uint8_t *p) {
  uint32_t v; memcpy(&v,p,4); return v;
}
inline void seal(uint8_t *p,const Options &opt) {
  memcpy(p+Extra,&opt,sizeof(opt));
  uint32_t h=hash(p,Size-4);
  memcpy(p+Size-4,&h,4);
}
inline bool valid(const uint8_t *p) {
  if(word(p)!=0x4B474653 || word(p+4)!=(1200U<<16|2U) ||
     word(p+8)!=hash(p+16,1200) || word(p+1216)!=0x31584B47 ||
     word(p+1220)!=(41688U<<16|1U) || word(p+1228)>1 ||
     word(p+1224)!=(hash(p,1216)^hash(p+1228,41692)) ||
     word(p+Size-4)!=hash(p,Size-4)) return false;
  Options o; memcpy(&o,p+Extra,sizeof(o));
  if(o.magic!=Format || o.mask>65535 || __builtin_popcount(o.mask)>6 ||
     o.theme>3 || !o.brightness || o.brightness>10 || o.timeout>6 ||
     o.rotated>1 || o.automatic>1 || o.forget>1) return false;
  uint32_t seen=0;
  for(auto n:o.order) if(n!=255) {
    if(n>=16 || (seen&(1U<<n))) return false;
    seen|=1U<<n;
  }
  for(int i=0;i<18;++i) {
    auto page=p+16+i/6*400;
    auto b=page+40+i%6*60;
    auto a=p+1232+i*12;
    if(!memchr(page,0,40)||!memchr(b,0,48)||b[59]>32||a[0]>2) return false;
    for(auto k:{b+48,a+1}) {
      int media=k[9]+256*k[10];
      if(*k>3 || (*k==3 && media) || (media && media!=226 && media!=233 && media!=234)) return false;
      for(int j=1;j<=*k;++j) if(k[j]<32 || k[j]>237) return false;
    }
    if(a[0]==2 && (b[48] || b[58] || (b[57]!=233 && b[57]!=234))) return false;
    if(i>=16 && (b[48] || b[57] || a[0] || a[1] || a[10])) return false;
  }
  return true;
}

// The USB image at offset zero stays untouched. Write the commit record last.
// All slots are aligned to the ESP32's flash mapping granularity.
struct Record { uint32_t base, seq, checksum, guard; };
struct Journal {
  uint32_t base=0, seq=0, previous=0;
  static size_t offset(uint32_t n) { return n ? (1+(n-1)%3)*Stride : 0; }
  template<class IO> void scan(IO &io) {
    seq=previous=0;
    uint8_t head[1232];
    if(!io.read(0,head,sizeof(head))) return;
    base=hash(head,sizeof(head));
    for(unsigned slot=1;slot<=3;++slot) {
      size_t at=slot*Stride;
      Record r;
      if(!io.read(at+Size,&r,sizeof(r)) || !r.seq || r.base!=base ||
         r.guard!=hash((uint8_t*)&r,12) || offset(r.seq)!=at) continue;
      auto data=io.map(at);
      if(!data) continue;
      bool ok=valid(data) && word(data+Size-4)==r.checksum;
      io.unmap();
      if(ok && r.seq>seq) {previous=seq;seq=r.seq;}
      else if(ok && r.seq>previous) previous=r.seq;
    }
  }
  template<class IO> bool commit(IO &io,const uint8_t *p) {
    if(!valid(p) || seq==UINT32_MAX) return false;
    Record r{base,seq+1,word(p+Size-4),0};
    r.guard=hash((uint8_t*)&r,12);
    size_t at=offset(r.seq);
    if(!io.erase(at,Size+4096)||!io.write(at,p,Size)) return false;
    auto check=io.map(at);
    if(!check) return false;
    bool ok=memcmp(check,p,Size)==0;
    io.unmap();
    if(!ok || !io.write(at+Size,&r,sizeof(r))) return false;
    previous=seq;seq=r.seq;
    return true;
  }
};
}
