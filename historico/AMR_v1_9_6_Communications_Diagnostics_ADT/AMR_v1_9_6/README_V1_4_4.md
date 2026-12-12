# AMR V1.4.4 — SRE Motor Bench Edition

Derivado del sketch V1.4.3 real. Conserva ACI-AR, CBF, medianas, SRE, EOE, HTTP, WS y OTA. No incorpora aun seguimiento autonomo ni micro-ROS. El circuito RC de EN debe permanecer instalado. No se modifica el reinicio preventivo existente.

## Instalacion segura
1. Dejar VM del TB6612FNG sin alimentacion y motores desconectados; conservar cableado sensorial actual hasta actualizar. Compilar `AMR_v1_4_4.ino` con `ACI_Model.h` y `MotorBench.h` en la misma carpeta. Requiere Arduino-ESP32 clasico (WROOM, sin PSRAM en GPIO16/17) y WebSockets de Markus Sattler / Links2004; conservar board, particion OTA, credenciales y bibliotecas de V1.4.3. No se incluye binario compilado.
2. Cargar OTA con la configuracion habitual. Apagar y desconectar bateria y USB antes de cambiar cables. Trasladar OUT digital TCRT derecho GPIO25 -> GPIO39 (VN). Verificar OUT <=3.3 V; GPIO39 carece de pull-up interno, utilizar pull-up externo a 3.3 V si la salida es colector abierto. No conectar GPIO25 simultaneamente a OUT y PWMA. El diagnostico ADC sigue limitado a I/C (32/33).
3. Conectar driver segun tabla. STBY con resistencia 10 kΩ a GND; verificar que el breakout no tenga puente STBY fijo a VCC. Motor A izquierdo de repuesto, motor B derecho original. Retornos de potencia directos a GND del ZK, no a traves de pines de la placa ESP32. No alimentar desde USB y VIN simultaneamente. Verificar tension, proteccion de bateria y limite de corriente antes de conectar VM. No usar directamente bateria 2S para motores 3–6 V.
4. Con ruedas suspendidas y desconexion fisica de VM accesible, verificar primero con VM desconectado que STBY permanece bajo al arrancar y que los controles funcionan. Confirmar que la percepcion IR sigue correcta. Solo entonces conectar VM con fuente limitada a corriente segura; comprobar temperatura, tension y consumo. El TB6612 no tiene limitador activo de corriente; no bloquear ruedas. No fijar un limite elevado sin caracterizar los motores y regulador. Si no gira o suena mal, detener de inmediato.
5. Abrir http://192.168.4.1/motores desde el panel. Usar perfil P1; con DFS activo se bloquean ensayos para evitar incertidumbre del reloj PWM. Seleccionar A/B/ambos, duty y sentido electrico, confirmar ruedas suspendidas e iniciar. Empezar individual a 35%, observar si gira; si no, detener y revisar. Subir progresivamente solo tras validar corriente y traccion. No probar sobre suelo en esta version.
6. Marcar rueda y grabar con otro dispositivo o sin ocultar el navegador. Contar revoluciones SOLO durante tiempo energizado, excluyendo inercia posterior. Introducir vueltas manualmente; RPM = 60000*vueltas/tiempo_ms. No hay encoder ni medida automatica de RPM. El promedio incluye arranque, no es RPM estacionaria. Para medir velocidad estacionaria contar vueltas en una ventana de video dentro de los 15 s y calcular aparte. Corriente opcional es total a la salida del ZK, no individual si ambos motores o electronica estan conectados. Guardar y descargar CSV antes de recargar; no hay persistencia flash.

## Pinout
| TB6612FNG | ESP32/fuente |
|---|---|
| PWMA | GPIO25 |
| AIN1 | GPIO16 |
| AIN2 | GPIO17 |
| PWMB | GPIO26 |
| BIN1 | GPIO4 |
| BIN2 | GPIO22 |
| STBY | GPIO23 + pull-down 10 kΩ |
| VCC | 3V3 |
| VM | ZK 5 V (validar capacidad bajo carga) |
| GND | GND comun |
| AO1/AO2 | Motor I |
| BO1/BO2 | Motor D |

HC-SR04 F TRIG13/ECHO34, I TRIG14/ECHO35, D TRIG27/ECHO21. IR I32/C33/D39. TCS SDA18/SCL19. Mantener divisores ECHO y niveles IR de 3.3 V. Recomendada ceramica 100 nF entre terminales de cada motor, desacoplo local VM/VCC y 470 uF en VM si es compatible con la fuente; verificar lo ya presente en el modulo.

## Control y limites
PWM hardware LEDC 20 kHz / 10 bits, max 1023, 20–100% solicitado. 100% representa 1023/1024. Sentidos IN1/IN2 electricos, no avance/retroceso fisico hasta verificar montaje. Tarea independiente del HTTP, control cada ~10 ms, plazo 15 s, lease 2.5 s; salida STBY baja en parada, rueda libre (no frenado activo). Bloquea calibracion, ADC, cambio de perfil, modo TCS y CBF durante marcha; OTA corta STBY antes de iniciar. No se inicia automaticamente al boot. La parada por software no garantiza corte en caso de bloqueo total del procesador o fallo electrico. Mantener interruptor/desconexion fisica. El token local no es autenticacion fuerte, solo usar AP aislado y autorizado.

## Validacion
`VALIDACION_MOTORES.txt` contiene pruebas ejecutadas en escritorio con APIs simuladas, verificaciones de pinout, modelo ACI intacto y sintaxis de JS. No hay compilacion completa Arduino-ESP32, prueba OTA real ni validacion de temporizacion, corriente o hardware. Pendiente verificar placa y modulo reales, arranque con condensador y consumo bajo carga. No afirmar proteccion industrial.
