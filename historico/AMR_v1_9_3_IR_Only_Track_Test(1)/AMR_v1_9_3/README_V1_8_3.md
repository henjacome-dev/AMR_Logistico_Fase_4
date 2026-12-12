# V1.8.3 — Dynamic Entry Hotfix

## Incidencia observada
MN.01-D01, misión 1763054163: origen D2 confirmado a 549 ms, patrón 111, PWM I/D 358/256 cuentas (aprox. 35/25 %), fases REGIME, resultado route_uncertain. El centrado dinámico de 800 ms no comenzó. Los ensayos 326846089 y 1111375331 registraron también 358/257 y 307/358 cuentas respectivamente. La condición V1.8.2 exigía 307/307.

## Cambios
- MotorBench: nueva condición de admisión para LOW (slot 1), sin pausa, ambos sentidos físicos hacia delante solicitados y aplicados, ambas fases REGIME. Tanto las consignas como el PWM aplicado deben estar dentro de una envolvente acotada: I 25–40 %, D 25–45 %, suma 55–75 puntos porcentuales, diferencia absoluta <=15 puntos, tolerancia de una cuenta para cuantización de suma y diferencia. Se admiten correcciones y valores intermedios dentro de la envolvente, no una estimación de velocidad real. Valores derivados de LOW de fábrica; no equivalen a validación física.
- Centrado dinámico: mantiene alimentación y converge hacia 30/30 mediante rampa existente (102 cuentas/10 ms nominales). El intervalo configurado incluye esta transición. No se vuelve a aplicar impulso.
- La llegada exterior recta usa la misma condición; el origen no incrementa el contador. No se amplían los perfiles habilitados.
- Se conserva `approach_settled_pwm` (exactamente 30/30 en REGIME). Campo nuevo `approach_dynamic_ready` (admisibilidad del PWM de entrada); en telemetría `route_approach_ready`. Eventos: 61 entrada admisible exacta, 63 entrada admisible con corrección, 62 entrada no admisible. El resultado lógico no certifica desplazamiento físico.
- Se mantienen detección 111, protecciones frontales y laterales, frescura, STOP, watchdog e interbloqueo de inversión. Se añade comprobación lateral al entrar en centrado dinámico desde FOLLOW. No se altera el algoritmo de giro, el perfil NVS, las políticas de eco ni las calibraciones existentes.

## Siguiente ensayo MN.01-D02
D2, Norte, LOW 30 %, exterior 010 (sensor central al inicio de los 8 cm), dinámica, centrado aislado, sin ensayo de giro. Centrado estático 0 ms; dinámico 800 ms exploratorios; impulso I/D 55/55 %, mantenimiento 100 ms, llegada máxima 2000 ms. Tiempos dinámicos de giro 0. Resto sin cambios. Zona despejada, corte accesible, comprobar tres ultrasónicos; conservar política estricta cuando sea viable, OPEN solo con confirmación y supervisión. Debe aparecer entrada admisible, fase center, y, si no hay otro fallo, route_center_done. Exportar JSON; medir error longitudinal del eje (negativo si falta avanzar), lateral y angular. No iniciar giros aún. Si falla, conservar JSON y no cambiar el tiempo hasta identificar la causa.

## Validación
`python tests/run_v183.py` (requiere g++, Python, Playwright y Chromium). 13 suites C++ y 8 Python. Incluye regresión de pares registrados y estados inadmisibles. No incluye SDK/compilación objetivo ni pruebas físicas. Consultar `tests/RESULTS_V183.txt`. Las versiones anteriores de README/resultados se conservan como historial.
