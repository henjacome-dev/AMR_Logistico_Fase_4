#pragma once
#include "NavProfile.h"
#include <Preferences.h>
namespace ProfileStore {
static NavProfile::Stored slots[NavProfile::COUNT];
static bool temporary[NavProfile::COUNT]={};
static bool storageOK=false;
inline void key(uint8_t i,char* k){k[0]='p';k[1]='0'+i;k[2]=0;}
inline void load(){
 Preferences nvs;storageOK=nvs.begin("navprofiles180",false);
 for(uint8_t i=0;i<NavProfile::COUNT;++i){slots[i]=NavProfile::fresh(i);temporary[i]=false;char k[3];key(i,k);NavProfile::Stored s;
  if(storageOK&&nvs.getBytesLength(k)==sizeof(s)&&nvs.getBytes(k,&s,sizeof(s))==sizeof(s)&&NavProfile::validStored(s))slots[i]=s;
 }
 if(storageOK)nvs.end();
}
inline const char* apply(uint8_t i,const NavProfile::Config& c,bool persist){
 if(i>=NavProfile::COUNT)return "slot";if(const char* e=NavProfile::validate(c))return e;
 auto s=slots[i];s.config=c;if(++s.revision==0)s.revision=1;s.checksum=NavProfile::hash(s);
 if(persist){Preferences nvs;char k[3];key(i,k);if(!nvs.begin("navprofiles180",false)){storageOK=false;return "NVS begin";}
  bool ok=nvs.putBytes(k,&s,sizeof(s))==sizeof(s);NavProfile::Stored verify;ok=ok&&nvs.getBytes(k,&verify,sizeof(verify))==sizeof(verify)&&NavProfile::validStored(verify)&&verify.checksum==s.checksum;nvs.end();storageOK=ok;if(!ok)return "NVS write/verify";}
 slots[i]=s;temporary[i]=!persist;return nullptr;
}
inline const char* reload(uint8_t i){if(i>=NavProfile::COUNT)return "slot";Preferences nvs;if(!nvs.begin("navprofiles180",true))return "NVS begin";char k[3];key(i,k);auto s=NavProfile::fresh(i);auto len=nvs.getBytesLength(k);if(len&&(len!=sizeof(s)||nvs.getBytes(k,&s,sizeof(s))!=sizeof(s)||!NavProfile::validStored(s))){nvs.end();return "NVS invalid";}nvs.end();slots[i]=s;temporary[i]=false;return nullptr;}
}
