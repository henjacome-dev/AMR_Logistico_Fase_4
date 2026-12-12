# V1.7.6 — Line Recovery & Intersection Alignment

Base exacta: `AMR_v1_7_5_Runtime_Optimization_Verificada.zip`. Candidato experimental para pruebas supervisadas. No se ha compilado con el SDK ESP32 ni cargado en el robot.

## Alcance

- Se conservan el pinout, la tabla de seguimiento normal 25/40/50 %, los giros manuales calibrados, la comunicación WebSocket y su negociación de inicio, OTA, GZIP, las herramientas experimentales, los buffers bajo demanda y el monitor de V1.7.5.
- La actuación durante cruce, alineación y recuperación cambia expresamente: se usa una rampa de precisión de aproximadamente 10 puntos porcentuales por 10 ms, sin nuevos impulsos de arranque (boost). El arranque y seguimiento ordinario fuera de esas fases conservan la lógica previa. La salida desde un origen 111 usa esta rampa de precisión; si el PWM bajo no vence la fricción, se detendrá por timeout. No compensar ese problema aumentando PWM sin validar.
- El patrón 111 candidato reduce el objetivo a 25/25; solo dos muestras frescas consecutivas confirman y contabilizan el nodo. En el destino final se conserva la parada local inmediata. El origen declarado 111 no suma un nodo.
- En una intersección intermedia, tras abandonar 111, se aplica la matriz Slow. No se rearma el contador hasta observar 010 durante 100 ms, con al menos 3 muestras nuevas y 150 ms desde la entrada. Un retorno a 111 antes del rearme no suma un nodo. Sigue vigente el plazo total de salida de 1500 ms, incluso durante recuperación.

## Pérdida de línea

1. Al primer 000 fresco: STBY bajo, PWM cero, rueda libre (no freno activo); la misión mantiene su plazo y watchdog local. El tiempo de pérdida empieza aquí. No se mantiene el último PWM.
2. Si persiste 000, se exige un mínimo de dos muestras nuevas y una pausa de 100 ms antes de iniciar búsqueda. Se exige memoria de desviación lateral: hasta 400 ms de antigüedad en seguimiento normal, hasta 1500 ms en salida de nodo. Si la pérdida sucede antes de confirmar un 111 candidato o no hay lado fiable, no se inicia búsqueda.
3. Antes y durante el arco, exigir IR y frontal válidos/frescos, frontal >200 mm y ambos laterales válidos/frescos >200 mm. La ausencia de eco NO equivale a espacio libre. Los laterales se copian del mismo productor, con la ventana de frescura de 350 ms. STOP, OTA, watchdog de 500 ms y plazo de misión siguen prevaleciendo.
4. Arco hacia delante en la dirección de la última desviación: izquierda (PWM I/D=0/40), derecha (35/0). No se invierte el sentido de ruedas. No se mide el ángulo ni la distancia del arco; son referencias experimentales. El tiempo máximo de arco es 350 ms. No se activa boost durante esta fase.
5. Si reaparece un patrón válido, incluso tras una pérdida transitoria, estabilizar con matriz Slow; exigir 010 por 100 ms y al menos tres muestras nuevas. Si reaparece 111, 101, o se vuelve a perder la línea durante la estabilización, abortar: no se puede distinguir la rama correcta. Si falta lectura lateral válida también se aborta.
6. Máximo 700 ms desde el primer 000 para cada episodio (incluye pausa, búsqueda y estabilización); máximo dos búsquedas activas por misión. El timeout de salida de nodo de 1500 ms y el deadline global pueden interrumpir antes. No hay búsqueda indefinida, barrido inverso ni reanudación tras STOP o desconexión.

Un 101 fuera de recuperación también suspende la actuación al primer dato fresco; si persiste dos muestras, termina la misión.

### Parámetros y advertencias

Los valores son candidatos, no calibración física. La rampa, el coasting y la inercia impiden garantizar límites angulares o espaciales a partir de PWM y tiempo. Un 010 estable no demuestra alineación angular ni que se haya recuperado la rama correcta. Con tres sensores IR digitales y sin encoders/IMU, una readquisición puede corresponder a una rama distinta. La recuperación y toda la navegación deben ser supervisadas, en una pista despejada, lejos de personas y bordes, con corte de VM accesible. No probar cerca de obstáculos hasta caracterizar el movimiento real. Los tres ultrasonidos no cubren todo el perímetro del robot.

## Interfaz y registros

El mapa mantiene la cuenta confirmada y congela la estimación longitudinal al detectar una pérdida. Si el seguimiento se recupera, la estimación permanece congelada hasta el próximo nodo contado; el indicador advierte que la rama es asumida, no verificada. El marcador no representa un ángulo medido. El panel muestra aproximación, cruce, alineación, pausa, búsqueda y estabilización, PWM objetivo/aplicado, número de búsquedas y condición lateral durante búsqueda. Nuevos resultados: `line_recovery_timeout`, `line_recovery_uncertain`, `line_recovery_blocked`. Eventos de traza: 31 pausa, 32 búsqueda, 33 estabilización, 34 readquisición. Se conserva el anillo compacto de 16 registros y la traza detallada opcional; si hay más eventos, el anillo compacto puede sobrescribir los más antiguos.

## Archivos modificados

- `NodeTracker.h`: estados, memoria, contadores, temporizadores y decisiones.
- `LineFollower.h`: añade frescura/distancias laterales al snapshot; matriz de patrones conservada.
- `MotorBench.h`: ejecución protegida, pausa local, rampa de precisión, eventos y resultados.
- `AMR_v1_7_6.ino`: snapshot lateral y campos de telemetría; versión actualizada.
- `LINEA.html`, `LOCOMOCION.html`, otros HTML (versionado), `WebAssets.h` regenerado.
- Pruebas y documentación. Los módulos MotorModel, Locomotion, ACI_Model, MicroROS_AP, NavWire, RuntimeOpt, CsvBlocks permanecen byte a byte idénticos a la base.

## Pruebas realizadas

Ver `tests/RESULTS_V176.txt`. Para ejecutar las nuevas pruebas de host desde la carpeta del sketch:

```bash
g++ -std=c++11 -I. -Itests/stubs tests/TEST_V176_CPP.cpp -o /tmp/test176
/tmp/test176
python tests/TEST_V176_SENSORS.py
python tests/TEST_V175_WIRE.py
python tests/TEST_V175_CSV.py
python tests/TEST_V176_BROWSER.py
python tests/TEST_V174_GZIP.py
```

Las pruebas del navegador necesitan Playwright y Chromium (ruta `/usr/bin/chromium`). Se ejecutaron con WebSocket simulado. Las pruebas V170/V173 del antiguo rearme por cualquier patrón válido están en `tests/history/`; se verificaron contra la base V175, pero sus expectativas ya no corresponden a V176. Las nuevas pruebas cubren el rearme centrado y las protecciones. Las pruebas de host usan stubs, no el scheduler real ni drivers ESP32. Para editar el HTML, regenerar `WebAssets.h` con `python tools/pack_web.py`.

## Validación física propuesta, todavía pendiente

1. Compilar con la misma placa/SDK y esquema OTA. Guardar consumo flash y RAM. Desconectar VM durante la actualización y confirmar versión. Con las ruedas suspendidas, comprobar STOP, pérdida de enlace, 000, lateral inválido y 101. Confirmar que el arco solicitado es hacia el lado correcto y que ninguna rueda gira en reversa.
2. En pista despejada, probar primero desde 111 con Slow: verificar que el robot vence fricción, sale por la rama prevista y cuenta una sola vez. No usar perfil normal hasta que esto sea fiable.
3. Ensayos rectos con dos o tres nodos, entradas centradas y oblicuas a ambos lados; comenzar a 25 %, luego 40 % y finalmente 50 %. Registrar PWM, patrón, fase, tiempo, nodo, fallos y video.
4. Probar pérdida provocada de baja magnitud en recta, después en salida de nodo, con lateral/frontal válido. Confirmar reacquisición de la rama prevista y que no hay reconteo. Medir ángulo/desplazamiento reales, revisar tiempos y detener ante cualquier salida incorrecta.
5. Comprobar abortos sin línea recuperable, ante obstáculos y pérdida de comunicación. Validar C08 únicamente tras aprobar las pruebas de seguridad y repetibilidad. No considerar todavía cerrados B04, B05 ni C08.
