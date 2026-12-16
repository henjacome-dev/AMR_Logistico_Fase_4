from pathlib import Path
from playwright.sync_api import sync_playwright, expect
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
 page=b.new_page(viewport={'width':1280,'height':900}); errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 root=Path(__file__).parent; html=(root/'index.html').read_text()
 for f in ['planner.js','data.js','dashboard.js']: html=html.replace('<script src="'+f+'"></script>','<script>'+ (root/f).read_text()+'</script>')
 page.set_content(html)
 def click(id): page.locator('#'+id).click()
 def node(n): page.locator(f'[data-node="{n}"]').click()
 def route(a,b): node(a);node(b);expect(page.locator('#routeMessage')).to_contain_text('Ruta calculada')
 assert page.locator('#map .node').count()==16
 assert page.locator('#missionLive').is_visible() and page.locator('#missionLive').evaluate("e=>e.classList.contains('inactive')") and page.locator('#run').is_disabled()
 assert page.evaluate("document.querySelector('#run').parentElement === document.querySelector('#stop').parentElement")
 assert page.locator('#simulate').is_disabled() and page.locator('#blockNodes').is_disabled()
 for id in ['replanDemo','demoDistance','markObstacle','planBtn']: assert page.locator('#'+id).count()==0
 route(12,3); assert page.locator('#simulate').is_enabled()
 initial=page.evaluate('path.slice()'); click('blockNodes');assert page.locator('[data-edge]').count()==0; assert page.locator('[data-node]').count()==16
 node(initial[2]);assert page.evaluate('nodeBlocks.size')==1
 node(initial[2]);assert page.evaluate('nodeBlocks.size')==0
 node(initial[2]); assert page.evaluate('path.slice()')==initial
 click('simulate');assert page.locator('#missionLive').is_visible() and page.locator('#missionLive').evaluate("e=>e.classList.contains('inactive')");expect(page.locator('#loadingText')).to_have_text('Replanificando ruta',timeout=6000);expect(page.locator('#simStatus')).to_contain_text('Misión simulada completada',timeout=16000)
 assert page.evaluate('simReplans')>=1 and page.evaluate('robot')==3
 assert page.evaluate('traversed.every(n=>!nodeBlocks.has(n))')
 assert page.evaluate('path.slice()')==initial
 click('resetRoute');route(12,3);click('blockNodes');node(12);assert page.evaluate('nodeBlocks.size')==0;node(8);node(13);click('simulate');expect(page.locator('#simStatus')).to_contain_text('Parada anómala',timeout=6000);assert page.evaluate('anomaly')==12
 click('resetRoute');route(12,3);click('blockNodes');node(3);click('simulate');expect(page.locator('#simStatus')).to_contain_text('Parada anómala',timeout=16000);assert page.evaluate('robot')!=3
 click('resetRoute');route(12,3);click('simulate');click('stop');expect(page.locator('#simStatus')).to_contain_text('detenida');page.wait_for_timeout(800);assert page.evaluate('robot')==12
 click('manual');assert page.locator('#resetRoute').is_hidden() and page.locator('#clearManual').is_visible()
 for n in [12,8,9,10]: node(n)
 assert page.locator('#overlay').is_hidden();node(8);assert page.evaluate('path.slice()')==[12,8];node(9);node(10);click('blockNodes');node(9);click('simulate');expect(page.locator('#simStatus')).to_contain_text('Misión simulada completada',timeout=16000)
 click('clearManual');assert page.locator('#simulate').is_disabled();assert page.evaluate('nodeBlocks.size')==0
 click('sample');assert page.locator('#missionLive').is_visible() and page.locator('#missionLive').evaluate("e=>e.classList.contains('inactive')");click('run');expect(page.locator('#editPanel')).to_be_hidden();expect(page.locator('#missionLive')).to_be_visible();assert not page.locator('#missionLive').evaluate("e=>e.classList.contains('inactive')");click('stop');expect(page.locator('#editPanel')).to_be_visible();expect(page.locator('#missionLive')).to_be_visible();assert page.locator('#missionLive').evaluate("e=>e.classList.contains('inactive')");expect(page.locator('#action')).to_have_text('Apagado')
 page.get_by_role('button',name='Profile Studio',exact=True).click();assert page.locator('#matrix tbody tr').count()==5
 page.get_by_role('button',name='Sensores',exact=True).click();page.locator('#scale').fill('50');assert '50 cm' in page.locator('#scaleLabel').inner_text()
 assert not errors, errors
 print('PASS: route selection, 16 node controls, toggling, A* reroute, no path, STOP, manual route, replay, Studio and radar; no JS errors')
 b.close()
