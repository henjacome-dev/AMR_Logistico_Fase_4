from pathlib import Path
from playwright.sync_api import sync_playwright,expect
root=Path(__file__).parent
html=(root/'index.html').read_text()
# The sandbox blocks private-IP browser navigation; exercise the same scripts in memory with a mocked transport.
mock="""<script>window.fetch=async(path)=>{let d;if(path==='/api/unified')d={unified:true,revision:14,model:0,version:'1.9.6-b01h1'};else if(path==='/api/line/status')d={ready:true,blocked:false,trace_retained:false,result:'idle',applied_i:0,applied_d:0,pattern:'111',ir_fresh:true,token:3,id:20,start_guard:11};else if(path==='/datos')d={filteredUS:[100,120,150],edadUS:[10,10,10],cbf_mode:1,ecoUS:['VALID','VALID','VALID'],ir_diag:{adc_on:false}};else throw Error('Unexpected '+path);return {ok:true,json:async()=>d};};</script>"""
html=html.replace('<script src="planner.js"></script>',mock+'<script src="planner.js"></script>')
for f in ['planner.js','data.js','dashboard.js','native.js','live.js']:
 s=(root/f).read_text()
 if f=='live.js':s=s.replace("const bridgeAvailable=location.protocol==='http:'&&location.hostname==='192.168.4.1';","const bridgeAvailable=true;")
 html=html.replace('<script src="'+f+'"></script>','<script>'+s+'</script>')
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']);page=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True,device_scale_factor=2);errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html)
 expect(page.locator('#bridgeBadge')).to_contain_text('AMR Unificado R14');assert page.locator('#map .node').count()==16
 page.locator('[data-node="12"]').tap();page.locator('[data-node="3"]').tap();expect(page.locator('#routeMessage')).to_contain_text('Ruta calculada');expect(page.locator('#run')).to_be_enabled();page.locator('#model').select_option('astra');expect(page.locator('#activateModel')).to_be_visible();expect(page.locator('#run')).to_be_disabled()
 page.locator('#model').select_option('factorial');expect(page.locator('#activateModel')).to_be_visible();expect(page.locator('#run')).to_be_disabled();expect(page.locator('#factorialAlpha')).to_be_visible();assert page.locator('#factorialAlpha option').count()==3
 page.locator('#speed').select_option('LOW');page.locator('#factorialAlpha').select_option('0.8');assert page.evaluate('configs.factorial.LOW.alpha')==.8;assert page.evaluate('configs.astra.LOW.alpha')==1.2
 page.get_by_role('button',name='Profile Studio',exact=True).tap();page.locator('#studioModel').select_option('factorial');page.locator('#studioSpeed').select_option('LOW');expect(page.locator('#factorialStudioAlpha')).to_have_value('0.8');page.locator('#factorialStudioAlpha').select_option('1');assert page.evaluate('configs.factorial.LOW.alpha')==1;assert not errors,errors
 print('PASS Chromium 390x844: mocked native API, tactile A*, active model mismatch, factorial selector, isolated alpha, Profile Studio, no JS errors');b.close()
