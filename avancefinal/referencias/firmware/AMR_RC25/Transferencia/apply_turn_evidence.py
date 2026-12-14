from pathlib import Path
import argparse

OLD = '''struct Departure {
  uint8_t seen=0;
  bool sample(uint8_t bits, bool driven){
    if(!driven||!(bits==0||bits==1||bits==4)){seen=0;return false;}
    if(seen<2)++seen;
    return seen>=2;
  }
};'''
NEW = '''struct Departure {
  uint8_t seen=0,initial=255;
  static uint8_t side(uint8_t b){
    return (b==1||b==3)?1:(b==4||b==6)?2:0;
  }
  bool sample(uint8_t bits, bool driven){
    if(initial==255)initial=bits;
    // Evidence only: an opposite lateral pattern or an inter-line crossing.
    // Neither confirms heading; ACQUIRE remains responsible for alignment.
    const bool opposite=side(initial)!=0&&side(bits)!=0&&side(initial)!=side(bits);
    const bool crossing=bits==5&&initial!=5;
    if(!driven||!(bits==0||bits==1||bits==4||opposite||crossing)){seen=0;return false;}
    if(seen<2)++seen;
    return seen>=2;
  }
};'''
PREVIOUS = '''struct Departure {
  uint8_t seen=0,initial=255;
  bool sample(uint8_t bits, bool driven){
    if(initial==255)initial=bits;
    // 101 puede ser una transicion durante la rotacion, nunca una
    // alineacion valida. Conservar la referencia inicial y el requisito
    // de dos muestras nuevas con ambas ruedas energizadas.
    const bool crossing=bits==5&&initial!=5;
    if(!driven||!(bits==0||bits==1||bits==4||crossing)){seen=0;return false;}
    if(seen<2)++seen;
    return seen>=2;
  }
};'''
def patch(s):
    if s.count(NEW)==1:return s
    matches=[a for a in (OLD,PREVIOUS) if s.count(a)==1]
    if len(matches)!=1:raise ValueError('AdtTiming.h incompatible; no se modifico.')
    return s.replace(matches[0],NEW,1)
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path.home()/'Downloads'/'AMR_RC25');p.add_argument('--check',action='store_true');a=p.parse_args()
    f=a.root/'AMR_v1_10_0'/'AdtTiming.h';s=f.read_text(encoding='utf-8');t=patch(s)
    if t==s:print('Ya aplicado.');return
    if a.check:print('Compatible. Ningun cambio realizado.');return
    bak=f.with_name(f.name+'.bak_turn_evidence')
    if bak.exists():raise SystemExit('Ya existe respaldo; no se sobrescribira.')
    bak.write_bytes(f.read_bytes());f.write_text(t,encoding='utf-8');print('CORREGIDO. Compilar y OTA. Respaldo:',bak)
if __name__=='__main__':main()
