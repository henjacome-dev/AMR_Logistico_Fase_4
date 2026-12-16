from pathlib import Path
import re,sys
ROOT=Path(__file__).resolve().parent
if len(sys.argv)>1:p=Path(sys.argv[1].strip('"'))
else:p=Path(input('Arrastra aquí el .ino de tu firmware instalado y pulsa Enter: ').strip('"'))
if p.is_dir():
 files=list(p.rglob('AMR_v1_9_6.ino'))+list(p.rglob('AMR_v1_10_0.ino'))
 if len(files)!=1:raise SystemExit('Selecciona el archivo .ino exacto, no una carpeta con varios respaldos.')
 p=files[0]
s=p.read_text(encoding='utf-8-sig');inc=p.parent/'Credenciales.h'
if inc.is_file():s+='\n'+inc.read_text(encoding='utf-8-sig')
lines=['#pragma once','// Configuracion privada local; no compartir.']
for name in ('AP_SSID','AP_PASSWORD','OTA_PASSWORD'):
 vals=re.findall(r'(?m)^\s*static\s+(?:const|constexpr)\s+char\s+'+name+r'\[\]\s*=\s*("(?:[^"\\\r\n]|\\.)*")\s*;',s)
 if len(vals)!=1:raise SystemExit('Constante ausente o duplicada: '+name)
 lines.append('static constexpr char '+name+'[] = '+vals[0]+';')
for folder in [ROOT/'firmware'/'AMR_Unificado']:
 if folder.is_dir():
  dest=folder/'Credenciales.h';content='\n'.join(lines)+'\n'
  if dest.exists() and dest.read_text()!=content:raise SystemExit('No se sobrescribe '+str(dest))
  dest.write_text(content,encoding='utf-8')
print('Configuración local preparada. No se imprimieron claves.')
