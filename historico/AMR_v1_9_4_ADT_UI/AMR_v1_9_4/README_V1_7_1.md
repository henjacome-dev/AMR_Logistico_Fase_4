# AMR V1.7.1 — Live Navigation Dashboard
Base V1.7.0. Mejora de interfaz de supervisión; sin cambios a MotorBench.h, NodeTracker.h, LineFollower.h, Locomotion.h, MotorModel.h ni a los endpoints de mando. Conserva la navegación recta experimental de 1–3 nodos, límites, STOP, watchdog y protecciones. No se añade control de giro, A*, odometría ni detección de obstáculos del mapa. C08 sigue pendiente.

## Uso
1. Instalar `AMR_v1_7_1.ino` por OTA con VM desconectada y parámetros de placa anteriores. Verificar versión 1.7.1.
2. Abrir `http://192.168.4.1/linea` o `/navegacion` (mismo panel). El dashboard de sensores enlaza al mapa.
3. Elegir origen y destino sobre la cuadrícula 4×4 (A–D, 1–4, pasos nominales 45 cm), en una misma fila/columna. El selector de nodos queda sincronizado; no permite salir de la cuadrícula. Alinear físicamente el robot hacia destino. El mapa NO manda giros ni asigna coordenadas físicas automáticamente.
4. Para referencia de nodo inicial usar 111 y marcar salida desde nodo. Para inicio 010 el origen mostrado es virtual aproximado; no se conoce el desfase inicial. Confirmar supervisión y orientación, elegir perfil y duración, armar e iniciar. Defaults anteriores conservados: Slow y 1 s; seleccionar plazo suficiente para cada recorrido.
5. La ruta queda asociada al ID de sesión recibido en la respuesta de arranque. No se edita en marcha. El mapa no inventa la posición de misiones iniciadas desde otra pestaña ni tras recargar. STOP accesible en barra superior y controles existentes. No cambiar pestaña durante marcha (se solicita STOP; watchdog permanece activo). 

## Estimador visual
Cada consulta de `/api/line/status` (intervalo nominal 220 ms) utiliza el reloj ESP32, el contador real de cruces y el tiempo del último cruce. Referencias iniciales de velocidad A17: 40% = 17.22 cm/s, 50% = 22.89 cm/s (avance longitudinal medio, no instantáneo); Slow 25% = 15 cm/s **supuesto provisional, no medido**. Si la misión inició desde nodo declarado 111, al detectar al menos un cruce se usa la media acumulada de 45 cm × nodos / tiempo del último cruce; incluye arranque, correcciones y cruces. Si el inicio es 010 se mantiene la referencia nominal, porque no se conoce la distancia del primer tramo. No se usa el PWM como medición de velocidad.

Para n cruces confirmados y tiempo t (segundos): `s_hat = 45*n + min(42.75, max(0, v_hat*(t-t_last)))` cm, salvo cuando n=objetivo, donde se muestra `45*n`. Para n=0, t_last=0. El techo 42.75 cm = 95% de un segmento impide representar un nodo no contado. El marcador se reajusta con cada nodo confirmado y representa el frente sensorial aproximado, no el centro del eje. No se conoce error lateral, deslizamiento ni distancia de rueda libre tras STOP. Un conteo falso también desplazaría el mapa: la precisión requiere C08. La distancia nominal confirmada depende de que cada 111 corresponda a un nodo real.

## Telemetría
Ruta prevista, tramos contados, nodo destino, posición estimada, progreso por nodos, tiempo, distancia frontal, patrones IR, decisión local, correcciones, PWM objetivo/aplicado, estado de la misión y registro de transiciones observadas. El registro se mantiene solo en la sesión del navegador, no sustituye al CSV de trazas ni registra eventos más rápidos que el muestreo. La hora del último nodo proviene del ESP32; la hora de la transición observada es la del snapshot. Al perder conexión se congela la última estimación, se marcan datos inválidos y se conserva la política original de STOP/watchdog; la página no garantiza parada física sin confirmación.

## Pruebas realizadas y limitaciones
Host C++ (V170/V163/V157) con stubs: PASS. Chromium con Playwright y fetch simulado: PASS (planificación, rechazo diagonal, sincronización del objetivo, gating, posición, límite, reajuste, estado de fallo, desconexión, STOP, destino y ancho móvil). Los datos de la demostración son simulados. No se dispone de compilador ESP32 ni robot en este entorno: falta compilación para placa, OTA, regresión física y C08. La interfaz no altera frecuencia del control; el mapa consume las mismas consultas de estado existentes. Latencia real de red y RAM/flash por verificar.

```
g++ -std=c++11 -Itests/stubs -I. tests/TEST_V170_CPP.cpp -o /tmp/amr170test && /tmp/amr170test
g++ -std=c++11 -Itests/stubs -I. -x c++ tests/TEST_V163_CPP.txt -o /tmp/amr163test && /tmp/amr163test
g++ -std=c++11 -Itests/stubs -I. -x c++ tests/TEST_V157_CPP.txt -o /tmp/amr157test && /tmp/amr157test
python tests/TEST_V171_BROWSER.py  # requiere Playwright + Chromium (/usr/bin/chromium)
```

Antes de mover el robot: verificar la interfaz con VM desconectada, luego ruedas suspendidas, comprobar STOP superior e inferior, watchdog, pérdida de línea, 101, frontal, y coincidencia del contador con muestras. Finalmente ejecutar C08.1–C08.5 en la pista. Los archivos históricos README/tests se conservan para trazabilidad; los scripts de UI anteriores no son las pruebas de la interfaz nueva.
