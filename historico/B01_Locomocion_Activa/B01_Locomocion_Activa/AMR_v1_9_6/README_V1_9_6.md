# AMR V1.9.6 — Diagnóstico correlacionado de comunicaciones / ADT

Candidata experimental derivada de `AMR_v1_9_5_Communications_ADT.zip`. La V1.9.5 completó dos rutas (28,289 y 39,781 s); la misión 3264072271 terminó por `lease_lost` a los 24913 ms con antigüedad final de 506 ms, pese a un máximo WS de sesión de 3075 us y cero operaciones lentas instrumentadas. Esta revisión investiga el fallo residual; no se afirma que lo elimine.

## Cambios

- `NavWire.h`: diagnóstico por concesión, últimos 64 registros de recepción de heartbeat y fallos ACK (anillo, con total acumulado), secuencia, tiempo y resultado. Registra HB válidos/rechazados del propietario, HB malformado del mismo cliente y ACK enviados correctamente al socket o fallidos. No cuenta tráfico arbitrario de otros clientes. Se conserva después de finalizar, se reinicia al comenzar una nueva concesión. Los HB tardíos pueden aparecer tras el instante terminal; nunca renuevan una misión vencida.
- `AMR_v1_9_6.ino`: mide intervalo entre comienzos de polls WebSocket, espera efectiva de `appMutex` y marcas temporales de máximos. La medición de mutex comienza antes de `xSemaphoreTake`. El intervalo del poll puede incluir planificación, mutex, OTA u otro trabajo; no es latencia pura de TCP. Los máximos se congelan al observar la parada (pueden incluir el ciclo final que la detecta). El tiempo terminal real proviene del estado del motor; `observed_stop_ms` es el instante posterior de observación por el loop. `terminal_lease_age_ms` procede de la captura de fallo de ruta; cero si no hay captura. Los tiempos de red se expresan desde la concesión y los del motor desde el comienzo de movimiento; pueden diferir algunos ms.
- `MISION.html`: mide irregularidad del timer, intervalo de llamadas exitosas a `WebSocket.send`, `bufferedAmount`, RTT de ACK aplicativo, ventana llena, error de envío y cierre. Historial de los últimos 128 eventos en RAM de la pestaña; no se realiza almacenamiento síncrono ni se emiten frames adicionales durante la misión. `send` significa aceptación por la API del navegador, no entrega de paquete TCP. RTT de ACK incluye planificación, red y aplicación; no se mide RTT TCP puro, retransmisiones ni RSSI por paquete. El contador ACK del navegador cuenta ACK válidos procesados, no necesariamente todos los números de secuencia si un ACK posterior acumulativo los cubre. Los relojes ESP32 y navegador son independientes: correlacionar por id y secuencia, no por igualdad exacta de tiempos.
- Al exportar misión, se anexan `ui_comms`, `esp_comms` y `runtime` (solo si ID coincide). Si falla una consulta, se conserva el registro de misión y se indica `esp_comms_error` o `runtime_error`. Si se recarga la pestaña o se inicia otra misión se pierde la traza del cliente anterior; `ui_comms:null` indica ausencia/no coincidencia. El registro ESP32 se conserva hasta otra concesión o reinicio. Exportar antes de repetir, recargar o reiniciar. Diagnósticos auxiliares disponibles únicamente al detenerse.
- `/api/comms/log?id=<id>`: JSON con últimos 64 registros `[ms,seq,outcome]`; 0 aceptado, 1 token inválido, 2 propietario/secuencia inválidos, 3 motor rechazó renovación, 4 malformado, 5 ACK fallido. Los fallos ACK son registros adicionales, no recepciones nuevas. `ack_sent` solo confirma aceptación local por socket, no recepción por navegador.
- `/api/runtime`: conserva campos V1.9.5 y añade `session_poll_gap_us_max`, `session_poll_gap_at_ms`, `session_mutex_wait_us_max`, `session_mutex_wait_at_ms`, `session_hb_received`, `session_hb_denied`, `session_ack_sent`, `session_ack_failed`, `session_last_hb_seq`, `session_terminal_ms`, `session_terminal_lease_age_ms`, `session_stop_observed_ms`, `route_event_cap`. Se utiliza el buffer compartido existente protegido por mutex para el JSON.
- `MissionRoute.h`: capacidad de eventos 192 → 512 (+320 × sizeof(Event), típicamente 5120 B). Sigue siendo limitada; conserva último resultado si se trunca. La exportación existente en páginas de 24 continúa funcionando.

## Invariantes

MotorBench.h, NavProfile.h, ProfileStore.h, MotorModel.h, Locomotion.h, LineFollower.h, NodeTracker.h y todos los perfiles de fábrica permanecen idénticos a V1.9.5. NVS, esquema 17901, migración no destructiva, watchdog 500 ms, HB 95 ms, STOP, validación de token/propietario/secuencia y política de no reanudación se conservan. La arquitectura HTTP/WS y el envío no bloqueante V1.9.5 permanecen. No se introduce heartbeat autónomo ni prórroga. La causa raíz del fallo residual no está confirmada. Esta versión añade instrumentación, no una reparación confirmada de la pérdida de paquetes o bloqueo del cliente.

| IR físico | PWM I/D Cruce MEDIUM |
|---|---|
| 100 | 35/50 |
| 110 | 35/48 |
| 010 | 35/35 |
| 011 | 42/30 |
| 001 | 42/30 |

## Instalación y ADT.06.7

1. Conservar V1.9.5 como respaldo; exportar perfiles si procede. Motores desenergizados durante la carga; usar misma placa, particiones y dependencias. No borrar NVS. Abrir `AMR_v1_9_6.ino` y cargar por OTA habitual. Confirmar `/api/boot` versión 1.9.6; recargar dashboard **antes** de iniciar. Verificar `/api/runtime` con `route_event_cap:512` y `http_worker:true`.
2. Con ruedas elevadas y corte físico accesible, verificar STOP y caducidad al interrumpir enlace. No debe reanudarse al reconectar. Verificar que MEDIUM conserva la matriz anterior. No iniciar ensayos físicos si falla alguna protección.
3. Pista cerrada y despejada sin personas ni animales; supervisión presencial y corte físico accesible. Ruta manual `376598cdef`: A4 → B4 → B3 → B2 → C2 → C1 → D1 → D2 → D3 → D4, sur, extensión exterior 8 cm, MEDIUM, ADT experimental, ensayo de un giro OFF, SOLO IR (no detecta obstáculos). Mantener calibraciones 525/742 ms, giro I600/D610 ms, PWM 50/50, pausa 500, readquisición 1500, estabilidad 100 ms y 3 muestras, corrección híbrida 0. Ejecutar un solo ensayo. Mantener pestaña visible; no abrir otro diagnóstico mientras se mueve.
4. Al detenerse, exportar JSON **en la misma pestaña**, sin recargar ni iniciar otra misión. Si no se anexan diagnósticos, consultar `/api/runtime` y `/api/comms/log?id=<id>` después de parar. Comprobar físicamente destino y parada. Ante un nuevo `lease_lost`, no aumentar el watchdog ni seguir ensayos a ciegas.
5. Interpretación: un salto de timer o send gap próximo al silencio terminal apunta al cliente; un gap de poll o espera mutex grande apunta al servidor; si ambos son normales pero los números enviados no llegan, investigar transporte/pila de red; ACK no procesado/ventana llena puede indicar camino de retorno. Ninguna métrica aislada prueba causalidad. Si la exportación es completa, el mismo JSON contiene evidencia de los dos extremos.

## Pruebas

`python tests/run_v196.py` ejecuta 42 suites de host (26 C++, 16 Python/Chromium), además de replay histórico. Ver `tests/RESULTS_V196.txt`. Incluye anillo, wrap de micros, terminal, no renovación tardía, endpoints reales extraídos con mocks, detección de pausa JS simulada y exportación. No se ha compilado con el SDK de ESP32 ni realizado validación física; no hay binario. Las pruebas de host no verifican las temporizaciones reales de FreeRTOS/lwIP.
