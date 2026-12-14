# Qué falló en RC24 y qué cambia en RC25

## Evidencia del robot

Se compararon MotorBench.h de Diagnóstico HTTP 1.9.6-b01h1 y del proyecto generado RC24, las cabeceras y registros de Diagnostico_RC24 y el supervisor del parche RC24. Las cuatro cabeceras de diagnóstico coincidieron con el proyecto activo. Los 39 JSON del RAR y del ZIP representaban los mismos registros. Se usaron 22 órdenes finales y se excluyeron los 17 parciales.

Las 22 órdenes A4 a D2 usaron HIGH, orientación inicial oeste, origen interior, alfa 1,2 y umbral CBF 120 mm. Ninguna completó el destino. Se registraron 46 tramos, incluidos 24 finales de tramo por retorno a un punto de control. Estos 24 retornos no son 24 llegadas al destino.

| Resultado final del firmware | Órdenes | Observación |
|---|---:|---|
| route_acquire_fail | 9 | 000 en adquisición tras el giro. Siete ocurrieron justo al volver a salir desde un punto recuperado. |
| line_lost | 4 | 000 durante la reversa. |
| line_recovery_timeout | 4 | Agotamiento del tiempo de recuperación en seguimiento. |
| line_obstacle | 3 | Dos en confirmación de obstáculo y uno tras la rotación. |
| route_uncertain | 2 | Uno en centrado con 101 y otro en confirmación de obstáculo. |

En una orden el supervisor también registró WinError 10054. La tabla usa el resultado terminal del firmware en el registro de ruta. Las cuatro pérdidas durante reversa siguen siendo un problema independiente.

### 57 giros iniciados

| Indicador de los eventos | Izquierda | Derecha |
|---|---:|---:|
| Giros de 90° ordenados | 37 | 20 |
| Tiempo observado entre eventos 5 y 6 | 600–601 ms | 610–612 ms |
| Primera salida aceptada en 100 | 29 | 0 |
| Primera salida aceptada en 110 | 2 | 0 |
| Primera salida aceptada en 001 | 0 | 16 |
| Primera salida aceptada en 010 | 0 | 0 |
| Sin evento 90 | 6 | 4 |

- En 44 giros el evento 73 se produjo con ambos PWM aplicados en cero. Un patrón lateral previo bastaba para indicar que el robot había dejado la referencia inicial. El nuevo criterio exige dos secuencias IR distintas sin el detector central, con ambos canales al menos al 25 % y descartando 101 y 111 como evidencia.
- La duración total de la fase TURN se repitió con poca variación. El inicio del máximo de la rampa en cambio ocurrió entre 130 y 160 ms. Se calculó como primer evento 70 con magnitudes de 563 cuentas a la izquierda y 512 a la derecha, en sentidos opuestos.
- De 57 giros, 47 tuvieron un patrón estable con el robot detenido y pasaron a seguimiento con un patrón lateral. En el resto hubo nueve fallos de adquisición y una parada por obstáculo. Ninguno de los 47 registró el evento 93 de centrado en movimiento. RC24 saltaba de la primera lectura estable al seguimiento, también después de recuperar un punto de control. El estado de salida admite patrones laterales para rearmar el conteo.
- Que el lateral coincida con el sentido del giro es compatible con un giro corto. También puede influir la posición del eje antes de girar, la orientación de llegada, la anchura de la línea o el deslizamiento. No hay registro de ángulo, recorrido individual ni pose. Se necesita la prueba del eje antes de modificar el tiempo de rotación.

## Cambios en el código

**AdtTiming.h y MotorBench.h.** Para el giro ADT híbrido difuso a 50/50 se conserva la secuencia nominal de diagnóstico. El canal B mueve la rueda izquierda y el A la derecha. Los ejes físicos giran en sentidos opuestos. Se conservan las consignas de 600/610 ms, la pausa de 500 ms antes y después, y el impulso inicial asimétrico. La subida se programa a 30, 50, 70, 90, 110 y 130 ms desde el inicio del giro. Se aplica un único escalón de hasta 102 cuentas por llamada con separación mínima de 10 ms si hubo retraso. Se mantienen los 200 ms de sostén después de alcanzar el máximo. El giro no se prolonga para recuperar retrasos. Si no alcanza el régimen esperado, termina en parada.

**Adquisición.** Al terminar el giro, el patrón válido y estable permite iniciar una corrección hacia delante con la matriz de cruce MEDIUM guardada. El patrón lateral ya no acredita por sí solo que se corrigió el rumbo. Como en diagnóstico, se esperan al menos 150 ms de avance ordenado y después un 010 continuo durante 100 ms con al menos tres muestras distintas. Se actualizan el rumbo y el contador de giros al confirmar el evento 93. La ventana completa de adquisición sigue siendo de 1500 ms. Con 000 en reposo se espera sin alimentar las ruedas. En movimiento de adquisición, 000, 101 o 111 detienen la maniobra. Esta regla no altera el tratamiento específico de un cruce confirmado durante CENTER ni la recuperación de línea de FOLLOW.

**LineDamping.h.** El ajuste actúa solo en seguimiento regular hacia delante. Mantiene la selección Mamdani y aplica una fracción de la diferencia entre la consigna de recta y la de corrección de cada rueda. Se conservan las matrices de los perfiles guardados.

| Lectura física I-C-D | Respuesta en modo suave |
|---|---|
| 010 | Regreso inmediato a la consigna neutra del perfil. |
| 110 / 011 | 35 % de la corrección al inicio, o 20 % si cambió de lado en 100 ms. Luego 55 % a 30 ms, 75 % a 70 ms y 100 % a 140 ms de permanencia del lado. |
| 100 / 001 | Corrección completa desde la primera lectura. |
| 000 / 101 / 111 | La máquina de estados original conserva el control. |

Por ejemplo, en MEDIUM el patrón 110 de seguimiento pide 35/45 %. La primera corrección suave pide 35/39 % por redondeo. Una lectura extrema izquierda 100 mantiene 35/50 %. El cambio de consigna y el PWM aplicado pueden diferir por las rampas. Se restablece la memoria del ajuste al pasar por cruces, giro, adquisición y recuperación. No se aplica a reversa.

**Supervisor.** Se propone MEDIUM con CBF a 200 mm para el primer ensayo. RC24 usaba por defecto HIGH y 120 mm. El supervisor verifica antes de preparar el arranque que el firmware confirmó el tipo de ensayo, el modo de seguimiento y los tres tiempos. El ajuste fino de tiempos y el registro se realizan por orden. No hay escritura de calibraciones nuevas en NVS. El planificador, la reversa, el módulo de obstáculos y la concesión de 500 ms se mantienen. La replanificación existente requiere la configuración específica de retorno a 120 mm previamente validada. No se usó en los nuevos ensayos de medición.

## Verificación en escritorio

| Prueba | Resultado | Interpretación |
|---|---|---|
| Siete suites preexistentes V190 a V196 | Aprobadas | Cobertura parcial de giros previos, perfiles, eventos, STOP y comunicaciones. |
| Pruebas RC25 de control | Aprobadas | Ambas direcciones, dos perfiles, cinco patrones de entrada en adquisición, duplicados, vencimientos, control de PWM y reanudación tras un retorno simulado. |
| Supervisor y funciones de preparación y registro extraídas del .ino | Aprobadas | Seis combinaciones de orden, dos modos de línea y tres tipos de ejecución, más rechazos de ajustes inválidos. |
| Nueve previsualizaciones | Aprobadas | Cuatro planes aceptados y cinco inválidos rechazados. |

Con 500 secuencias sintéticas idénticas de ciclos entre 9500 y 10500 microsegundos, el tiempo al máximo de la rampa, expresado en ms enteros, fue de 131 a 188 ms en RC24 y de 130 a 140 ms en RC25. Las medianas fueron 159 y 131 ms. Con ciclos ideales de 10 ms ambos alcanzaron el máximo a los 130 ms. Esta es una prueba del programador de la rampa. Las distribuciones sintéticas no representan los tiempos medidos en las misiones.

En 140 muestras artificiales MEDIUM a intervalos de 10 ms se repitió veinte veces la secuencia de lecturas 010, 110, 110, 010, 011, 011, 010. La suma de cambios absolutos del diferencial PWM derecho menos izquierdo bajó de 800 a 164 puntos porcentuales. Este resultado depende de la secuencia y no cuantifica el vaivén físico.

Las pruebas usan sustitutos locales para Arduino, FreeRTOS, LEDC y eFLL. No validan el SDK real, la inferencia de eFLL, latencias del ESP32, Wi-Fi, tracción ni precisión angular. Para repetirlas se necesita Python 3.10 o posterior y g++ con C++17. Desde la carpeta principal ejecuta `python Pruebas/probar.py`. El código comparar_rampa.cpp también admite compilación contra las cabeceras RC24 originales para reproducir la comparación.

## Cómo leer las tablas

- El análisis considera el orden de bits físico izquierda, centro, derecha. En el valor interno, el bit menos significativo representa la izquierda. Importa las columnas IR como texto.
- Los códigos 3, 5, 6 y 7 representan centrado, comienzo de giro, corte de potencia del giro y adquisición. El 73 registra el abandono de la referencia, el 90 un patrón estable en reposo, el 91 el inicio de la corrección de salida y el 93 la confirmación de 010 en movimiento. El 121 marca el final del ensayo de centro y el 123 el de giro.
- En la tabla de giros, los tiempos de los eventos 73 y del máximo se miden desde el inicio de TURN. El tiempo al centro parte del evento 91. Una celda vacía indica que faltó el evento o el dato.
- Las métricas de recta se calculan en el firmware con lecturas IR nuevas. El porcentaje central usa 010 y el de extremos usa 100 más 001. Un cambio rápido de lado requiere que la última observación lateral contraria haya ocurrido hasta 250 ms antes. Se informa por 100 muestras. La variación de las consignas se calcula antes de la rampa. RC24 no guardaba estos contadores, por lo que sus columnas quedan vacías. La comparación física apropiada usa RC25 con los dos modos en la misma pista.
