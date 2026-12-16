from pathlib import Path
from playwright.sync_api import sync_playwright,expect
import json
root=Path(__file__).parent
html=(root/'index.html').read_text()
for f in ['planner.js','data.js','dashboard.js']:html=html.replace('<script src="'+f+'"></script>','<script>'+(root/f).read_text()+'</script>')
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']);page=b.new_page(viewport={'width':1200,'height':920});errs=[];req=[];page.on('pageerror',lambda e:errs.append(str(e)));page.on('request',lambda r:req.append(r.url));page.set_content(html)
 def tab(name):page.get_by_role('button',name=name,exact=True).click()
 tab('Telemetría');expect(page.locator('#reset')).to_have_text('—');expect(page.locator('#rosEnable')).to_be_disabled();assert page.locator('#systemData .panel').count()==8;page.locator('#telemetry').screenshot(path='/mnt/data/Telemetria_R8.png')
 tab('Sensores');d={'filteredUS':[50,100,80],'edadUS':[10,10,10],'reset':'POWERON','reset_code':1,'memoria':90000,'memoriaMin':80000,'cpu_mhz':240,'ros_requested':False,'ros_running':False,'settle_ms':1200,'ap_attempts':1,'network_ready':True,'ap_ready_ms':1450,'fast_task_started':True,'color_task_started':True}
 page.locator('#sensorFile').set_input_files({'name':'snapshot.json','mimeType':'application/json','buffer':json.dumps(d).encode()});tab('Telemetría');expect(page.locator('#reset')).to_have_text('POWERON');expect(page.locator('#cpu')).to_have_text('240 MHz');expect(page.locator('#ready')).to_have_text('1450 ms');expect(page.locator('#rosState')).to_have_text('Desactivado');expect(page.locator('#rosEnable')).to_be_disabled()
 tab('Calibración de motores');f=page.frame_locator('#motorFrame');expect(f.get_by_role('heading',name='Seguridad y configuración')).to_be_visible();expect(f.locator('#start')).to_be_disabled();page.locator('#motorFrame').screenshot(path='/mnt/data/Motores_R8.png');page.locator('#showLoco').click();l=page.frame_locator('#locoFrame');expect(l.get_by_role('heading',name='1 · Configuración de ensayo')).to_be_visible();l.locator('#mode').select_option('kin');expect(l.locator('#kinFields')).to_be_visible();expect(l.locator('#start')).to_be_disabled();expect(l.locator('#stop')).to_be_disabled();page.locator('#locoFrame').screenshot(path='/mnt/data/Locomocion_R8.png')
 tab('Recolección de datos');c=page.frame_locator('#collectFrame');expect(c.locator('#kind')).to_be_visible();c.locator('#kind').select_option('4');expect(c.locator('#hint')).to_contain_text('200 lecturas');c.locator('#ref').fill('negro');expect(c.locator('#start')).to_be_disabled();page.locator('#collectFrame').screenshot(path='/mnt/data/Recoleccion_R8.png')
 assert not errs,errs;assert not [r for r in req if r.startswith('http')],req
 print('PASS: telemetry source mapping, visible original motor and locomotion panels, collection selection, disconnected commands disabled, no HTTP requests, no page errors');b.close()
