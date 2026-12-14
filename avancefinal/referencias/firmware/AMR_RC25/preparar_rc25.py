#!/usr/bin/env python3
"""Importa las tres constantes locales de RC24. No se conecta al AMR."""
import argparse
from pathlib import Path
import re
import os
HERE=Path(__file__).resolve().parent

def source_path(origin):
    path=Path(origin).expanduser().resolve()
    if path.is_file() and path.suffix.lower()=='.ino':
        return path
    for d in (path,path/'AMR_v1_10_0', path/'AMR_1_10_0_generado'/'AMR_v1_10_0'):
        ino=d/'AMR_v1_10_0.ino'
        if ino.is_file():return ino
    raise ValueError('Indica la carpeta descomprimida de RC24 o la ruta del .ino de RC24.')

def build_header(path):
    text=source_path(path).read_text(encoding='utf-8-sig')
    if not re.search(r'\bVERSION\[\]\s*=\s*"1\.10\.0-rc24-context-center"\s*;',text):
        raise ValueError('Se requiere el .ino activo de RC24. Verifica la carpeta de origen.')
    lines=['#pragma once','// Configuracion privada local. No publicar ni compartir.']
    for name in ('AP_SSID','AP_PASSWORD','OTA_PASSWORD'):
        pattern=r'^\s*static\s+(?:const|constexpr)\s+char\s+'+name+r'\[\]\s*=\s*("(?:[^"\\\r\n]|\\.)*")\s*;'
        matches=re.findall(pattern,text,flags=re.MULTILINE)
        if len(matches)!=1:raise ValueError('Constante ausente o duplicada en RC24: '+name)
        lines.append('static constexpr char '+name+'[] = '+matches[0]+';')
    return '\n'.join(lines)+'\n'

def install(source,target,check=False):
    data=build_header(source).encode('utf-8')
    if target.is_file():
        if target.read_bytes()!=data:raise ValueError('Ya existe Credenciales.h con otros valores. No se ha sobrescrito.')
        return
    if not check:
        fd=os.open(target,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
        with os.fdopen(fd,'wb') as f:f.write(data)
        if target.read_bytes()!=data:raise ValueError('No se pudo verificar la copia local.')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('origen',nargs='?',type=Path,default=HERE.parent/'AMR_1_10_0_generado')
    p.add_argument('--check',action='store_true')
    a=p.parse_args()
    fw=HERE/'AMR_v1_10_0'
    install(a.origen,fw/'Credenciales.h',a.check)
    print('Comprobacion correcta, sin escribir.' if a.check else 'Preparado para compilar en Arduino IDE: '+str(fw/'AMR_v1_10_0.ino'))
if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as e:raise SystemExit('ERROR: '+str(e))
