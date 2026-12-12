"""Exercise the actual mission UI in Chromium with delayed ACKs and no ACKs."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import json
root=Path(__file__).resolve().parent.parent
fixtures=json.loads((root/'tests/PROFILE_FIXTURES.json').read_text())
state=dict(id=0,token=8,start_guard=9,ready=True,blocked=False,result='idle',elapsed_ms=0,ir_fresh=True,pattern='111',front_fresh=True,front_mm=500,centered=False,at_node_ready=True,target_i=0,target_d=0,applied_i=0,applied_d=0,nodes=0,node_goal=1)
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox']);p=b.new_page();errors=[];p.on('pageerror',lambda e:errors.append(str(e)))
 p.evaluate('''v=>{window.slots=v[0];window.mock=v[1];window.frames=[];window.ackDelay=600;window.dropAck=false;window.stops=0;window.stopForms=[];window.dropStatus=false;window.fetch=async(path,opt)=>{if(path.startsWith('/api/nav/profile?'))return {ok:true,json:async()=>structuredClone(slots[Number(path.split('=')[1])])};if(path==='/api/route/stage'){mock.start_guard++;return {ok:true,json:async()=>({plan_id:77,guard:mock.start_guard})}}if(path==='/api/motor/stop'){stops++;stopForms.push(Object.fromEntries(opt.body));return {ok:true,json:async()=>({ok:true})}}throw Error(path)};window.WebSocket=class{constructor(){this.readyState=0;setTimeout(()=>{this.readyState=1;this.onopen?.()},5)}reply(d,t=1){setTimeout(()=>{if(this.readyState===1)this.onmessage?.({data:JSON.stringify(d)})},t)}send(m){frames.push([m,performance.now()]);let a=m.split(' ');if(m==='nav')this.reply(mock);if(a[0]==='prepare')this.reply({type:'prepared',seq:33});if(a[0]==='route'){mock={...mock,id:55,result:'running',route_phase:'follow',route_node:12,route_heading:0,route_goal:6,route_events:1};this.reply({type:'started',id:55,seq:33});}if(a[0]==='hb'){if(!dropAck)this.reply({type:'ack',id:55,seq:Number(a[3])},ackDelay);if(!dropStatus)this.reply(mock)}if(a[0]==='stop'){mock={...mock,result:'manual',route_phase:'failed',route_events:2};this.reply({type:'stopped',id:55,seq:0});this.reply(mock)}}close(){this.readyState=3;}}}''',[fixtures,state])
 p.set_content((root/'MISION.html').read_text().replace('<link href="/ui.css" rel="stylesheet"/>',''));p.wait_for_function('profile&&!loading');p.locator('#centerMs').fill('400');p.locator('#arm').check();p.wait_for_function('!document.querySelector("#start").disabled');p.locator('#start').click();p.wait_for_function('owner===55&&status.result==="running"');p.wait_for_timeout(540)
 assert p.evaluate('owner===55&&seq>=5&&ackedSeq===0&&stops===0'),'600ms delay must not trigger old 450ms timeout'
 p.wait_for_function('ackedSeq>=3');p.wait_for_timeout(450);assert p.evaluate('owner===55&&seq-ackedSeq<=8&&stops===0&&ackRtt>=550');
 p.evaluate('dropAck=true');p.wait_for_function('owner===0&&stops>=1',timeout=3000);assert p.evaluate('stopForms[0].origin==="4"&&stopForms[0].mission==="55"&&Number(stopForms[0].ack_age_ms)>=800&&Number(stopForms[0].pending)<=8&&Number(stopForms[0].ack_rtt_ms)>=550');assert p.evaluate('frames.some(x=>x[0].startsWith("stop 8 55 4 "))');
 # A non-owner mission page leaving must not send STOP.
 p.evaluate('leave("ui_hidden")');assert p.evaluate('stops===1');assert not errors,errors;b.close()
print('PASS V192 browser: 600ms ACK delay, bounded window, timeout origin and RTT metadata, idle tab does not STOP.')
