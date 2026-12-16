#pragma once
#include <map>
#include <cstdint>
#include <string>
#include <vector>
#include <cstring>
// Host-only NVS emulation, including failure injection. Not a substitute for flash validation.
class Preferences {bool opened=false,ro=false;std::string ns;public:
 static inline std::map<std::string,std::vector<unsigned char>> data{};static inline bool failBegin=false,failWrite=false;
 bool begin(const char* n,bool r=false){if(failBegin)return false;opened=true;ro=r;ns=n;return true;}
 void end(){opened=false;}
 uint8_t getUChar(const char* k,uint8_t def=0){uint8_t v=def;return getBytes(k,&v,1)==1?v:def;}
 size_t putUChar(const char* k,uint8_t v){return putBytes(k,&v,1);}
 size_t getBytesLength(const char* k){auto i=data.find(ns+":"+k);return opened&&i!=data.end()?i->second.size():0;}
 size_t getBytes(const char* k,void* p,size_t n){auto i=data.find(ns+":"+k);if(!opened||i==data.end()||i->second.size()>n)return 0;memcpy(p,i->second.data(),i->second.size());return i->second.size();}
 size_t putBytes(const char* k,const void* p,size_t n){if(!opened||ro||failWrite)return 0;const auto* b=(const unsigned char*)p;data[ns+":"+k]={b,b+n};return n;}
};
