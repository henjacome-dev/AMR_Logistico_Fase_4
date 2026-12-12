# AMR V1.7.0 — Intersection Management (B04/B05)
Base V1.6.4, con B03 y C07 validados funcionalmente por el operador (15 recorridos de 45 cm; 6 con desviación inicial). No modifica GPIO I/C/D=39/33/32, polaridad HIGH=negro, matrices PWM, boost, rampas, temporización C06 ni comunicación. No hay giros autónomos ni A* todavía.

## Uso supervisado (/linea)
Seleccionar perfil 25/40/50%, objetivo 1–3 nodos rectos, plazo 1–5 s (hasta 15 s para varios nodos o salida desde nodo inicial). Inicio normal 010; para salir de 111, marcar explícitamente salida desde nodo. El contador se reinicia a 0 al comenzar cada sesión; el nodo de origen no se cuenta. Dos muestras IR nuevas consecutivas 111 confirman el nodo. Si es el último, STBY bajo y resultado line_junction. Si es intermedio, sigue recto con PWM base, sin parar/rearrancar; en patrones de seguimiento aplica la matriz original. Rearme tras 150 ms desde entrada y 3 muestras nuevas 010 consecutivas. Si no se rearma en 1500 ms, parada line_exit_timeout. Estos tiempos son parámetros de diseño a validar en C08, no mediciones físicas. El contador no supone localización absoluta.

Protecciones anteriores: 000/101 persistentes (2 muestras inválidas), IR/frontal obsoleto, frontal inválido o <=200 mm, watchdog 500 ms, STOP, OTA y límite temporal local. Durante primera evaluación inválida se mantiene PWM aplicado y se congela rampa; no es frenado activo. Mantener corte físico accesible y supervisión, no cambiar pestaña durante movimiento. El dashboard distingue predicción local sin conteo de estado real, contador, fase y PWM aplicado. Registro de evento 30 nodo_confirmado en traza, con ms monotónicos relativos al inicio. No es odometría ni confirmación de centro del eje en el nodo.

## Pruebas de host reproducibles
Desde carpeta del sketch:
```
g++ -std=c++11 -Itests/stubs -I. tests/TEST_V170_CPP.cpp -o /tmp/amr170test && /tmp/amr170test
g++ -std=c++11 -Itests/stubs -I. -x c++ tests/TEST_V163_CPP.txt -o /tmp/amr170reg && /tmp/amr170reg
g++ -std=c++11 -Itests/stubs -I. -x c++ tests/TEST_V157_CPP.txt -o /tmp/amr170turn && /tmp/amr170turn
node tests/TEST_V170_UI.cjs
```
Pruebas host ejecutadas; no compilación completa para ESP32 en este entorno, ni validación física V1.7.0. Los archivos de pruebas previas son históricos; algunos scripts antiguos requieren fixtures de /tmp no incluidos. Los nuevos no dependen de ellos.

## Instalación y C08
Desconectar VM, compilar AMR_v1_7_0.ino con configuración anterior y OTA. Confirmar versión. Con ruedas suspendidas: confirmar 010, 111 inicial excluido, 111 confirmado 1 vez, 010 estable para rearmar, 111 final, STOP/watchdog/frontal/000/101 y timeout de salida. Luego en pista despejada: primero un nodo Slow, después dos nodos Slow con 10 s, luego tres nodos Normal 50 con 10 s si el tramo recto dispone de tres nodos reales. Repetir 3 veces cada caso antes de declarar C08 aprobado. Para arrancar desde nodo real debe verse 111, apuntando a tramo recto libre. Si no aparece 010 estable durante salida, detener y revisar geometría. No se autoriza giro durante cruce.
