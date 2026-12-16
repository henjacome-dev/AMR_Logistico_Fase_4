from pathlib import Path
from playwright.sync_api import sync_playwright,expect
root=Path(__file__).parent
html=(root/'index.html').read_text()
for f in ['planner.js','data.js','dashboard.js','native.js','live.js']:html=html.replace('<script src="'+f+'"></script>','<script>'+ (root/f).read_text()+'</script>')
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']);page=b.new_page();errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html)
 assert page.locator('#map .node').count()==16
 page.locator('[data-node="12"]').click();page.locator('[data-node="3"]').click();expect(page.locator('#routeMessage')).to_contain_text('Ruta calculada')
 initial=page.evaluate('path.slice()');page.locator('#blockNodes').click();page.locator(f'[data-node="{initial[2]}"]').click();page.locator('#simulate').click();expect(page.locator('#simStatus')).to_contain_text('Misión simulada completada',timeout=18000);assert page.evaluate('simReplans')>=1
 page.get_by_role('button',name='Profile Studio',exact=True).click();page.locator('#studioModel').select_option('v110');assert page.locator('#matrix tbody tr').count()==5
 assert page.evaluate('configs.v110.HIGH.alpha')==1.2;assert page.evaluate('Object.keys(matrixStore.v110.HIGH).length')==90
 page.locator('#matrix tbody tr').nth(2).locator('input[type=number]').first.fill('38');assert page.evaluate('matrixStore.v110.HIGH.follow2I')==38;assert page.evaluate('matrixStore.v1.HIGH.follow2I')==40
 page.locator('#studioReset').click();assert page.evaluate('matrixStore.v110.HIGH.follow2I')==40
 page.locator('#studioModel').select_option('astra');assert page.evaluate('configs.astra.HIGH.stopMm')==120
 page.get_by_role('button',name='Sensores',exact=True).click();expect(page.locator('#irFront')).to_be_visible();assert not errors,errors
 print('PASS: A* real, replan, 3 perfiles x 3 modelos, aislamiento, restauración, sensores, sin errores JS');b.close()
