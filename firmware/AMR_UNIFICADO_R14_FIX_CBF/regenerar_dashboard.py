"""Regenerate the gzip Flash resources from dashboard sources (Python stdlib)."""
from pathlib import Path
import gzip
root=Path(__file__).resolve().parent
names={'INDEX':'index.html','PLANNER':'planner.js','DATA':'data.js','DASHBOARD':'dashboard.js','NATIVE':'native.js','LIVE':'live.js'}
base=root/'firmware/AMR_Unificado/src'
h=['#pragma once','#include <Arduino.h>','namespace AMRWeb {'];c=['#include "DashboardAssets.h"','namespace AMRWeb {']
for n,f in names.items():
 data=(root/'dashboard'/f).read_bytes();z=gzip.compress(data,compresslevel=9,mtime=0);assert gzip.decompress(z)==data
 h.append(f'extern const uint8_t {n}[{len(z)}];');c.append(f'const uint8_t {n}[{len(z)}] PROGMEM={{')
 c.extend(','.join(map(str,z[i:i+28]))+(',' if i+28<len(z) else '') for i in range(0,len(z),28));c.append('};');print(n,len(z))
(base/'DashboardAssets.h').write_text('\n'.join(h+['}','']));(base/'DashboardAssets.cpp').write_text('\n'.join(c+['}','']))
