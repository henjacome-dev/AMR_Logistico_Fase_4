# V1.7.8-HF1 — Ventanas contextuales 101
Base exacta: V1.7.8 Intersection Recognition. Abrir AMR_v1_7_8.ino en su carpeta AMR_v1_7_8; el firmware y las cinco páginas muestran V1.7.8-HF1.

## Cambio funcional único
NodeTracker.h: ENTRY_101_MS y EXIT_101_MS pasan de 60 a 120 ms, para todos los perfiles y ambos modelos compatibles. No se modifica PWM, rampa, Soft Start, matriz de seguimiento (incluido Slow 25 %), selección predeterminada, elegibilidad de entrada, confirmación 111, rearme, recuperación, watchdog, seguridad ultrasónica ni timeout global de salida. Se mantiene el presupuesto acumulativo por tramo/por salida; no se renueva por alternancia de patrones. 101 no cuenta ni rearma; 101 sin contexto y durante recuperación conserva su respuesta de seguridad. La ventana mayor permite avance recto contextual durante más tiempo y puede aumentar el desplazamiento fuera de línea. Es un umbral nominal de evaluación, no garantía de tiempo físico de parada.

Los 60 ms de confirmación experimental de 111 (4 muestras nuevas) NO cambian. La ventana temporal de aproximación tampoco cambia. La interfaz actualiza el texto contextual a 120 ms; se regeneran los seis recursos gzip. Documentación y resultados de versiones anteriores son históricos; este archivo prevalece sobre sus ventanas de 60 ms.

## Verificación
Ver tests/RESULTS_V178_HF1.txt. Ocho suites C++ y cinco scripts Python (incluidos Chromium y gzip), con stubs y comunicaciones simuladas. Se ajustan las expectativas de timeout anteriores al nuevo valor y se añade TEST_V178_HF1_CPP.cpp: límites exactos 119/120 ms, muestras repetidas, acumulación, transiciones después de 90 ms y los cinco modos/perfiles. No se dispone de arduino-cli/toolchain ESP32 ni robot conectado; no se afirma compilación final ni validación física. La prueba histórica V163 sigue excluida por la incompatibilidad documentada en V178.

## Prueba física
Después de compilar y cargar, comprobar STOP/watchdog con ruedas suspendidas. En pista despejada y con corte VM accesible, comenzar en Slow 25 % modo normal, 2 nodos y 12 s máximos (origen 111 declarado), repetir 3 veces y registrar conteo real, errores 101, candidatos y rama correcta. Posteriormente repetir con 3 nodos y 15 s. No contar un 101 como nodo. No prolongar aún más la ventana sin medir las transiciones y comprobar que el robot no abandona la rama prevista.
