"""Python 3.10+, g++ C++17. No Wi-Fi, no Arduino ni hardware."""
from pathlib import Path
import tempfile,subprocess,sys,os
sys.dont_write_bytecode=True
import cli_fixture
root=Path(__file__).resolve().parent
fw=root.parent/'AMR_v1_10_0'
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    for source in sorted(root.glob('TEST_V19?_CPP.cpp'))+[root/'test_rc25.cpp',root/'test_transferencia.cpp',root/'comparar_rampa.cpp',cli_fixture.fixture(folder)]:
        exe=folder/(source.stem+('.exe' if os.name=='nt' else ''))
        subprocess.run(['g++','-std=c++17','-I'+str(root/'stubs'),'-I'+str(fw),str(source),str(root/'host.cpp'),'-o',str(exe)],check=True)
        if source.name=='http.cpp':cli_fixture.check(exe)
        else:subprocess.run([str(exe)],check=True)
    cli=root.parent/'Windows/mission_v110_rc25.py'
    def preview(args,expected):
        p=subprocess.run([sys.executable,'-B',str(cli),*args.split(),'--preview'],text=True,capture_output=True)
        assert p.returncode==expected,(p.stdout,p.stderr)
    for cmd in ['A4 B2 --heading W --interior --medir-centro','D4 C3 --heading W --interior --medir-giro',
                'A4 D2 --heading W --interior --auto-replan --stop-mm 120','A4 A1 --heading W --interior --linea original']:
        preview(cmd,0)
    for cmd in ['A4 A1 --heading W --interior --medir-giro','A4 B2 --heading W --interior --medir-centro --medir-giro',
                'A4 B2 --heading W --interior --medir-giro --vmax HIGH','A4 D2 --heading W --interior --medir-giro',
                'A4 B2 --heading W --interior --giro-i-ms 2000']:
        preview(cmd,2)
    preview('A4 D2 --heading W --interior --vmax HIGH --auto-replan --centro-paso-ms 550 --giro-i-ms 600 --giro-d-ms 600 --linea suave',0)
    preview('A4 D2 --heading W --interior --vmax HIGH --stop-mm 200',2)
    print('PASS TRANSFERENCIA: preview HIGH 550/600/600 con CBF por defecto y rechazo 200 en ruta')
    print('PASS RC25: 9 previsualizaciones sin conexion, incluidas 5 opciones rechazadas')
