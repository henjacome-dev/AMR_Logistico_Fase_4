from pathlib import Path
from playwright.sync_api import sync_playwright, expect
root=Path(__file__).parent
html=(root/'index.html').read_text()
mock='''<script>window.mlpRequests=0;window.mlpMode='valid';window.fetch=async(path,opts)=>{let d;if(path==='/api/unified')d={unified:true,revision:14,model:0,version:'1.9.6-b01h1'};else if(path==='/api/line/status')d={ready:true,blocked:false,trace_retained:false,result:'idle',applied_i:0,applied_d:0,pattern:'111',ir_fresh:true,token:3,id:20,start_guard:11};else if(path==='/datos')d={filteredUS:[100,120,150],edadUS:[10,10,10],cbf_mode:1,ecoUS:['VALID','VALID','VALID'],ir_diag:{adc_on:false}};else if(path==='/api/mlp'){window.mlpRequests++;if(opts.method!=='GET')throw Error('Unexpected method');if(mlpMode==='blocked')return {ok:false,status:409};d={model:'MLP-3-8-4',engine:0,status:'predicted',valid:true,station:'E3',color:'verde',probabilities:[.01,.02,.96,.01],r:123,g:456,b:789,c:1500,samples:10,age_ms:30,inference_us:45,parameter_bytes:272,scaler_bytes:24,heap_before_bytes:90000,heap_after_bytes:90000,min_heap_bytes:80000,sketch_bytes:1611878};if(mlpMode==='stale')Object.assign(d,{status:'stale',valid:false,station:'',probabilities:null});}else throw Error('Unexpected '+path);return {ok:true,json:async()=>d};};</script>'''
html=html.replace('<script src="planner.js"></script>',mock+'<script src="planner.js"></script>')
for f in ['planner.js','data.js','dashboard.js','native.js','live.js']:
 s=(root/f).read_text()
 if f=='live.js':s=s.replace("const bridgeAvailable=location.protocol==='http:'&&location.hostname==='192.168.4.1';","const bridgeAvailable=true;")
 html=html.replace('<script src="'+f+'"></script>','<script>'+s+'</script>')
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']);page=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True,device_scale_factor=2);errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html)
 expect(page.locator('#bridgeBadge')).to_contain_text('AMR Unificado R14');page.get_by_role('button',name='Aprendizaje',exact=True).tap();expect(page.locator('#learning')).to_be_visible();assert page.evaluate('mlpRequests')==0
 page.locator('#mlpRead').tap();expect(page.locator('#mlpStation')).to_have_text('E3 · Verde');expect(page.locator('#mlpP3')).to_have_text('96.00 %');expect(page.locator('#mlpTime')).to_have_text('45');expect(page.locator('#mlpWeights')).to_have_text('272');assert page.evaluate('mlpRequests')==1
 page.wait_for_timeout(1500);assert page.evaluate('mlpRequests')==1
 page.evaluate("mlpMode='stale'");page.locator('#mlpRead').tap();expect(page.locator('#mlpStation')).to_have_text('—');expect(page.locator('#mlpStatus')).to_contain_text('obsoleta');expect(page.locator('#mlpP3')).to_have_text('—')
 page.evaluate("mlpMode='blocked'");page.locator('#mlpRead').tap();expect(page.locator('#mlpStatus')).to_contain_text('bloqueada');assert page.evaluate('mlpRequests')==3
 page.evaluate('liveSubmitting=true');page.locator('#mlpRead').tap();expect(page.locator('#mlpStatus')).to_contain_text('detenido');assert page.evaluate('mlpRequests')==3;page.evaluate('liveSubmitting=false');page.get_by_role('button',name='Navegación en vivo',exact=True).tap();assert page.locator('#map .node').count()==16;assert not errors,errors
 print('PASS: Aprendizaje móvil, GET manual, probabilidades y métricas, sin polling, muestra obsoleta, HTTP 409, bloqueo de misión, regreso a navegación, sin errores JS');b.close()
