# Instrucción de transferencia para Astra

Trabaja sobre esta línea base reconstruida del **Astra RC25 original**, no sobre otra rama RC25. La instalación física con la que se obtuvo `success=1` es la autoridad final. Congelar la configuración exitosa, no introducir cambios colaterales y comparar toda propuesta contra el diff incluido. No volver a RC24 ni reescribir el algoritmo de seguimiento indiscriminadamente.

## 1. Mejoras incorporadas durante nuestra intervención

| Cambio | Implementación | Evidencia física y alcance |
|---|---|---|
| Centrado contextual de 101 | MotorBench.h, CENTER: permite 000/101 únicamente en ADT difuso híbrido, origen confirmado, nodo intermedio, centrado en movimiento, no dinámico, PWM de ambas ruedas asentado a 30% y tiempo restante. No amplía la ventana. | Eliminó aborto de D3 por 101; giro posterior ejecutado. No universalizar 101 como válido. |
| Salida contextual 111 | MotorBench.h, ACQUIRE: nodo conocido, origen confirmado, sin incertidumbre, giro de 90° con abandono acreditado, ruta normal; 111 estable en reposo autoriza salida recta MEDIUM; límite de 300 ms, no cuenta otro nodo; no certifica rumbo hasta evento 93. | B1 pasó de aborto inmediato en 111 a adquisición 010 y segunda replanificación. No aplicar a pruebas de medición ni a nodos desconocidos. |
| Evidencia de abandono ampliada | AdtTiming.h, Departure: 000/100/001 originales; 101 si no era inicial y transición entre lados opuestos 100/110 ↔ 001/011. Dos muestras nuevas consecutivas admisibles con ambas ruedas ≥25%; referencia inicial y reinicio por giro. | Corrige secuencias observadas en B3 (110→101→010) y A2 (110→011→110). No es medición del ángulo. No suprime el veto de abandono ni la exigencia final de 010. Contribución exacta en la misión exitosa no aislada. |
| CBF operativo 120 | Supervisor: 120 por defecto, rechaza 200 en rutas normales; 200 únicamente en mediciones especiales según protocolo original. | Evita que una omisión de --stop-mm desautorice retorno automático. El umbral de reevaluación sigue en 132 mm. |
| Adquisición 2000 ms | Supervisor stage: acquireMax=2000 en ruta; mediciones conservan 1500. Firmware admite hasta 2000. | B2 adquirió 010 a ~1701 ms tras inicio estimado de ACQUIRE (corte 1101, pausa 500, evento 93 a 3302). Con 1500 habría abortado. No extender indefinidamente ni cambiar PWM. |
| Calibración de pista | 550 ms centrado intermedio, 600 ms ambos giros, 500 ms retorno. | 8 giros y 3 checkpoints completados. Validación funcional, no metrología de 90° exactos. |

## 2. Invariantes no negociables de la línea base

- HIGH como techo de crucero en misión de referencia; no capar toda la misión a MEDIUM. Mamdani selecciona LOW/MEDIUM/HIGH; techo MEDIUM solo en aproximación a giro, LOW tiene prioridad. Conservar perfiles de seguimiento y matrices PWM de la instalación original, salida MEDIUM, reversa diferencial MEDIUM y suavizado LineDamping. No cambiar rampas, consigna nominal de giro 50%, impulso original 55%, centrado 30%, tiempos 550/600/600/500 sin un ensayo controlado y autorización.
- Giro ADT temporizado con rampa sincronizada Astra; 500 ms pausa previa/posterior; no contar nodos en adquisición. Acreditar abandono con IR fresco y motores energizados, validar transición; rumbo y conteo de giro únicamente al adquirir 010 en movimiento con al menos 3 muestras y 100 ms de estabilidad (y condición de movimiento original). No aceptar 111/101/000 como alineación final, ni 100/110/011/001 como alineación final normal. Los modos de medición conservan su semántica propia.
- CBF de navegación normal 120 mm, alpha 1.2, evaluación 5000 ms, reevaluación 132 mm y criterios de despeje originales. No recuperar el default operativo de 200. No utilizar FAULT como acreditación de despeje de un obstáculo ya confirmado. NO_ECHO/FAULT recientes conservan la política de fuera de alcance de Astra para control difuso, STALE conserva protección; no confundir esa política con prueba de espacio libre. No añadir veto ultrasónico global ajeno al contexto. Laterales informativos en misiones Mamdani. No desactivar protecciones existentes.
- Reversa contextual tras obstáculo persistente: solo sobre segmento conocido y corredor supervisado, retorno MEDIUM original y centrado 500 ms, límite 15 s; checkpoint autenticado al ID anterior, nodo/rumbo/patrón y motores detenidos según comprobaciones originales. A* acumula bloqueos, recalcula desde checkpoint, no impone número máximo global de replans ni plazo global (watchdogs por trayectoria activos), no autoriza 180° inmediato. No avanzar a ciegas ni contar un segundo nodo dentro de la misma intersección.
- Comunicación: HB nominal 95 ms; watchdog local 500 ms; timeout status PC 1500 ms; ACK solo informativo (no reintroducir timeout por ACK); preservar STOP físico, parada local y confirmación de detención. No alargar watchdogs para esconder interrupciones. No declarar resuelto el Wi-Fi por una sola misión.
- Conservar versión física funcional en copia independiente; cambios futuros en rama separada, diff revisable, una variable por ensayo, regresiones y verificación física. No mezclar nuestro RC25 de recuperación integral ni introducir búsqueda ciega de 000 sin un diseño seguro y validación separada. No modificar calibración como sustituto de diagnosticar fallos.

## 3. Resultado observado, no promesa de fiabilidad

- A4→A3→A2→B2, bloqueo C2; retorno a B2.
- B2→B1, bloqueo C1; retorno a B1.
- B1→B2→B3, bloqueo C3; retorno a B3.
- B3→B4→C4→D4→D3→D2, success=1, 78.625 s.
- 3 paradas y 3 replanificaciones, evaluación acumulada 15.005 s, métrica reverse_s=4.381 s; 19 cambios de perfil. Mínimos CBF 81 mm y bruto 84 mm; collision=UNVERIFIED.
- 8/8 giros adquirieron 010 en movimiento. 0/8 lecturas estables en reposo fueron 010; no afirmar precisión angular perfecta. R1 tuvo 0.7% de muestras 010, seguimiento lateral persistente. 2465 muestras rectas; variación de consigna diferencial original→suave 595→509 (14.45% menos en la métrica calculada, no comparación entre recorridos). Sin cambios rápidos de lado registrados.
- Quedan pendientes: estabilidad Wi-Fi (Status timeout y lease_lost anteriores), adquisición 000/101 y desviaciones persistentes, precisión geométrica del eje, caracterización de frenado y repetibilidad. La fuente es regulada fija 5 V según el usuario; caída de tensión no es causa demostrada.

## 4. Qué se solicita a Astra

Auditar la reconstrucción y conservar las invariantes antes de proponer mejoras. No generar otra versión por cada fallo, no cambiar velocidades ni tiempos sin evidencia, no desmontar los mecanismos que permitieron la misión. Identificar cualquier discrepancia entre el código y este documento, distinguir conclusiones de host de las físicas y entregar cambios futuros con pruebas reproducibles y rollback. La ausencia de telemetría original completa no autoriza inventarla.
