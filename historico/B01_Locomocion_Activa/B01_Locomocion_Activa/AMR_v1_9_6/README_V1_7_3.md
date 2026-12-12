# V1.7.3 — Navigation Reliability

Base: V1.7.2 Unified Dashboard. Se conservan sus cinco paneles, CSS común, estimación y mapa. No cambia LineFollower.h, MotorBench.h, MotorModel.h, Locomotion.h ni MicroROS_AP.h. No se añade ninguna biblioteca. No se ha compilado para ESP32; pruebas host y Chromium con WebSocket/fetch simulados, no transporte TCP real.

## Cambios
- Rearme de NodeTracker: después de 150 ms desde entrada, tres muestras IR nuevas consecutivas TRACK (001/010/011/100/110). 111, 000, 101 reinician la racha. No cuenta muestras repetidas. Conserva confirmación de 111, timeout 1500 ms, exclusión del nodo inicial y paradas.
- /linea y /navegacion: WS puerto 81. Mensajes ASCII acotados: `nav` (estado pasivo en reposo), `start TOKEN GUARD BASE DURACION_MS NODOS AT_NODE` (armado explícito de interfaz), `hb TOKEN ID SEQ`, `stop TOKEN`. Start comparte las barreras de seguridad HTTP anteriores. Renovación exige misma conexión propietaria, token, ID y secuencia estrictamente creciente. MotorBench verifica el plazo local antes de renovar. El navegador mantiene una sola renovación pendiente. No hay reinicio automático al reconectar. Al ocultar/cerrar página se solicita STOP y se cierra WS. STOP HTTP de respaldo; watchdog local 500 ms. STOP HTTP y API de mantenimiento se conservan. Los clientes históricos HTTP de navegación siguen disponibles cuando no hay misión WS.
- Heartbeat objetivo 100 ms; telemetría de misión al aceptar un heartbeat si han transcurrido >=200 ms desde última telemetría; estado en reposo cada 400 ms. ACK pequeño antes del estado; no se realiza polling HTTP periódico en navegación. Las confirmaciones de estado son independientes de la autorización de movimiento. Si la conexión se cae, el propietario pierde su misión; si la caída no se detecta inmediatamente, el watchdog local sigue protegiendo. Los intervalos reales pueden variar. No se puede priorizar tráfico ya encolado dentro de TCP ni garantizar ausencia de bloqueos HTTP.
- Durante navegación WS se rechazan páginas HTML y diagnósticos grandes, CSV, trazas y telemetría HTTP redundante; STOP y OTA permanecen disponibles. Se atiende wsServer.loop antes y después de server.handleClient. No se separan los servidores en nuevos núcleos/tareas. micro-ROS no cambia en esta versión.
- Mapa incremental: cuadrícula y SVG se reconstruyen al cambiar ruta, no con cada actualización. Se modifican atributos del marcador, nodos y recorrido. Diagnóstico desplegable: RTT de ACK, máximo, renovaciones aceptadas ESP32, máximo intervalo entre renovaciones aceptadas, edad del último heartbeat durante marcha, rechazos y errores locales.
- Unifica los dos buffers estáticos de dashboard de 5120 bytes; ambos servidores ya se atienden en el mismo loop. Ahorro nominal de 5120 bytes de almacenamiento estático respecto a V1.7.2 (sin incluir otros cambios); no es una medición de heap ni de RAM compilada. Se mantienen trazas de 1024 muestras. GZIP/minificación y micro-ROS bajo demanda quedan para versiones posteriores.

## Instalación y seguridad
Abrir AMR_v1_7_3.ino con la misma placa y partición OTA. Desconectar VM para compilar y actualizar. Abrir http://192.168.4.1/navegacion con Wi-Fi del robot, recargar sin caché, comprobar V1.7.3. Antes de pista, con ruedas suspendidas: verificar arranque 010/111, STOP WS, respaldo HTTP, pérdida del canal, watchdog local (500 ms) y ausencia de rearranque. Solo después, prueba supervisada de 1, 2 y 3 nodos; área libre, corte VM accesible, mantener pantalla visible, una pestaña. Registrar conteo, salida, resultado, intervalo máximo de heartbeat y RTT. No utilizar desconexión deliberada con ruedas en el suelo. Si hay pérdida de enlace, desconectar físicamente VM si persiste movimiento. La posición es una estimación, no odometría medida.

## Pruebas reproducibles
Desde el directorio del sketch, Linux con g++ y los stubs incluidos:
```
for f in tests/TEST_V173_CPP.cpp tests/TEST_V170_CPP.cpp tests/TEST_V163_CPP.txt tests/TEST_V157_CPP.txt; do
  g++ -std=c++17 -I. -Itests/stubs -x c++ "$f" -o /tmp/amr_test && /tmp/amr_test || exit 1
done
python tests/TEST_V173_BROWSER.py
```
El test de Chromium utiliza Playwright, /usr/bin/chromium y un mock JavaScript de WebSocket/fetch. No valida la biblioteca WebSocketsServer ni la red física. Los archivos de pruebas anteriores conservan sus resultados históricos y los fixtures HTTP antiguos no representan la interfaz de navegación actual. La versión V1.7.3 aún requiere compilación Arduino y validación física.
