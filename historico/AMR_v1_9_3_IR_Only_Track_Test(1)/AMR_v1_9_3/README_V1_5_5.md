# AMR V1.5.5 — Soft Start & Dead Zone Compensation (experimental)
Base V1.5.4. Sin encoders. Canal B izquierda, canal A derecha. No cambia LUT, geometría, pines, micro-ROS, ACI, CBF ni las funciones del banco eléctrico original.

## Modos
- PWM directo (pwm): sin compensación, comportamiento de V1.5.4.
- PWM compensado (pwm_comp): referencia firmada, cero o 25–60% izquierda y cero o 20–60% derecha. Se rechazan referencias inferiores no nulas, no se elevan silenciosamente.
- Cinemático (kin): LUT original, con Soft Start; no extrapola RPM. El mínimo LUT sigue siendo 52 RPM izquierda y 32 RPM derecha. El modo se fija durante el ensayo.

## Perfil experimental
Cuando una rueda recibe referencia no nula desde PWM aplicado cero, inicia una subida de 102 cuentas cada 20 ms nominales (aprox. 9.97 pp). Piso del objetivo temporal de arranque: 563 cuentas (55.03%) izquierda, 358 (35.00%) derecha; si las dos ruedas están elegibles en el mismo instante y tienen igual sentido físico, ambas usan piso 563. No hay retardo intencional entre ruedas. El objetivo temporal es el mayor entre el piso y la referencia inicial (máximo 614 cuentas, aproximadamente 60%). Mantenimiento configurable 100–400 ms, inicialmente 200 ms, medido desde que se alcanza el objetivo temporal. Transición a referencia vigente con la rampa ordinaria seleccionada (por defecto 2 pp / 100 ms; para ensayos compensados se recomienda 5 pp / 20 ms). Una orden cero cancela el impulso y baja con la rampa ordinaria; una inversión obliga a pasar por cero y esperar al menos 100 ms antes de cambiar pines. STOP, watchdog nominal 500 ms, OTA, fallo PWM y límite de 15 s conservan corte inmediato STBY. No hay reintentos automáticos por falta de giro. No hay detección de bloqueo ni regulación de corriente. Los umbrales se ensayaron en avance sin carga; reversa y carga pendientes. Una rampa PWM no limita por sí sola la corriente instantánea. No usar sobre suelo todavía. Mantener ruedas suspendidas, chasis fijo y corte VM accesible. No prolongar ensayos bloqueados.

## Telemetría
Traza de 1024 eventos, 16 bytes por evento en el ensayo C++ de escritorio. Agrega fase de cada rueda (reposo, subida boost, mantenimiento boost, régimen/bajada, inversión), metadatos de compensación, duración y rampa ordinaria. Se mantienen las curvas de PWM objetivo de régimen y PWM aplicado; no son mediciones eléctricas. CSV agrega fase_I, fase_D, compensado, boost_hold_ms, rampa_paso_cuentas, rampa_intervalo_ms. Se conserva el último ensayo en RAM, exportar antes de otro. Sin encoders ni sensores de corriente incorporados.

## Instalación y prueba
Compilar AMR_v1_5_5.ino con la placa/partición anterior. Verificar memoria antes de OTA. VM desconectada durante OTA y primer arranque. Ctrl+F5 en /locomocion. Primero con VM desconectada verificar gráfica/CSV/STOP; luego ruedas suspendidas, modo PWM compensado, 5 pp/20 ms, hold 200 ms, referencia inicial cero. Aplicar I/D 35/35%, observar subida a 55/55% y transición a 35/35%; pulsar objetivo cero. Si falla un arranque, STOP inmediatamente. Registrar corriente visible ZK y tensión, no confundirlas con picos instantáneos. Probar arranques independientes, repetibilidad, inversión, STOP, watchdog y 15 s. Comparar con modo directo. No autoriza pruebas en suelo.

## Verificación local
Regresión del controlador V154 y casos V155 ejecutados en C++ con GPIO/LEDC/FreeRTOS y reloj simulados. Sintaxis JS comprobada con node --check e identificadores HTML referenciados verificados. No se ejecutó navegador interactivo, compilación Arduino real ni hardware. Ver TEST_V155.txt y TEST_V155_CPP.txt. API trace agrega dos campos por fila y metadatos; no usar una página de versión anterior en caché.
