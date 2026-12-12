# AMR V1.5.6 — Communication Reliability Hotfix
Base: V1.5.5. Firmware ESP32 Dev Module, mismo esquema de particiones. Sin encoders. Solo pruebas manuales con ruedas suspendidas; no incorpora parada por obstáculos ni frenado activo.

## Cambios
- Lectura `/api/loc/trace` pasiva: no renueva lease. El navegador usa POST `/api/motor/heartbeat` separado, con id de sesión y token. Un heartbeat en vuelo; 100 ms entre respuesta y siguiente intento, timeout 300 ms. Watchdog del ESP32 intacto (500 ms desde último heartbeat recibido).
- Lecturas HTTP: intervalo nominal 250 ms tras respuesta, timeout 1000 ms. Una lectura fallida se vuelve a intentar, bloquea órdenes y desarma la casilla; si el heartbeat sigue confirmado puede conservarse la sesión. Dos lecturas fallidas consecutivas en sesión propia solicitan STOP. No se reenvían automáticamente comandos de movimiento fallidos; se desarma y solicita STOP.
- Inicio/actualización: timeout 350 ms, respuesta individual. STOP: timeout 700 ms; si no se confirma, cortar VM físicamente. No se aumenta el watchdog. El servidor WebServer sigue siendo un recurso compartido; no se garantiza latencia ni continuidad de Wi-Fi.
- `start_guard` de un solo uso: presente en status/traza, se verifica y consume al iniciar locomoción y se invalida en STOP. Una orden de inicio con guard anterior al STOP es rechazada. Si STOP no llega al ESP32, solo queda el watchdog como respaldo; no es un sistema certificado de seguridad.
- Indicadores de duración de última lectura, heartbeat y orden HTTP, y contadores de errores en el panel. Son tiempos observados por el navegador, no latencia unidireccional. Conserva gráficos y CSV originales.
- Los cinco headers C++ quedan idénticos a V1.5.5. Soft Start, LUT, canales A/B, sensores, micro-ROS, rampas y límites no cambian. El modo banco sigue utilizando su API anterior.

## Instalación y validación
Compilar primero; confirmar espacio en partición. OTA con VM desconectada. Abrir /locomocion y Ctrl+F5. Verificar panel sensores y micro-ROS. Con ruedas suspendidas y corte VM accesible: repetir 35/35% compensado, cambios 35/55 a 55/35, STOP manual. Probar fin a 15 s. Para probar watchdog real: cortar Wi-Fi del PC durante ensayo, comprobar corte por observación y tras reconectar consultar CSV: evento watchdog (no confundir con stop_manual si el navegador pudo enviar STOP). Sin rearranque automático. No reenviar orden incierta sin verificar estado y armar de nuevo.

## Verificación local
Regresión C++ V1.5.4 y V1.5.5 con GPIO, LEDC, reloj y mutex simulados: PASS. JavaScript node --check: PASS. Lógica JS ejecutada en Node VM con DOM/Canvas y HTTP simulados: lectura retrasada, heartbeat independiente, update, timeout update/heartbeat, guard rechazado en backend simulado: PASS. Chromium no pudo navegar en este entorno (ERR_BLOCKED_BY_ADMINISTRATOR); no se afirma validación interactiva real. No se compiló la aplicación .ino para ESP32. La prueba eléctrica y de tiempos reales sigue pendiente.
