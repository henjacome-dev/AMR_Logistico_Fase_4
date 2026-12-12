# AMR V1.6.2 — Slow Motion & Live Decision / B03 experimental
Base: V1.6.1. No cambios de pines, comunicaciones, OTA, particion, modelos previos ni MotorBench.h.

## Cambios
- `101`: indeterminado, igual que V1.6.0. No habilita arranque. En marcha, 000, 101 y 111 detienen tras dos evaluaciones consecutivas no validas (20 ms nominal por evaluacion); durante la primera se congela la rampa y se conserva el PWM aplicado. Nunca reanuda por si solo.
- Slow Motion (25% nominal) seleccionado inicialmente en `/linea`. Normal 40% y 50% siguen disponibles. I=B, D=A; HIGH=negro. Tabla de referencias de regimen I/D:

| I/C/D | Accion | Slow | Normal 40 | Normal 50 |
|---|---|---|---|---|
|000|Perdida|0/0|0/0|0/0|
|001|Derecha fuerte|30/20|50/30|60/40|
|010|Recto|25/25|40/40|50/50|
|011|Derecha suave|25/20|45/35|55/45|
|100|Izquierda fuerte|25/35|30/50|40/60|
|101|Indeterminado|0/0|0/0|0/0|
|110|Izquierda suave|25/30|35/45|45/55|
|111|Posible interseccion|0/0|0/0|0/0|

- Pisos de regimen compensado: I 25%, D 20%. Slow usa diferencias de 5/10 pp frente a 10/20 pp normal. PWM no equivale a velocidad; verificar que no haya atasco y que se corrija realmente la trayectoria. No se ha medido m/s Slow. Conserva boost simultaneo nominal 55% (200 ms despues de alcanzar el nivel), rampa 5 pp/20 ms. No es limite absoluto de PWM/velocidad de arranque. No quitar boost sin caracterizacion fisica.
- Panel `/` y `/linea`: accion calculada por la misma tabla en ESP32, patron y referencias hipoteticas aun sin arrancar. `/linea` muestra perfil seleccionado/activo, PWM objetivo y aplicado por separado; estado de seguridad frontal/IR separado de la politica IR. Prediccion no implica permiso de movimiento. Panel raiz solo diagnostico. Refresco nominal raiz 500 ms entre solicitudes, `/linea` 220 ms; no son tasas garantizadas. Control local 20 ms nominal.
- Arranque solo 010, frontal valido >200 mm, polaridad HIGH=negro, permisos y armado previos. IR >100 ms, frontal >350 ms/no valido u obstaculo frontal <=200 mm detienen; watchdog 500 ms, STOP, OTA y duracion de 1–5 s conservados. STBY bajo = rueda libre, no frenado activo. No cuenta ni recupera intersecciones. No es seguridad certificada.

## Instalacion y pruebas fisicas
1. Desconectar VM y abrir AMR_v1_6_2.ino con configuracion ESP32/particion/librerias anterior. Compilar, OTA, verificar version. No alimentar VIN y USB simultaneamente.
2. Sin VM: abrir `/`, mover tarjetas bajo sensores y verificar 8 patrones en decision instantanea. Frontal/IR no validos deben anunciar parada de seguridad. Abrir `/linea` y comparar perfiles sin armar.
3. Ruedas suspendidas, frontal valido >200 mm, corte VM accesible. Slow, 1 s, arranque 010. Confirmar avance, boost, correcciones, parada por 101 persistente y bloqueo de arranque 101, 000/111, STOP, watchdog y frontal. No abrir otro panel mientras corre el ensayo. No continuar si alguna falla.
4. Pista recta sin cruces, 1 s inicialmente y 3 repeticiones independientes. Confirmar que los motores siguen girando al alcanzar regimen bajo carga; si se traban, STOP y aumentar/ajustar perfil despues de medir. No asumir velocidad constante ni extrapolar de 40–60%. B03/C07 pendientes.

## Verificacion de host
- TEST_V162_CPP.txt: 24 combinaciones, pisos, signos, arranque 010, 101 persistente/transitorio, perdida/interseccion, frontal, datos obsoletos, watchdog, STOP, OTA, tiempo: PASS.
- TEST_V157_CPP.txt y TEST_V156_JS.cjs: PASS. JS de paginas: sintaxis PASS. Serializer extraido de ino y UI mock DOM: PASS (no servidor ni navegador real).
- Reproduccion: `g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V162_CPP.txt -o /tmp/amr162 && /tmp/amr162`; `g++ -std=c++17 -I. -x c++ tests/TEST_V162_PREVIEW_CPP.txt -o /tmp/amr162_preview && /tmp/amr162_preview > /tmp/amr162_preview.jsonl && node tests/TEST_V162_UI.cjs`.
- Arduino CLI / compilador ESP32 no disponible; compilacion real, OTA, motor, latencias y navegador con ESP32 no verificados. Pruebas host no sustituyen las fisicas.
