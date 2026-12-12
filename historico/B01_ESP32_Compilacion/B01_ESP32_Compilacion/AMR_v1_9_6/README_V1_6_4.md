# AMR V1.6.4 — IR Orientation Fix
Base: V1.6.3 Fast Response. Confirmada inversion fisica de los sensores laterales por el operador. Se corrige la asignacion al adquirir la lectura, no el sentido del motor ni la matriz de control.

I/C/D fisicos = GPIO39 / GPIO33 / GPIO32. HIGH=negro. Bit 0=I, bit 1=C, bit 2=D. Telemetria, CSV, diagnostico y controlador conservan orden logico I/C/D. Vista frontal D/C/I; vista superior I/C/D. El ADC conserva los GPIO32 y GPIO33 ya instrumentados; JSON adc=[null,central,derecho]; grafico y CSV de voltaje mantienen orden GPIO32, GPIO33. 101 indeterminado/parada, tambien en vista superior.

Sin cambios a LineFollower.h, MotorBench.h, MotorModel.h, Locomotion.h, MicroROS_AP.h. Slow Fast Response, boost, watchdog, STOP y giros C06 intactos.

## Instalacion
Con VM desconectada, abrir AMR_v1_6_4.ino, compilar con configuracion anterior y OTA. No alimentar VIN y USB simultaneamente. Confirmar version y refrescar navegador. Con potencia desconectada verificar negro solo en I=100, C=010, D=001. No intercambiar cables adicionalmente. Luego ruedas suspendidas, verificar correcciones y STOP/watchdog; solo despues prueba Slow 1 s en recta despejada, corte fisico accesible, frontal valido >200 mm. Si no coincide, detener y revisar asignacion real. No se autoriza movimiento por el dashboard de prediccion.

## Pruebas realizadas
- g++ -std=c++17 -I. -x c++ tests/TEST_V164_MAPPING_CPP.txt -o /tmp/amr164map && /tmp/amr164map: PASS. Tabla de pines y expresion pollIR extraidas del sketch, ocho combinaciones, tres perfiles, ADC 32/33.
- g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V163_CPP.txt -o /tmp/amr164reg && /tmp/amr164reg: PASS.
- g++ -std=c++17 -Itests/stubs -I. -x c++ tests/TEST_V157_CPP.txt -o /tmp/amr164turn && /tmp/amr164turn: PASS.
- Prueba UI V163 con serializer de referencia y sintaxis JS: PASS. No se ha compilado ni validado en ESP32. B03/C07 pendientes de validacion fisica.
