# Evaluación preliminar de diferencias simulación–realidad

## Evidencia física recuperada (no comparación antes/después)

Fuente: `Astra_RC25_BASE_EXITOSA(1).zip`, AMR_RC25/LEEME.md y Transferencia/evidencia_mision.csv; Fase C, `diagnostico_tramos.csv` y `RC25_resumen_transcrito.csv`.

- RC24: 22 órdenes históricas de diagnóstico; 9 route_acquire_fail, 4 line_lost, 4 line_recovery_timeout, 3 line_obstacle, 2 route_uncertain. Son estados terminales, no clasificación demostrada de causas raíz. No constituyen una muestra factorial ni una campaña de impacto.
- RC25: A4→D2, 78,625 s, HIGH, consigna modelada 0,17253999 m/s, tres replanificaciones, tres retornos con checkpoints y ocho giros confirmados con 010, éxito reportado. Colisión no verificada; falta JSON integral y distancia mínima. El ZIP es una reconstrucción de la versión exitosa, no copia binaria de la instalada. No hay evidencia estadística de repetibilidad.

## Hipótesis de brecha (por verificar)

| Factor | Evidencia o motivación | Posible efecto | Control comparativo |
|---|---|---|---|
| Geometría | Recap: nodos de 45 cm frente a 30 cm del enunciado | Distancias y tiempos no comparables si el simulador conserva 30 cm | Actualizar mapa o normalizar con explicación; verificar geometría del simulador |
| Seguimiento y adquisición IR | Tres canales activos; estados terminales RC24 | Pérdida de línea, giros y recuperaciones consumen tiempo | Registrar tramos, giros, condiciones de iluminación y confirmaciones |
| Motor y tracción | Consignas modeladas; no nuevas mediciones bajo carga | Deslizamiento, zona muerta PWM, diferencias entre velocidad ordenada y real | Medir velocidades y tiempos con igual carga; no asumir caída de batería sin evidencia |
| Ultrasonido | Distancia frontal reportada, no separación global | Ruido, filtrado y latencia de reacción pueden alterar frenado | Igual definición y unidades de distancia; registrar fuente y umbral |
| Replanificación | Misión RC25 reporta 3 replanificaciones | Coste de parada y reversa no necesariamente modelado en simulación | Mismos obstáculos y orientación, medir duración de las recuperaciones |
| Integración y rodeo | Integración aún inestable; rodeo descartado por el usuario | La ruta alternativa requiere retorno y bloqueo, no rodeo local | Documentar como limitación; no atribuir equivalencia oficial sin aceptación docente |

Fuentes: recap adjunto, secciones de discrepancias físicas y evaluación final; LEEME RC25; CSV de diagnóstico Fase C. No se inspeccionó un archivo bruto de simulación logística equivalente en los paquetes disponibles. Por tanto, no se informa una brecha numérica simulación–realidad, ni un porcentaje de mejora, ni una tasa de colisiones cero. Las hipótesis anteriores no constituyen causas verificadas.
