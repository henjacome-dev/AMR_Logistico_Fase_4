from pathlib import Path
from playwright.sync_api import sync_playwright,expect
import json
root=Path(__file__).parent
html=(root/'index.html').read_text()
for f in ['planner.js','data.js','dashboard.js']:html=html.replace('<script src="'+f+'"></script>','<script>'+(root/f).read_text()+'</script>')
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']);page=b.new_page(viewport={'width':1280,'height':1000});errs=[];page.on('pageerror',lambda e:errs.append(str(e)));page.set_content(html);page.get_by_role('button',name='Sensores',exact=True).click()
 expect(page.locator('#colorEstado')).to_have_text('Sin lectura vigente');assert page.locator('#aciCsv').is_disabled();assert page.locator('#aciSwatch').get_attribute('fill')=='#68788b'
 page.locator('#tcsPanel').screenshot(path='/mnt/data/TCS34725_R7.png')
 d={'filteredUS':[50,100,80],'colorOK':True,'edadColor':10,'r':1250,'g':150,'b':120,'c':1600,'profile_token':1,'aci':{'fresh':True,'accepted':True,'class':'rojo','regime':1,'score':.8,'candidate':'rojo','distance':.01,'radius':.05,'corrected':[1100,130,100],'chroma':[.827,.098,.075],'light':.4,'status':'accepted','sample_mode':1,'sample_ms':12}}
 def load():page.locator('#sensorFile').set_input_files({'name':'snapshot.json','mimeType':'application/json','buffer':json.dumps(d).encode()})
 load();expect(page.locator('#colorNombre')).to_have_text('rojo');expect(page.locator('#aciScore')).to_have_text('80.0 %');expect(page.locator('#aciR')).to_have_text('1100.00');assert page.locator('#aciSwatch').get_attribute('fill')=='#dc2626';assert page.locator('#aciLed').get_attribute('fill')=='#fbbf24';assert page.evaluate('aciHistory.length')==1
 d['g']=151;load();expect(page.locator('#colorEstado')).to_contain_text('Operativo');assert page.locator('#aciLed').get_attribute('fill')=='#86efac';assert page.evaluate('aciHistory.length')==2
 page.locator('#scale').fill('100');assert page.evaluate('aciHistory.length')==2
 d['aci']['accepted']=False;load();expect(page.locator('#colorNombre')).to_have_text('desconocido');assert page.locator('#aciSwatch').get_attribute('fill')=='#68788b'
 d['colorOK']=False;load();expect(page.locator('#r')).to_have_text('—');expect(page.locator('#colorEstado')).to_have_text('Sin lectura vigente')
 page.locator('#aciClear').click();assert page.evaluate('aciHistory.length')==0;assert page.locator('#aciCsv').is_disabled();assert not errs,errs
 b.close();print('PASS: TCS graphic, raw and ACI values, change detection, no fake classification, stale data, trace, reset, no JS errors')
