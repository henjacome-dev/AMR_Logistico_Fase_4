# AMR V1.9.5 — Communications / ADT baseline

Versión candidata experimental, derivada directamente de `AMR_v1_9_4_ADT_UI.zip`. No modifica MotorBench.h, MissionRoute.h, pines, sensores, PWM de giro, lógica ADT, credenciales, política de seguridad, ni formato NVS (namespace `navprofiles180`, esquema 17901).

## Motivo

Misiones 1287999090, 1243621901, 3349522078 y 1078058444: `lease_lost` a 30769, 30819, 30759 y 12759 ms respectivamente; edad final de concesión 505, 502, 504 y 502 ms. No fueron fallos de readquisición IR. Los máximos acumulados observados fueron WS 937490 us, HTTP 422948 us, loop 953211 us. No permiten atribuir cada fallo a una operación concreta. El caso 1078058444 también confirma una salida real desde 011 con 42/30 % (690 ms hasta 010, 790 ms hasta terminar ADT).

## Cambios

- WebServer HTTP tiene su propia tarea `amr_http` (core 0, prioridad 1, pila 8192 B). La recepción HTTP no ocupa el loop WS/OTA. Un mutex de aplicación serializa handlers y loop, incluidas las operaciones de inicio y STOP. Durante una concesión WS activa o preparación, los handlers HTTP auxiliares se rechazan (409; 503 si no se obtiene el mutex), liberando el mutex antes de responder. `/api/motor/stop` conserva su excepción y puerto 80. El servidor HTTP sigue siendo síncrono en su propia tarea; STOP HTTP puede esperar por la operación WS en curso; se conserva el STOP WS y el corte físico. Si falla la creación del worker, no se autoriza movimiento; recuperar por OTA o USB y revisar Serial.
- No se procesa OTA durante navegación WS ni preparación. Detener el robot antes de subir una versión. No se aceptan nuevos handshakes WS en esa ventana: se procesan clientes existentes; cerrar otras pestañas antes de iniciar. Se desactiva el Ping/Pong periódico de la biblioteca, no el heartbeat aplicativo ni la respuesta a pings entrantes.
- `AmrWebSocket.h`: en el WS local sin TLS, las tramas de texto de aplicación usan un único `lwip_send(..., MSG_DONTWAIT)` con trama RFC6455 contigua y buffer fijo de 5124 B. No hay bucle de espera/reintento de `WiFiClient::write` para estos mensajes. Si no se enviaron bytes por EAGAIN/EWOULDBLOCK/EINTR se descarta la trama; ACK posterior acumulativo/telemetría posterior pueden restablecer la información. Un envío parcial o error fatal cierra el transporte, sin reutilizar una trama incompleta; nunca se renueva la concesión en nombre del cliente. Handshake, recepción y control protocolario siguen utilizando Links2004 WebSockets, que todavía puede bloquear; no se afirma una cota temporal estricta de toda la pila de red.
- Prioridad de ACK y telemetría de ruta coalescida cada 500 ms (antes 400); envío auxiliar solo con heartbeat reciente <=60 ms o al detenerse. Dashboard misión: timer 25 ms, actualizaciones de controles a 150 ms, invalidación de estado recibido tras desconexión, rearmado manual obligatorio. HB aplicativo 95 ms, timeout ACK 800 ms, status 1500 ms, RX 2500 ms y watchdog motor 500 ms siguen intactos. El navegador puede perder conexión y el robot debe detenerse; no hay reanudación automática.
- `/api/runtime`: nuevos campos `http_worker`, `http_busy_rejects`, `session_id`, `session_http_deferred`, `session_ws_us_max`, `session_ws_max_at_ms`, `session_ack_us_max`, `session_ack_max_at_ms`, `session_status_us_max`, `session_status_max_at_ms`, `session_slow_count`, `session_last_slow_op`, `session_last_slow_us`, `session_last_slow_at_ms`. Se reinician las métricas de sesión al comenzar una nueva concesión. `*_at_ms` es el instante de finalización de la operación relativo al comienzo de la concesión; `last_slow_op`: 0 poll WS, 1 envío ACK, 2 envío status, 255 sin bloqueos >=100 ms. Los conteos de operaciones lentas pueden incluir una operación anidada; no son conteos de fallos independientes. Los máximos antiguos siguen acumulativos. Consultar runtime después de detenerse, antes de una nueva misión o reinicio.

## Perfiles de fábrica

Se consolida el perfil MEDIUM 35 % (slot 2, P03.json) con los tres cambios de la revisión experimental 4, exclusivamente en **Cruce I/D**:

| IR físico I/C/D | I % | D % |
|---|---:|---:|
| 100 | 35 | 50 |
| 110 | 35 | 48 |
| 010 | 35 | 35 |
| 011 | 42 | 30 |
| 001 | 42 | 30 |

`follow`, `recover`, impulsos y otros parámetros quedan como V1.9.4. CONTROL 25 %, LOW 30 %, HIGH 40 % y perfil experimental restante no cambian: no hay evidencia de ajustes adicionales verificados para ellos en esta etapa. Fábrica MEDIUM es revisión 1 si no hay perfil persistido. No se confunde la revisión numérica del perfil con los valores calibrados.

NVS se conserva. Si un MEDIUM persistido pertenece exactamente a la línea de fábrica anterior (todos los demás campos iguales, valores conocidos 45/48 para cross3D, 45/42 para cross4I y 40/42 para cross6I), se actualizan esos tres campos **en RAM** al cargar, con nueva revisión y checksum. No se escribe ni borra flash al arrancar. Las personalizaciones ajenas a esa línea no se alteran. Para consolidar la migración, verificar los cinco pares y pulsar Guardar en ESP32 si procede. Si hay un perfil personalizado distinto, exportarlo antes de restaurar fábrica MEDIUM o ajustar únicamente esos tres campos. La revisión activa puede ser distinta de 4.

## Instalación

1. Exportar perfiles actuales desde Profile Studio, conservar el ZIP de V1.9.4 como reversión. Detener el robot, cortar alimentación de motores mientras se instala, mantener alimentación estable del ESP32. No borrar NVS.
2. Descomprimir y abrir `AMR_v1_9_5/AMR_v1_9_5.ino`. Usar el mismo ESP32 clásico, placa, particiones y librerías de la compilación anterior. El adaptador usa `WebSocketsServerCore`, `_clients`, `WiFiClient::fd()` y `lwip_send`; comprobar compatibilidad con la versión de Links2004 WebSockets/Arduino-ESP32 instalada. No hay dependencia nueva externa. No se incluye binario ni se ha compilado con el SDK ESP32 en este entorno.
3. Compilar en Arduino IDE y subir OTA por el puerto de red habitual con el robot detenido (o USB). No alimentar VIN y USB simultáneamente si la instalación no tiene aislamiento apropiado.
4. Tras reiniciar, confirmar versión 1.9.5 en `/api/boot` y `http_worker:true` en `/api/runtime`. Recargar el navegador. Revisar MEDIUM en Profile Studio, incluyendo la matriz Cruce. No restaurar otros perfiles innecesariamente.

## Validación física — ADT.06.4

Primero con ruedas elevadas y corte físico accesible: verificar que STOP y pérdida de enlace detienen el movimiento (no rearmar automáticamente). Luego pista cerrada y despejada, sin personas ni animales, supervisión presencial y corte físico accesible. SOLO IR no detecta obstáculos. No probar con obstáculos en esta política.

Repetir exactamente una vez la ruta A4 → B4 → B3 → B2 → C2 → C1 → D1, HEX `376598c`, orientación sur, extensión exterior 8 cm, ruta personalizada, perfil MEDIUM, ADT experimental, ensayo de un giro desmarcado, política SOLO IR confirmada. Centrado exterior 525 ms, interior 742 ms, giro izquierdo 600 ms, derecho 610 ms, PWM giro 50/50, pausa 500 ms, readquisición 1500 ms, estabilidad 010 de 100 ms y 3 muestras, corrección híbrida 0. No variar los demás parámetros.

Criterio inicial: `line_junction`, destino D1, cuatro giros completos, `failure:null`, sin `lease_lost`. Verificar físicamente llegada, no solo conteo; exportar JSON y `/api/runtime` del mismo `session_id` antes de repetir. Si se reproduce `lease_lost`, detener y enviar ambos JSON. No aumentar el watchdog. Tres misiones consecutivas correctas constituirán evidencia inicial de estabilidad, no garantía estadística ni validación de navegación con obstáculos. El buffer de eventos conserva el límite previo 192; si `events_truncated:true`, el resultado terminal sigue registrado pero la traza intermedia puede estar incompleta.

## Pruebas

`python tests/run_v195.py` ejecuta regresiones C++ host y Python/Chromium, más pruebas de migración, framing/envío y admisión HTTP. Ver `tests/RESULTS_V195.txt`. No sustituyen compilación ESP32, pruebas de FreeRTOS/lwIP reales ni validación física. La causa raíz exacta del fallo previo no está confirmada; la arquitectura elimina dos vías plausibles de bloqueo, pero conserva riesgos de red de la biblioteca de recepción y del enlace Wi-Fi.

Referencias de implementación: Links2004 `arduinoWebSockets/src/WebSocketsServer.h`, `WebSocketsServer.cpp`, `WebSockets.cpp`; Espressif `arduino-esp32/libraries/Network/src/NetworkClient.h` y `NetworkClient.cpp` (API socket y escritura síncrona). No se ha modificado ni redistribuido el código de esas bibliotecas.
