from playwright.sync_api import sync_playwright
from pathlib import Path
import json,time
root=Path(__file__).resolve().parent.parent
state=dict(id=0,token=8,start_guard=9,ready=True,blocked=False,result='idle',elapsed_ms=0,ir_fresh=True,pattern='111',front_fresh=True,front_mm=500,centered=False,at_node_ready=True,target_i=0,target_d=0,applied_i=0,applied_d=0,samples=0,corrections=0,line_base=50,line_mode=False,nodes=0,node_goal=1,node_phase='follow_line',last_node_ms=0,hb_count=0,hb_gap_max=100,hb_age=0,hb_rejected=0,preview=dict(pattern='111',action='Posible intersección',slow=[0,0],normal40=[0,0],normal50=[0,0],safety='valido',sensor_stop=True))
messages=[];http=[];sockets=[];flags={'drop_ack':False};errors=[]
with sync_playwright() as pw:
 browser=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox']);page=browser.new_page(viewport={'width':1100,'height':1050});page.set_default_timeout(6000);page.on('pageerror',lambda e:errors.append(str(e)));page.on('dialog',lambda d:d.accept())
 page.evaluate('''s=>{window.mock=s;window.messages=[];window.http=[];window.dropAck=false;window.fetch=async(path,opt)=>{http.push(path);if(path==='/api/motor/stop'){Object.assign(mock,{result:'manual',applied_i:0,applied_d:0});return {ok:true,json:async()=>({ok:true})};}throw Error('unexpected HTTP '+path)};
 window.WebSocket=class {static OPEN=1;constructor(){this.readyState=0;setTimeout(()=>{this.readyState=1;this.onopen?.()},5)} reply(d){setTimeout(()=>{if(this.readyState===1)this.onmessage?.({data:JSON.stringify(d)})},1)} send(msg){messages.push(msg);let a=msg.split(' ');if(a[0]==='nav')this.reply({...mock});else if(a[0]==='start'){Object.assign(mock,{id:123,result:'running',line_mode:true,node_goal:3,node_phase:'exit_node',elapsed_ms:50,applied_i:25,applied_d:25,target_i:50,target_d:50,hb_count:0});this.reply({type:'started',id:123,seq:0});this.reply({...mock})}else if(a[0]==='hb'){if(dropAck)return;mock.hb_count++;this.reply({type:mock.result==='running'?'ack':'ended',id:123,seq:Number(a[3])});this.reply({...mock})}else if(a[0]==='stop'){Object.assign(mock,{result:'manual',applied_i:0,applied_d:0});this.reply({type:'stopped',id:123,seq:0});this.reply({...mock})}} close(){this.readyState=3;setTimeout(()=>this.onclose?.(),1)}};}''',state)
 html=(root/'LINEA.html').read_text().replace('<link href="/ui.css" rel="stylesheet"/>','<style>'+(root/'UI_STYLE.css').read_text()+'</style>');page.set_content(html);page.wait_for_function("document.querySelector('#mapConn').textContent==='En línea'")
 def update(**kw):page.evaluate('s=>Object.assign(mock,s)',kw)
 page.locator('#pickOrigin').click();page.locator('[data-node="3,1"]').click();page.locator('[data-node="0,0"]').click();assert 'inválido' in page.locator('#planError').inner_text();page.locator('[data-node="0,1"]').click();assert page.locator('#goal').input_value()=='3'
 page.locator('#atNode').check();page.locator('#base').select_option('50');page.locator('#duration').select_option('10000');page.locator('#arm').check();page.locator('#start').click();page.wait_for_function("document.querySelector('#mapCount').textContent==='0/3'")
 page.evaluate("window.savedNode=document.querySelector('[data-node=\"3,1\"]')")
 update(elapsed_ms=3500,pattern='010',node_phase='follow_line',applied_i=50,applied_d=50)
 page.wait_for_function("document.querySelector('#positionNote').textContent.includes('Esperando')");assert page.locator('#mapDist').inner_text()=='≈ 42,8 cm';assert page.evaluate("window.savedNode===document.querySelector('[data-node=\"3,1\"]')")
 update(nodes=1,last_node_ms=3500,elapsed_ms=4000,node_phase='exit_node',pattern='111');page.wait_for_function("document.querySelector('#mapCount').textContent==='1/3'")
 update(nodes=2,last_node_ms=5700,elapsed_ms=6300,node_phase='follow_line',pattern='010');page.wait_for_function("document.querySelector('#mapCount').textContent==='2/3'");assert page.locator('#pickOrigin').is_disabled()
 assert page.evaluate("!http.some(x=>['/api/line/status','/api/motor/heartbeat','/api/line/start'].includes(x))")
 page.locator('#quickStop').click();page.wait_for_function("document.querySelector('#mapFault').textContent.includes('STOP')");assert page.evaluate("messages.some(m=>m.startsWith('stop '))")
 # Fresh mission: no ACK => one outstanding HB, no auto restart, fallback HTTP stop.
 update(result='idle',id=0,line_mode=False,at_node_ready=True,centered=False,nodes=0,node_goal=1);page.wait_for_function("document.querySelector('#quickStatus').textContent.includes('reposo')")
 page.locator('#arm').check();page.evaluate('dropAck=true');before=page.evaluate('messages.length');page.locator('#start').click();page.wait_for_function("document.querySelector('#mapConn').textContent==='Sin conexión'");page.wait_for_timeout(1100)
 after=page.evaluate("n=>messages.slice(n)",before);assert len([x for x in after if x.startswith('hb ')])==1,after;assert len([x for x in after if x.startswith('start ')])==1,after;assert page.evaluate("http.includes('/api/motor/stop')")
 page.set_viewport_size({'width':390,'height':844});assert page.evaluate('document.documentElement.scrollWidth<=innerWidth');assert not errors,errors
 browser.close();print('PASS Chromium WS mock: route selection, start, ack, count/position, incremental SVG, STOP, no periodic HTTP, one heartbeat pending, disconnect/fallback and no restart; mobile, no JS errors.')
