# AMR V1.9.0 — Sensor-Guided Pivot Controller

Base: AMR V1.8.9 Adaptive IR Correction. Modo adicional `Sensorial — salida dinámica / giro IR sobre eje` (plan `hybrid=true,pivot=true`). El modo híbrido previo queda disponible. Los giros dinámicos de 90° en la salida exterior conservan el comportamiento de V1.8.9. No cambia el seguimiento normal ni la configuración NVS.

## Giro sensorial interior

- Centrado y parada previos según el modo híbrido. Desde el reposo, ruedas en sentidos opuestos; PWM grueso 40%, fino 35%, configurables. Rampa 51/1023 cuentas por 20 ms, sin impulso de arranque ni reinicios de rampa. PWM iguales no garantizan velocidades iguales ni giro geométricamente puro.
- Ignora candidatos antes de aplicar al menos 25% a ambas ruedas. Exige abandono del centro durante tres muestras frescas (000/100/001), y evidencia de aproximación por lado esperado o hueco 000. Los bits IR son I=1, C=2, D=4. 101/111 después de armar una rama o pérdida de una candidata antes de confirmarla producen aborto. La rama intermedia de 180° se cuenta sin parar; exige un segundo abandono. Para 180° se rechaza un plan si la rama perpendicular intermedia no existe en el mapa, porque puede haber extensiones externas sin modelar. Usar modo híbrido anterior en ese caso.
- En rama objetivo, reducción a PWM fino. Se detiene ante 010, o ante patrón con centro y lateral cuando ambos PWM finos se alcanzan y hay al menos tres muestras de candidato. Después de desenergizar, espera la pausa configurada y confirma patrón estacionario 010, 110 o 011 durante `alignMs` y `alignSamples`. Cambios de patrón reinician la confirmación. No vuelve a girar durante esta validación. En misión normal reanuda seguimiento; ensayo de un giro termina sin avanzar. No se cuentan nodos durante el giro.
- Límite de búsqueda: 90° 1500 ms (500–3000); 180° 2800 ms (1000–6000). No determina el éxito, solo aborta. Readquisición 1000 ms por defecto; pausa 150 ms, estabilidad 100 ms/3 muestras. Los límites y consignas son candidatos para pruebas físicas. STOP, watchdog 500 ms, frescura IR/US, protección frontal/lateral, interbloqueo y política de calibración supervisada heredados.
- La secuencia IR estima la rama, no mide ángulo absoluto. Una rama no detectada o una geometría distinta de la esperada puede invalidar la identificación. Verificar físicamente las cuatro direcciones y los retornos antes de misiones autónomas. No usar como garantía de posición.

## Nuevos eventos JSON

80 inicio giro sensorial; 81 abandono armado; 82 rama intermedia contada; 83 PWM fino; 84 rama objetivo detectada; 85 tiempo límite de búsqueda; 86 alineación adyacente estable (110/011); 87 secuencia ambigua o candidata perdida. 40 mantiene confirmación 010. El JSON incluye `pivot`, `pivotCoarsePWM`, `pivotFinePWM`, `pivotMax`, `pivotMax180`.

## Primera prueba MN.H10

D2 → C2 → C1, N, extensión exterior, MEDIUM, Sensorial, ensayo de un giro marcado. Centrado híbrido 730 ms; impulso centrado 55/55 y hold 100 ms; pausa 150 ms; grueso 40%, fino 35%, límite 90° 1500 ms, 180° 2800 ms. Readquisición 1000 ms, estabilidad 100 ms, 3 muestras. Pista libre y supervisión, preferir STRICT si lecturas válidas; CALIBRACIÓN solo si se cumplen sus condiciones de ensayo. Registrar JSON, patrón final, orientación y desplazamientos físicos. No cambiar tiempos estáticos ni dinámicos; no intervienen en giro interior sensorial.

## Validación de software

`python tests/run_v190.py` ejecuta 20 suites C++ y 9 Python/API/navegador. Resultados observados en `tests/RESULTS_V190.txt`. La última suite de comunicación se ejecutó por separado por límite del entorno. No se compiló con SDK ESP32 ni se realizó prueba física. Instalar abriendo `AMR_v1_9_0.ino` dentro de carpeta `AMR_v1_9_0`; recargar dashboard. `tools/pack_web.py` regenera los recursos comprimidos.
