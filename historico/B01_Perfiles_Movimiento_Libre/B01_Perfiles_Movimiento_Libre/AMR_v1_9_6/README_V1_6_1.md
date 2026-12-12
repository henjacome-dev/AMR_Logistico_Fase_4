# AMR V1.6.1 — Line Pattern Adaptation / B03 (experimental)
Base exacta: AMR V1.6.0 Line Following. Sin cambios de pinout, librerías, credenciales, OTA o esquemas de partición.

## Comportamiento
- `/linea`: control supervisado en ESP32; panel lee telemetría y envía heartbeat (100 ms nominal). Worker motor revisa sensores cada 20 ms nominal, desde snapshot de adquisición IR 10 ms; nunca depende del navegador para decidir PWM.
- Patrón I/C/D: HIGH negro. Inicio en 010 o 101 con frontal válido >200 mm. Ambos patrones ordenan PWM simétrico sin corrección; 101 se admite por observación de la pista, no implica centrado físico demostrado. Distancia entre extremos estimada >60 mm, pendiente de medición exacta. PWM base 40 o 50%; 110/011 corrección ±5 pp, 100/001 ±10 pp. Ambos motores avanzan. 000/111 detienen tras dos evaluaciones inválidas consecutivas; se conserva PWM aplicado durante la primera evaluación inválida, sin progresar la rampa. No se recupera línea, no se cuenta intersección. No hay reinicio automático.
- Frontal no válido o edad >350 ms, IR edad >100 ms, distancia bruta frontal <=200 mm: parada. Esto es una barrera experimental, no sistema certificado de seguridad ni evasión. Sin eco válido no se permite arrancar. Mantener fondo reflectante más allá de 200 mm y trayectoria libre; no anular la barrera.
- Duración 1–5 s incluyendo arranque. STOP y OTA deshabilitan STBY; watchdog nominal 500 ms. STBY bajo no frena activamente. Rampa 5 pp/20 ms y boost 200 ms, pisos de arranque originales. Pueden existir sobrepasos y retrasos mecánicos.
- Mantiene los modos anteriores; corrección manual bloqueada durante B03. Tiempos C06 de referencia: 600 ms (90°), 1110 ms (180°), PWM 50% simétrico con signos opuestos; todavía no hay integración A*.

## Instalación y validación
1. Mantener VM desconectada. Compilar con el mismo core ESP32, placa, librerías y partición de V1.5.7. Cargar por OTA; conservar ZIP anterior para volver. Abrir `http://192.168.4.1/linea` y comprobar V1.6.1. No alimentar VIN y USB simultáneamente.
2. Motores suspendidos: verificar los ocho patrones con una tarjeta negra sobre fondo blanco a altura real, frontal válido; empezar con 010, luego 101, base 40%, 1 s. Verificar transición 010 ↔ 101, retorno desde corrección lateral a PWM simétrico y parada 000/111. Verificar ambos sentidos de avance, y luego correcciones a izquierda/derecha, pérdida de línea, 111, STOP, watchdog, frontal y modos anteriores. Si falla algún criterio, detener y no pasar al suelo.
3. Suelo plano: tramo recto negro de 40 mm sobre lona, sin cruces ni obstáculos, iniciar centrado, rueda loca alineada hacia atrás. Base 40%, 1 s inicialmente, tres ensayos separados. Mantener espacio libre, corte VM accesible y vigilancia. Registrar motivo de parada, desplazamiento, correcciones y pérdida de línea. Aumentar duración o PWM solo tras evaluar evidencia.
4. C07 pendiente de pruebas físicas. B04 y B05 pendientes; 111 solo provoca parada preventiva en esta versión.

## Pruebas ejecutadas en PC (V1.6.1)
- `g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V161_CPP.txt -o /tmp/amr161test && /tmp/amr161test`: PASS.
- `g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V157_CPP.txt -o /tmp/amr157 && /tmp/amr157`: PASS.
- `node TEST_V156_JS.cjs`: PASS (regresión de simulación transporte anterior).
- `node --check` de los scripts extraídos de LINEA.html, PANEL.html, MOTORES.html y LOCOMOCION.html: PASS (sintaxis, no prueba funcional del navegador nuevo).
- Coincidencia de LINEA.html con LinePage.h y comprobación estática de versión/API: PASS. MotorBench.h, MotorModel.h y Locomotion.h sin modificaciones. El test V160 se conserva en tests/history como registro histórico, no debe ejecutarse como prueba de aceptación V161.
- No se compiló para ESP32: Arduino CLI/toolchain no instalada. No se probó OTA, latencias reales, comportamiento físico ni navegador contra servidor real. Las pruebas de host no sustituyen las físicas.
