# AMR V1.5.7 — Timed Maneuver / C06
Base: V1.5.6 (Communication Reliability). ESP32 clásico, mismo esquema de particiones.

## Cambios
- /locomocion: modo Maniobra temporizada · giro. PWM compensado, referencias físicas I=B, D=A, signos opuestos y ambas ruedas no nulas. Atajos izquierda -50/+50 y derecha +50/-50; rampa 5 pp/20 ms; boost 200 ms. Campos PWM numéricos aceptan centésimas, sujetos a cuantización LEDC 10 bits. Deslizadores mantienen paso de 1 pp.
- Duración entera 100–3000 ms (control HTML paso 10 ms), valor inicial 800 ms. El ESP32 cuenta desde habilitación del puente, incluyendo arranque/rampas; el worker revisa el plazo aproximadamente cada 10 ms, sin garantía de latencia máxima. Final: STBY bajo, PWM cero, rueda libre; no frenado activo.
- Se mantiene lease 500 ms, heartbeat independiente y guard de armado. No se aceptan actualizaciones durante una maniobra, ni desde API manual. No hay reintento ni reinicio automático. Heartbeat de una maniobra ya completada devuelve complete:true. CSV conserva duración programada y tipo de sesión; el evento fin_tiempo da tiempo real registrado por ESP32.
- Banco de motores y locomoción manual conservan máximo 15 s. Sensores, micro-ROS, OTA, canales, LUT y Soft Start se mantienen. En giro sobre eje el boost es individual (I 55%, D 35% como pisos, no 55/55 común).
- C05 conserva perfiles 60/60 y 60/58.59 como parámetros experimentales; no se impone corrección automática. C06 usa magnitud simétrica inicialmente.

## Instalación y comprobación obligatoria
Compilar primero con la misma versión de Arduino ESP32 y configuración previa. Confirmar tamaño de partición y mantener VM desconectada durante OTA. Recargar /locomocion sin caché. Verificar sensores, micro-ROS y STOP. Primero con ruedas suspendidas y corte físico accesible: seleccionar modo maniobra, izquierda, 800 ms; confirmar sentido, evento fin_tiempo, STBY bajo y CSV. Repetir derecha; probar STOP y pérdida de WiFi durante ensayo de 1200 ms. Confirmar modos anteriores. Solo después pasar a suelo despejado, supervisado, con corte físico VM accesible. No hay parada automática por obstáculos. No iniciar si los sentidos o tiempos no coinciden.

## Pruebas locales (no hardware)
- g++ con GPIO/LEDC/reloj/RTOS simulados: TEST_V154_CPP.txt, TEST_V155_CPP.txt y tests/TEST_V157_CPP.txt: PASS. Incluyen rechazo de duración/sentidos, referencias fijas, deadline 800 ms simulado, watchdog, STOP, OTA y regresión de 15 s.
- Node: TEST_V156_JS.cjs: PASS (simulación de transporte y DOM para modos anteriores).
- No se compiló el .ino para ESP32 (toolchain no instalada). No se probó OTA, servidor real, GUI física ni temporización de hardware. No se afirma precisión angular ni de parada física. La rueda puede seguir por inercia.

## Repetir pruebas host
Desde la carpeta del sketch: `g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V157_CPP.txt -o /tmp/amr157_test && /tmp/amr157_test`. Las stubs son exclusivamente para PC, no instalar en el ESP32.
