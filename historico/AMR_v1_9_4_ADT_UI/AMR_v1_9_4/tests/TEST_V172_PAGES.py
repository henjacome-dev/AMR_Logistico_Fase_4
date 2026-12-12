from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parent.parent
pages=['PANEL.html','LINEA.html','LOCOMOCION.html','MOTORES.html','CALIBRACION.html']
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
 for file in pages:
  page=b.new_page(viewport={'width':1100,'height':850});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
  page.evaluate("window.fetch=async()=>({ok:false,status:503,json:async()=>({})})")
  page.set_content((root/file).read_text().replace('<link href="/ui.css" rel="stylesheet"/>','<style>'+ (root/'UI_STYLE.css').read_text()+'</style>'));page.add_style_tag(content=(root/'UI_STYLE.css').read_text());page.wait_for_timeout(350)
  assert page.locator('.amrnav a').count()==5
  assert page.evaluate('getComputedStyle(document.body).backgroundColor')=='rgb(12, 17, 25)'
  assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'),file
  if file=='PANEL.html':page.screenshot(path='AMR_v1_7_2_Sensors_preview.png',full_page=True)
  page.set_viewport_size({'width':390,'height':844});page.wait_for_timeout(100)
  assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'),(file,page.evaluate('document.documentElement.scrollWidth'))
  assert page.locator('.amrnav a[aria-current=page]').count()==1
  assert not errors,(file,errors)
  page.close()
 b.close();print('PASS 5 paneles: CSS inyectado, menú, estado sin telemetría y ancho desktop/móvil; sin excepciones JS.')
