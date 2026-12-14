# AMR-001 | Fase F — Acreditación computacional de A* y replanificación

## Uso seguro y reproducible

Python 3.10+ recomendado. `python -m pip install -r requirements.txt`, luego `python acreditar.py`. El banco funciona sin robot, Wi-Fi ni puerto serie. El supervisor original se prueba sustituyendo el transporte y la ejecución física por fixtures; no se usa el comando de movimiento real. Los CSV de pruebas NO deben incorporarse al dataset de órdenes físicas de las fases C–E. Los scripts originales se conservan como referencia: no ejecutar el supervisor original sin `--preview` para una demostración offline.

## Fuentes y trazabilidad

`original/` contiene copias byte a byte de los cuatro scripts del ZIP Astra_RC25_BASE_EXITOSA(1).zip. Los hashes SHA-256 figuran en `resultados/resumen.json`. La base es una reconstrucción exitosa reportada, no una copia binaria verificada de la instalación física. `evidencias/` conserva el LEEME, la doctrina y el CSV transcrito de la misión histórica. No se incluyen credenciales ni cambios de firmware. El A* usado es `planner_v110.py`; `AS07_stage.py` es referencia histórica y usa bloqueo de aristas, mientras que el planificador RC25 actual bloquea **nodos completos**. No confundir ambos modelos.

## F01 — Validación de A*

Grafo de 16 nodos, 24 conexiones no dirigidas, costo unitario por tramo. Estado `(nodo, rumbo)`; el rumbo se codifica N/E/S/W. Transiciones a vecinos ortogonales, exceptuando nodos bloqueados y giro inmediato de 180°. Heurística Manhattan `h = |fila-fila_destino| + |columna-columna_destino|`, admisible y consistente porque cada transición cambia la distancia Manhattan en una unidad y cuesta 1. No minimiza directamente tiempo ni número de giros. La referencia BFS independiente genera vecinos con coordenadas y valida distancia óptima en estados con rumbo.

960 casos nominales y 13.440 con un nodo bloqueado distinto de los extremos: 14.400 comparaciones, todas coincidentes (14.288 rutas, 112 sin solución). El banco usa inicio interior, cuatro rumbos y todos los pares ordenados distintos. No se afirma cobertura exhaustiva de bloqueos múltiples ni ejecución física.

## F02 — Replanificación supervisada

Pseudocódigo conceptual del supervisor existente:

```text
bloqueados ← conjunto inicial
mientras no llegue al destino:
    ruta ← A*(nodo_actual, destino, rumbo, bloqueados)
    ejecutar tramo de misión
    si llegada confirmada al destino: terminar
    validar checkpoint (ID, pose, IR fresco, PWM cero, eventos de centrado)
    si checkpoint inválido: abortar
    agregar nodo siguiente a bloqueados
    actualizar nodo y rumbo desde checkpoint
    si no hay ruta alternativa: terminar sin iniciar otro tramo
    vincular siguiente misión al ID previo
```

Se ejercita `main()` original con ejecución de tramo y transporte sustituidos por fixtures: tres bloqueos acumulados, rechazo de checkpoint inválido y escenario sin ruta. Se comprueba el flujo lógico, no los sensores, motores, HTTP ni WebSocket. Los checkpoints virtuales son deliberadamente sintéticos. 17 pruebas específicas PASS (5 entradas/límites A*, 9 rechazos de checkpoint y 3 pruebas de supervisor). El supervisor usa `center_candidate`, no el helper histórico `checkpoint` del planificador.

## F03 — Reconstrucción del caso histórico

Origen A4, destino D2, bloqueos C2 → C1 → C3, retorno a B2, B1, B3 respectivamente. La secuencia calculada coincide con los prefijos documentados en `DOCTRINA_NO_NEGOCIABLE.md`. Se genera `secuencia_replanificada.csv` y `rutas_replanificadas.png`. Los tramos topológicos reconstruidos no incluyen las incursiones parciales hacia obstáculos, reversa ni maniobras; no calcular distancia física total a partir de ellos.

El registro de transferencia reporta 78,625 s, SUCCESS=1, tres retornos, tres replans y ocho adquisiciones 010, mínimo CBF de 81 mm, mínimo bruto de 84 mm, colisión UNVERIFIED. No se dispone del JSON integral original y no se afirma cero colisiones, separación de 10 cm, repetibilidad ni validación integral. El umbral de 10 cm de la optimización es una restricción de predicción; la observación histórica no es prueba de cumplimiento de dicha restricción. El rodeo físico no se realizó: la estrategia es retorno y ruta alternativa. No equivale al requisito explícito de rodeo salvo aceptación docente.

## F04 — Evidencias y entregables

- `comparacion_astar_bfs.csv`: 14.400 casos y costos de ambos algoritmos.
- `pruebas_checkpoint_supervisor.csv`: 17 verificaciones específicas.
- `secuencia_replanificada.csv`: cuatro etapas computacionales de la misión.
- `rutas_replanificadas.png`: figura para informe o exposición.
- `preview_original.txt`: ejecución real de la CLI original en modo offline.
- `resumen.json`: resultados y huellas de código.

En el informe distinguir resultados computacionales (este banco), evidencia histórica física (transcripción) y validación física pendiente. El paquete no modifica la locomoción ni reclama resolver el problema actual de integración.
