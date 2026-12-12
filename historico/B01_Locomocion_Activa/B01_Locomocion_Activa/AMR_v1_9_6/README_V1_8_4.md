# V1.8.4 — excepción lateral opcional para calibración

Motivación: MN.02-E01 (misión 4248107914), centrado dinámico 730 ms completado; `route_side_blocked` a 1489 ms, telemetría con FAULT izquierdo. La causa eléctrica del FAULT no fue establecida.

En /mision, Política ultrasónica: STRICT (por defecto), OPEN SPACE (sin cambios), CALIBRACIÓN — tolerar FAULT lateral (nuevo). Selección por misión, requiere confirmación de sensores y armado. Exclusivo a LOW 30/30 y centrado aislado o ensayo de un giro. El arranque sigue sujeto a las comprobaciones OPEN SPACE habituales. Durante aproximación, centrado y giro, se admite un FAULT lateral reciente solo si la última medición válida de ese canal es mayor que el umbral lateral. No se sintetizan distancias ni se cambia el estado del sensor. La excepción no se aplica al seguimiento normal de línea ni recuperación. Una distancia válida cercana, última distancia cercana/desconocida, STALE, protección frontal, watchdog, STOP, OTA y límites de maniobra permanecen bloqueantes. Durante un FAULT no se conoce la distancia actual: usar únicamente con espacio físicamente despejado, supervisión presencial y corte accesible. No usar como evidencia de seguridad ni para dataset A19.

Telemetría: `route_allow_side_fault`, `route_side_fault_seen` (máscara acumulada: 1=izq., 2=der., 3=ambos). Exportación JSON: `allow_side_fault`, `side_fault_seen_mask`. Eventos 64=fin de excepción, 65=izquierdo, 66=derecho, 67=ambos. Son eventos de admisión temporal, no distancias ni confirmaciones de que la trayectoria esté libre.

MN.02: D2 hacia D1, Norte, extensión 8 cm, LOW, dinámica, ensayo de un giro marcado, Horizontal primero. Centrado estático 0 ms; centrado dinámico 730 ms; 90° I dinámico 600 ms (exploratorio); PWM giro 50/50; impulso 55/55, 100 ms. Verificar sensores y zona antes de armar. Las calibraciones se introducen por misión. Si falla de nuevo, guardar JSON antes de cambiar parámetros.

Pruebas host: `python tests/run_v184.py`. 22 suites (14 C++ y 8 Python, incluyen API y navegador simulado). No se ha compilado con el SDK ESP32 ni probado físicamente. Las pruebas no certifican seguridad física.
