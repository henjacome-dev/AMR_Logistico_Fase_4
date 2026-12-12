from pathlib import Path
import subprocess,tempfile,sys
root=Path(__file__).resolve().parent.parent
cpp=['TEST_V178_HF1_CPP.cpp','TEST_V178_CPP.cpp','TEST_V177_CONTEXT.cpp','TEST_V177_CPP.cpp','TEST_V177_LAUNCH.cpp','TEST_V175_CPP.cpp','TEST_V174_CPP.cpp','TEST_V157_CPP.txt','TEST_V179_CPP.cpp','TEST_V180_CPP.cpp','TEST_V181_CPP.cpp','TEST_V182_CPP.cpp','TEST_V183_CPP.cpp','TEST_V184_CPP.cpp','TEST_V185_CPP.cpp','TEST_V186_CPP.cpp','TEST_V187_CPP.cpp','TEST_V188_CPP.cpp','TEST_V189_CPP.cpp','TEST_V190_CPP.cpp','TEST_V191_CPP.cpp','TEST_V192_CPP.cpp','TEST_V193_CPP.cpp','TEST_V194_CPP.cpp','TEST_V195_CPP.cpp','TEST_V196_CPP.cpp']
py=['TEST_V179_API.py','TEST_V175_CSV.py','TEST_V176_SENSORS.py','TEST_V179_BROWSER.py','TEST_V174_GZIP.py','TEST_V175_WIRE.py','TEST_V180_BROWSER.py','TEST_V181_ACQUISITION.py','TEST_V187_BROWSER.py','TEST_V192_BROWSER.py','TEST_V194_BROWSER.py','TEST_V194_LINE_BROWSER.py','TEST_V195_GUARD.py','TEST_V195_TX.py','TEST_V196_BROWSER.py','TEST_V196_ENDPOINT.py']
subprocess.run([sys.executable,'tests/replay_v191.py'],cwd=root,check=True)
with tempfile.TemporaryDirectory() as d:
 for f in cpp:
  print('===',f,flush=True);subprocess.run(['g++','-std=c++17','-I.','-Itests/stubs','-x','c++','tests/'+f,'-o',d+'/test'],cwd=root,check=True);subprocess.run([d+'/test'],check=True)
for f in py:
 print('===',f,flush=True);subprocess.run([sys.executable,'tests/'+f],cwd=root,check=True)
print('PASS: 42 suites (26 C++ + 16 Python). ESP32 compilation/physical tests not performed.')
