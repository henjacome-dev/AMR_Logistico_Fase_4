from playwright.sync_api import sync_playwright,expect
from pathlib import Path
import json
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1280,'height':1000}); errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 html=(Path(__file__).parent/'index.html').read_text()
 for fn in ['planner.js','data.js','dashboard.js']: html=html.replace('<script src="'+fn+'"></script>','<script>'+ (Path(__file__).parent/fn).read_text()+'</script>')
 page.set_content(html);page.get_by_role('button',name='Sensores',exact=True).click()
 assert page.locator('#irFront circle').count()==12
 assert page.locator('#irCards .irCard').count()==3
 assert page.locator('#irCards .irCard').first.inner_text().startswith('Derecho')
 assert page.locator('#irTraceCsv').is_disabled()
 d={'filteredUS':[50,100,80],'rawUS':[51,101,81],'normUS':[50,100,80],'edadUS':[10,10,10],'cbf_mode':1,'li':0,'lc':1,'ld':0,'lineaOK':True,'ir_diag':{'polarity':[1,1,1],'adc':[None,{'mv':2800,'raw':3500,'min':2700,'max':2900,'avg':2800},{'mv':100,'raw':150,'min':90,'max':110,'avg':100}],'transitions':[0,0,0],'since_ms':[5,5,5]}}
 def load(d):page.locator('#sensorFile').set_input_files({'name':'snapshot.json','mimeType':'application/json','buffer':json.dumps(d).encode()})
 load(d);expect(page.locator('#irCards')).to_contain_text('2.800 V');expect(page.locator('#irCards .irCard').last).not_to_contain_text('0.000 V');assert page.evaluate('irTrace.length')==1
 d['li']=1;d['ir_diag']['adc'][0]={'mv':3000,'raw':3900,'min':2900,'max':3100,'avg':3000};load(d);expect(page.locator('#irCards .irCard').last).to_contain_text('Operativo');expect(page.locator('#irCards .irCard').last).to_contain_text('3.000 V');assert page.evaluate('irTrace.length')==2
 page.locator('#scale').fill('50');assert page.evaluate('irTrace.length')==2
 
 page.locator('#irTraceClear').click();assert page.evaluate('irTrace.length')==0
 page.get_by_role('button',name='Navegación en vivo',exact=True).click();expect(page.locator('#irPosition')).to_have_text('Apagado');page.locator('#sample').click();page.locator('#run').click();expect(page.locator('#irPosition')).not_to_have_text('Apagado');page.locator('#stop').click();expect(page.locator('#irPosition')).to_have_text('Apagado')
 assert not errors,errors
 print('PASS: front graphic, channel cards, missing GPIO39 ADC, imported real-shaped values, activity detection, trace count, mission top view, no JS errors')
 b.close()
