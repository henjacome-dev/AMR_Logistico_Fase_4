# AMR V1.5.0 — Locomotion Control Edition (candidato)
Base: AMR_v1_4_5_microROS_Integration.zip. D=65 mm, L=140 mm medidos por el usuario.

## Instalación
Extraer carpeta AMR_v1_5_0; abrir AMR_v1_5_0.ino. Compilar (Ctrl+R) con ESP32 Dev Module, core y bibliotecas de V1.4.5 y misma partición OTA. No actualizar si no cabe. Conservar V1.4.5. Desconectar VM de motores para carga y primer arranque. No alimentar VIN y USB simultáneamente.

## Función
- MotorModel.h: LUT independiente I/D en 5 V sin carga; I 32–96 RPM, D 52–96 RPM. Sin extrapolación; magnitudes en reversa son hipótesis no caracterizadas. No hay encoders.
- Locomotion.h: cinemática inversa, saturación proporcional, rechazo de referencias no nulas fuera de LUT; cero global requiere STOP.
- MotorBench.h: conserva banco original 15 s / watchdog 2500 ms. Nuevo modo manual fijo 5 s / watchdog 500 ms, rampa +51 cuentas (aprox. 5 puntos PWM) cada 20 ms nominales, STBY bajo al detener. Exclusión mutua y mismo driver. PWM tope 60% solo para locomoción. Banco original conserva rango propio. No hay frenado activo ni supervisor ultrasónico en locomoción manual; no usar en suelo antes de pruebas y procedimiento controlado. Para invertir, detener y verificar rueda inmóvil antes de nuevo armado.
- /locomocion: calcular sin mover, elegir polaridades verificadas A/B (no se asumen), armar, iniciar 5 s, STOP. PWM objetivo/aplicado y RPM objetivo; no RPM reales. El STOP web no es parada de emergencia certificada; corte físico de VM accesible.
- MicroROS_AP.h y ACI_Model.h idénticos byte a byte a V1.4.5; puente UDP V2 y Agent sin cambios. No se añade /cmd_vel ni navegación autónoma.

## Validación
C++ escritorio: puntos LUT, interpolación, saturación, cinemática, rechazo de valores fuera de intervalo/NaN, parada; guardia simulada con GPIO/LEDC/FreeRTOS/reloj ficticios: arranque, exclusión, rampa, watchdog, plazo, banco original, OTA, fallo PWM. JS: node --check de las cuatro páginas. Estas pruebas no validan compilación ESP32, concurrencia, carga OTA, tiempos reales ni hardware. No se incluye binario. Los archivos TEST_* son referencia textual de ensayos de escritorio y no se compilan por Arduino IDE.

## Secuencia de prueba
1. Compilar y revisar tamaño; no OTA hasta revisar. 2. Carga con VM desconectada; verificar dashboard y tres tópicos ROS2. 3. /locomocion, calcular 0.19 m/s, 0 rad/s sin movimiento; comprobar objetivo ~55.83 RPM por rueda, ~39.78% PWM. 4. Ruedas suspendidas y chasis fijado, corte VM accesible; determinar dirección adelante A/B en banco, y confirmar que A corresponde a I y B a D. 5. Probar orden recta de 5 s y STOP, confirmar corte watchdog por cierre de página, y corte al terminar. 6. Calibrar bajo carga, medir velocidades mínimas, máximas, giros, desviación y tiempos. El intervalo de LUT actual puede rechazar referencias bajas del Mamdani histórico (hasta 0.2 m/s); B03/B06 requieren resolverlo antes de integración. No considerar B01/B02 aprobadas hasta validación. El control manual fijo es un primer escalón; actualización dinámica de setpoints reservada a siguiente integración.
