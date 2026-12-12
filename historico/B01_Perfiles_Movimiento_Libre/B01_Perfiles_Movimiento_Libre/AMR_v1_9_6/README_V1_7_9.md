# AMR V1.7.9 — Advanced Navigation Profile Studio

Base: `AMR_v1_7_8_Hotfix1_101_120ms.zip`. Mantiene las páginas, WebSocket, GZIP, STOP, guardia local, registros experimentales y locomoción manual anteriores. No añade A*, giros autónomos ni identificación absoluta de ramas.

## Instalación y uso

1. Extraer el ZIP completo. Abrir `AMR_v1_7_9/AMR_v1_7_9.ino` en Arduino IDE con la misma placa ESP32 clásica, particiones y bibliotecas usadas en HF1. La biblioteca `Preferences` viene con Arduino-ESP32. No borrar NVS ni modificar las credenciales, pines o polaridades.
2. Desconectar VM y compilar; registrar tamaño de flash, RAM y resultado. Instalar por el método OTA previo. Confirmar versión 1.7.9. Realizar primero comprobaciones con ruedas suspendidas y corte físico accesible.
3. Abrir `http://192.168.4.1/navegacion`, seleccionar uno de los cinco perfiles y abrir **Editar perfiles de navegación**. Se cargan todos los parámetros del ESP32. P02 es el perfil inicial de la interfaz; escoger P01 para Slow.
4. Editar y pulsar **Aplicar temporalmente** (RAM, se pierde tras reiniciar), o **Guardar en ESP32** (NVS, escritura explícita y verificada). Los cambios sin aplicar bloquean el inicio desde el navegador. **Recuperar guardado** recarga NVS; **Restaurar fábrica** escribe los valores de fábrica al perfil seleccionado. Si la NVS no responde, se indica error; los valores de fábrica sirven como respaldo en el arranque cuando un registro no es válido. No se escriben parámetros durante movimiento. Exportar perfiles antes de restaurar o actualizar.
5. La importación JSON modifica el borrador del perfil seleccionado; no se aplica hasta confirmarlo. Para duplicar, exportar un perfil, seleccionar otro e importar. Cada archivo incluye esquema, slot, revisión y configuración. El firmware valida de nuevo todos los campos y relaciones.
6. En planificación, la duración es un número entero en ms. 0 significa sin límite global. Se conserva un máximo por segmento (de fábrica 15000 ms) que provoca fallo si no se detecta el siguiente nodo a tiempo. La ruta aún está limitada a 1–3 nodos rectilíneos. La misión toma una copia inmutable del perfil y la duración elegida; la duración de la planificación puede sobrescribir la duración de fábrica sin guardar. Para P01 a tres nodos, se recomienda 0 o 20000 ms en la primera validación (15 s es el tiempo nominal total, sin margen).
7. Tras detenerse, **Exportar registro (JSON)** descarga los últimos ocho resultados almacenados en un anillo RAM, con identificación, slot, revisión, parámetros exactos, tiempo, nodos, correcciones, candidatos 101, máximos de exposición 101 observada en entrada/salida y salida de nodo, recuperaciones y resultado. No es almacenamiento histórico persistente: exportar antes de reiniciar o superar ocho misiones. El registro detallado PWM de 1024 muestras conserva su mecanismo anterior de asignación bajo demanda y exportación.

## Perfiles de fábrica

| Slot | Seguimiento I/D | Cruce I/D | Evaluación normal/cruce | Confirmación nodo | Rearme | Velocidad referencia | Tiempo nominal 45 cm |
|---|---|---|---|---|---|---|---|
| P01 Slow Fast Response 25 | 25/25 | 25/25 | 10/10 ms | 2 muestras | 150 ms | 90 mm/s | 5000 ms |
| P02 Normal 50 | 50/50 | 50/50 | 20/20 ms | 2 muestras | 150 ms | 229 mm/s | 1966 ms |
| P03 Experimental 50 | 50/50 | 40/40 | 20/20 ms | 4 muestras y 60 ms | 200 ms | 229 mm/s | 1966 ms |
| P04 Normal 40 | 40/40 | 40/40 | 20/20 ms | 2 muestras | 150 ms | 172 mm/s | 2613 ms |
| P05 Experimental 40 | 40/40 | 35/35 | 20/20 ms | 4 muestras y 60 ms | 200 ms | 172 mm/s | 2613 ms |

P01: referencia de 9 cm/s proporcionada por el operador (no se ha repetido la medición en este entorno). Sustituye 15 cm/s provisional; ventana temporal 101 desde nodo conocido 2750–9000 ms (55–180% de 5000 ms). P02–P05 conservan matrices HF1; las velocidades del modelo se redondean a mm/s. Los tiempos nominales se conservan independientes de la velocidad editable para permitir calibraciones de aproximación. Ajustar ambos de forma coherente.

Cambios de fábrica adicionales: duración predeterminada 15000 ms, máximo por segmento 15000 ms; ambos son campos operativos nuevos. Conserva 120 ms de presupuesto 101, timeout de salida 1500 ms, watchdog 500 ms, parámetros de recuperación y Soft Start. Los límites temporales activos se supervisan también en la tarea guardia, no solamente en cada muestra. La periodicidad real está sujeta al scheduler.

## Estructura

- `NavProfile.h`: esquema 17901, 90 campos enteros, valores de fábrica, matrices, límites, validación cruzada y checksum. El esquema incluye los rangos propuestos para ensayo, no límites certificados físicamente.
- `ProfileStore.h`: cinco slots con revisión y checksum, NVS `navprofiles`, guardado por slot, cambios temporales.
- `NodeTracker.h`: usa los parámetros de la copia inmutable en la máquina de estados, con reconocimiento 101 contextual y conteo exclusivamente por 111.
- `MotorBench.h`: control local, copia de configuración, matrices y rampas por fase, Soft Start, seguridad, duración/segmento y registro acotado.
- `LINEA.html`: editor dentro de navegación y selección automática; `WebAssets.h` se genera mediante `python tools/pack_web.py` después de modificar HTML/CSS.
- `AMR_v1_7_9.ino`: API HTTP de perfiles, registros y telemetría; el commit WS del navegador lleva el checksum del perfil, para rechazar un inicio con parámetros desactualizados.
- `tests/PROFILE_FIXTURES.json`: valores de fábrica serializados por el manejador HTTP ejecutado en host (NVS simulada).
- `PARAMETROS_V179.md`: inventario completo de campos y rangos.

## Límites y seguridad

No son editables el watchdog de navegación (500 ms), límite PWM de navegación 60 %, STOP, STBY, polaridad, asignación de pines, interbloqueo de inversión, tasa de adquisición física ni reglas de conteo. Las frecuencias de evaluación se pueden modificar, pero no crean lecturas nuevas. Se permite ajustar distancias de seguridad solo a partir de 200 mm y edades máximas solo hasta las de HF1. Un 101 no autorizado y un 000 no se convierten en comandos de avance directo editables. El arco de búsqueda no permite reversa. La detección temporal no es odometría. Ningún perfil garantiza una rama correcta, ausencia de colisiones o frenado activo; STBY deshabilita el puente y deja rodar por inercia.

La NVS no se accede en el controlador en movimiento; la serialización de perfiles y registros se realiza con el robot detenido. El guardia usa parámetros precargados. Los cinco slots se guardan independientemente. Se añaden estructuras RAM acotadas: Config=360 B y registro=404 B en host, más los slots/revisión y la copia activa. No se ha medido el impacto final de RAM/flash/CPU en ESP32. La interfaz nueva añade recursos web comprimidos; no equivale al tamaño compilado total.

## Pruebas

`tests/RESULTS_V179.txt`: 16 suites ejecutadas con éxito (9 C++ y 7 Python; estas últimas incluyen extracción de funciones reales y Chromium). `TEST_V179_CPP.cpp`: fábrica de cinco perfiles, NVS simulada, datos corruptos, fallos de escritura, inmutabilidad, PWM independiente, ajustes 101 y confirmación, ilimitada y protecciones, registros. `TEST_V179_API.py` y `TEST_V179_BROWSER.py`: API HTTP real extraída y editor simulado. Regresiones anteriores mantienen sus caminos por defecto y el test nuevo ejercita la ruta de configuración activa. `TEST_V175_WIRE.py`: incluye commit moderno con checksum y duración 0. `TEST_V177_BROWSER.py` fue adaptada al selector de cinco perfiles y el campo numérico de duración, conservando pruebas de mapa, heartbeat y STOP. La prueba histórica V1.6.3 se mantiene fuera de las suites vigentes como en HF1.

Reproducción C++ desde raíz: `g++ -std=c++17 -I. -Itests/stubs -x c++ tests/TEST_V179_CPP.cpp -o /tmp/test179 && /tmp/test179`. Los Python se ejecutan desde la carpeta raíz, primero `python tests/TEST_V179_API.py` para generar los fixtures y luego las pruebas de navegador. Usar Chromium y Playwright en el entorno host. `Preferences.h` en `tests/stubs` es solo una simulación; no copiarla al directorio de bibliotecas Arduino.

**No se dispone del SDK/toolchain ESP32 en el entorno. No se ha compilado para la placa, probado NVS real ni ejecutado el firmware físicamente.** Antes de cerrar C08, verificar compilación, NVS tras reinicio, dos PWM independientes con ruedas suspendidas, STOP/lease/obstáculos, expiración por segmento y navegación de P01. Mantener HF1 como rollback.
