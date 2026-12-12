from pathlib import Path
import re,gzip,threading,base64,urllib.request
from http.server import ThreadingHTTPServer,BaseHTTPRequestHandler
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parent.parent
assets={'/':('PAGE','PANEL.html'),'/linea':('LINE_PAGE','LINEA.html'),'/navegacion':('LINE_PAGE','LINEA.html'),'/locomocion':('LOC_PAGE','LOCOMOCION.html'),'/motores':('MOTOR_PAGE','MOTORES.html'),'/calibracion':('CAL_PAGE','CALIBRACION.html'),'/mision':('MISSION_PAGE','MISION.html'),'/ui.css':('UI_STYLE','UI_STYLE.css')}
header=(root/'WebAssets.h').read_text();data={}
for route,(name,file) in assets.items():
 m=re.search(r'\b'+name+r'_GZ\[\] PROGMEM = \{(.*?)\};',header,re.S);assert m,name
 packed=bytes(map(int,re.findall(r'\d+',m[1])));assert gzip.decompress(packed)==(root/file).read_bytes();data[route]=packed
class Handler(BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_GET(self):
  if self.path not in data:self.send_error(503);return
  b=data[self.path];self.send_response(200);self.send_header('Content-Type',('text/css' if self.path=='/ui.css' else 'text/html')+'; charset=utf-8');self.send_header('Content-Encoding','gzip');self.send_header('Content-Length',str(len(b)));self.end_headers();self.wfile.write(b)
srv=ThreadingHTTPServer(('127.0.0.1',0),Handler);threading.Thread(target=srv.serve_forever,daemon=True).start()
try:
 with sync_playwright() as pw:
  b=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
  for route in assets:
   if route=='/ui.css':continue
   page=b.new_page(viewport={'width':1100,'height':850});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
   # The Chromium sandbox blocks local navigation in this environment. Check HTTP bytes
   # with urllib and decode those same bytes in Chromium (DecompressionStream).
   with urllib.request.urlopen(f'http://127.0.0.1:{srv.server_port}{route}') as r:
    assert r.headers['Content-Encoding']=='gzip';packed=r.read();assert packed==data[route]
   with urllib.request.urlopen(f'http://127.0.0.1:{srv.server_port}/ui.css') as r:
    assert r.headers['Content-Encoding']=='gzip';style=r.read();assert style==data['/ui.css']
   decode='async b64=>{const bytes=Uint8Array.from(atob(b64),c=>c.charCodeAt(0));return await new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream("gzip"))).text()}'
   html=page.evaluate(decode,base64.b64encode(packed).decode());css=page.evaluate(decode,base64.b64encode(style).decode());assert html.encode()==gzip.decompress(packed);assert css.encode()==gzip.decompress(style)
   page.evaluate('window.fetch=async()=>({ok:false,status:503,json:async()=>({})})');page.set_content(html.replace('<link href="/ui.css" rel="stylesheet"/>','<style>'+css+'</style>'));page.add_style_tag(content=css)
   assert (page.locator('.amrnav a').count()==5 if route!='/mision' else page.locator('nav a').count()==3);assert page.evaluate('getComputedStyle(document.body).backgroundColor')=='rgb(12, 17, 25)';assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
   page.set_viewport_size({'width':390,'height':844});page.wait_for_timeout(100);assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'),route;assert not errors,(route,errors);page.close()
  b.close()
finally:srv.shutdown()
print('PASS GZIP: exact byte roundtrip for 7 assets; local Python HTTP response bytes verified with urllib; Chromium DecompressionStream decode and desktop/mobile rendering, no JS errors. Direct Chromium HTTP navigation blocked by environment; not ESP32 HTTP test.')
