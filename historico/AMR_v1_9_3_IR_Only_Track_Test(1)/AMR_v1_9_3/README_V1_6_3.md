# AMR V1.6.3 — Fast Response (B03 experimental)
Base: V1.6.2. Solo se modifica el perfil Slow del seguimiento. Sin cambios de pines, comunicaciones, OTA, modelo RPM-PWM o rampas manuales y giros calibrados.

## Perfil Slow Fast Response
- Recto 25/25 %, I=B, D=A. HIGH=negro. Pisos de regimen I 25%, D 20%.
- Evaluacion local Slow 10 ms nominal (antes 20); Normal 40/50 conserva 20 ms.
- Rampa de regimen Slow: 102 cuentas LEDC (aprox. 10 pp) cada 10 ms nominales; antes 51 cuentas cada 20 ms. Se aplica internamente solo a sesiones Slow de seguimiento. La traza registra estos valores efectivos. El worker conserva su ciclo nominal 10 ms y los IR su periodo nominal 10 ms; no se garantiza latencia real de 10 ms ni nueva muestra por cada evaluacion.
- Boost original: subida 102 cuentas/20 ms, nivel simultaneo 55%, sostenido 200 ms al alcanzar nivel. Durante el impulso no se aplican correcciones de regimen. Las condiciones de parada siguen activas. No se ha medido velocidad mecanica ni latencia real.

| I/C/D | Accion | Slow anterior | Slow nuevo | Normal 40 | Normal 50 |
|---|---|---|---|---|---|
|000|Perdida|0/0|0/0|0/0|0/0|
|001|Derecha fuerte|30/20|35/20|50/30|60/40|
|010|Recto|25/25|25/25|40/40|50/50|
|011|Derecha suave|25/20|30/20|45/35|55/45|
|100|Izquierda fuerte|25/35|25/40|30/50|40/60|
|101|Indeterminado|0/0|0/0|0/0|0/0|
|110|Izquierda suave|25/30|25/35|35/45|45/55|
|111|Posible interseccion|0/0|0/0|0/0|0/0|

El dashboard principal y /linea usan la misma tabla del ESP32. La prediccion no ordena movimiento. No cambia la frecuencia de refresco web. Las referencias Slow suben en curvas, no en recta.

## Seguridad
Arranque solo 010, frontal valido >200 mm, armado explicito, polaridad HIGH=negro. Dos evaluaciones invalidas consecutivas (000/101/111) detienen, ahora mas pronto en Slow; primer estado invalido congela la rampa. No se reanuda automaticamente. IR >100 ms y frontal >350 ms/no valido u obstaculo <=200 mm detienen; watchdog 500 ms, STOP, OTA, plazo 1–5 s intactos. STBY bajo es rueda libre, no frenado activo. No cuenta ni recupera intersecciones.

## Instalacion y ensayo
1. VM desconectado, abrir AMR_v1_6_3.ino, compilar con configuracion anterior y OTA. Confirmar version 1.6.3. No alimentar VIN y USB simultaneamente.
2. Ruedas suspendidas, comprobar referencias en /linea, sentido, 101, STOP, watchdog y frontal. Corte VM accesible. No continuar si falla.
3. Sobre recta despejada sin cruces: Slow, 1 s inicialmente, partir de 010. Si es estable, 3 s y tres repeticiones. Comparar perdida de linea, oscilaciones y desviacion con 1.6.2; comprobar que no se traban motores. No abrir otro panel durante la marcha. Si se sobrecorrige, detener y reducir diferencial o volver a V1.6.2.

## Pruebas host
- tests/TEST_V163_CPP.txt: 24 combinaciones, pisos, direcciones, rampa de regimen Slow (25 a 40% en dos ciclos simulados), rampa normal/manual, patrones invalidos, frontal, stale, watchdog, STOP, OTA, tiempo: PASS.
- tests/TEST_V157_CPP.txt: regresion maniobras: PASS. TEST_V156_JS.cjs: regresion comunicacion: PASS. Sintaxis JS y prueba mock DOM con serializer extraido del ino: PASS. No se ha probado en ESP32.
- Ejecutar: `g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V163_CPP.txt -o /tmp/amr163_test && /tmp/amr163_test`; `g++ -std=c++17 -I. -x c++ tests/TEST_V163_PREVIEW_CPP.txt -o /tmp/amr163_preview && /tmp/amr163_preview > /tmp/amr163_preview.jsonl && node tests/TEST_V163_UI.cjs`.
- Pruebas V162 en tests/history son historicas, no deben ejecutarse contra la tabla V163. Arduino CLI/ESP32 no disponible. Compilar y validar fisicamente antes de uso. B03/C07 siguen pendientes.
