# AMR V1.8.9 — Adaptive IR Correction
Base exacta: AMR_v1_8_8_Post_Correction_Validation.zip. Abrir AMR_v1_8_9.ino en Arduino IDE. Recompilar y cargar mediante el procedimiento habitual; recargar el dashboard /mision. WebAssets.h regenerado.

## Control de readquisición híbrida
Patrones en orden I-C-D (bits internos I=1,C=2,D=4). 100/001: consigna gruesa 40%; 110/011: fina 30%; 010: desenergizar inmediatamente, validar en reposo. 000/101/111 o cambio al lado opuesto durante la actuación: abortar como antes. El sentido de motor no cambia: línea izquierda → motor derecho hacia delante y viceversa.

- `hybridCorrectionPWM`: grueso 35–50%, por defecto 40%.
- `hybridCorrectionFinePWM`: fino 25–50%, por defecto 30%, siempre <= grueso.
- `hybridCorrectionBoost`: impulso inicial 35–60%, por defecto 40%, >= grueso. Si la primera muestra es fina, su impulso se limita al PWM fino para no introducir un coletazo innecesario. Si cambia grueso/fino, se cancela el impulso pendiente y se continúa en REGIME (rampa existente 51/1023 counts cada 20 ms, aproximadamente 5 puntos porcentuales). Si vuelve al grueso en el mismo lado, aumenta gradualmente sin reimpulso. No se reinicia el presupuesto motriz.
- `hybridCorrectionHold`: 50–200 ms, por defecto 100 ms. `hybridCorrection`: 0–500 ms, por defecto 350 ms; ensayo siguiente 400 ms.
- Eventos nuevos: 45 nivel fino, 46 nivel grueso (también al inicio). JSON exporta el nuevo campo dentro de settings. El panel y API validan límites; clientes antiguos deben enviar el nuevo campo.
- Se conservan confirmación estacionaria, pausa, presupuesto total, STOP, watchdog 500 ms, interbloqueo, políticas de seguridad, perfiles NVS y parámetros de giro/centrado. No se modifican las rutinas de seguimiento ordinario.

## MN.H09 (ensayo propuesto)
Pista despejada, supervisión, STOP/corte físico accesible, sensores comprobados. MEDIUM 35%, exterior D2 norte, ruta D2→C2→C1, híbrida, ensayo de un giro, política CALIBRACIÓN supervisada solo si corresponde. Centrado interior 730 ms, giro estático izquierdo 600 ms, PWM giro 50/50%, pausa 150 ms; readquisición 1000 ms, estabilidad 100 ms, 3 muestras. Corrección 400 ms, gruesa 40%, fina 30%, impulso 40%, mantenimiento 100 ms. Guardar JSON, anotar coletazo, patrón final, ángulo y posición física. Si la corrección fina no mueve el robot, probar 35% fino sin variar lo demás. Para comparar contra MN.H08, fino=grueso=impulso=40% es referencia de consigna uniforme (la transición cancela el impulso, por lo que no es una réplica temporal exacta de V188).

## Validación
19 suites C++ y 9 Python/API/navegador superadas en host. La última prueba de navegador se ejecutó separadamente porque el comando conjunto alcanzó el límite de ejecución. Ver tests/RESULTS_V189.txt. Ejecutar `python tests/run_v189.py` (g++, Python, Playwright y Chromium en /usr/bin/chromium). Se hizo explícita la configuración histórica 45/55 en TEST_V186_CPP para conservar su escenario después de cambiar los defaults, y se ampliaron las pruebas API/navegador. No se compiló con SDK ESP32 ni se hizo ensayo físico. La suavidad, par de arranque al 30%, repetibilidad y pose real quedan pendientes; los sensores IR no prueban orientación absoluta. No se atribuye mejora física a los ensayos simulados.
