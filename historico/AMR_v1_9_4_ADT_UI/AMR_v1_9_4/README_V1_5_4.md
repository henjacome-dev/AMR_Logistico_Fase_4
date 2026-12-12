# AMR V1.5.4 — Dynamic Locomotion & Ramp Validation
Base V1.5.3. Sin encoders por decisión de diseño. B=izquierda, A=derecha; avance B IN1 alto, A IN2 alto. LUT sin carga provisional, sin cambios. Panel de sensores, calibración, ACI y micro-ROS sin cambios.

## Control dinámico
- Modo PWM directo firmado I/D ±60% (permite zona muerta exclusivamente para pruebas). Modo cinemático v/omega con LUT y límites existentes; permite referencia cero. No representa RPM reales.
- Sesión de hasta 15 s (antes 5 s), watchdog nominal 500 ms. Configuración de rampa 1–10 puntos porcentuales y 20–100 ms, fija durante sesión. Por defecto 2 puntos / 100 ms; normal 5 / 20 ms. El paso se cuantiza a cuentas de 10 bits (2% = 20/1023 ≈1.955%; 40%=409 cuentas, 21 pasos nominales, 2.1 s). Worker tiene granularidad nominal de 10 ms; no se garantiza temporización de tiempo real duro.
- Actualización de referencias por botón Aplicar o deslizadores si se activa explícitamente modo en vivo. Cambio de sentido: reducción hasta PWM cero y espera mínima 100 ms antes de invertir IN. No confirma detención mecánica; ruedas suspendidas exclusivamente. Objetivo cero: rampa descendente, sesión sigue armada. STOP, fin de sesión, watchdog, OTA y fallo LEDC: STBY LOW sin rampa, rueda libre. PWM cero con puente habilitado no equivale necesariamente a rueda libre. Mantener corte físico de VM accesible. No hay parada ultrasónica en modo manual.
- No se modifica cableado. No usar sobre suelo hasta validar seguridad y calibración bajo carga.

## Registro
ESP32 registra eventos a partir de esp_timer_get_time: inicio, actualización de consigna, escalón, parada y motivo. Búfer 1024 eventos (aprox. 16 KiB de RAM estática según alineación), entrega por lotes de 24 sin transmitir bajo mutex. CSV firmado en cuentas y porcentajes, secuencia y tiempo ms. Si se pierden eventos por desbordamiento se indica el hueco. Se conserva el último ensayo en RAM hasta nueva sesión o reinicio. PWM aplicado es el último duty comandado con éxito al periférico, no medición de tensión/corriente; en parada se informa cero por STBY bajo. No se miden RPM reales. CSV se genera en navegador, no en flash.

## Instalación y validación
Compilar AMR_v1_5_4.ino con configuración anterior. Verificar consumo antes de OTA. VM desconectada en actualización y primer arranque. Ctrl+F5 en /locomocion. Probar primero sin VM, luego ruedas suspendidas. Para P10: PWM directo I=D=0, paso 2, intervalo 100; armar, consignar I=D=40, aplicar, observar, luego I=D=0 o botón Objetivo cero, y exportar CSV. Validar P09, P11, P12 (nuevo límite 15 s), P13. P10 y B01/B02 no aprobados físicamente todavía.

Pruebas locales: C++ con stubs GPIO/LEDC/FreeRTOS y reloj simulado, Chromium con respuestas HTTP simuladas; no compilación Arduino real ni ensayo físico. Ver TEST_V154.txt. El banco original conserva sus límites y sesión de 15 s; la API de locomoción ahora requiere mode, step e interval en start; no compatible con clientes de locomoción anteriores. API de micro-ROS intacta.
