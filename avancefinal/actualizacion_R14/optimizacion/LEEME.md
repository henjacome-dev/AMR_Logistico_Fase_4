# AMR-001 — Optimización logística exploratoria, R14

## Reproducción
Se ejecutó con Python 3.13.5, pandas 2.2.3, NumPy 2.3.5, scikit-learn 1.8.0 y matplotlib 3.10.8. En Windows, abrir PowerShell en la carpeta descomprimida y ejecutar:

```powershell
py -3 -m pip install -r requirements.txt
py -3 analisis.py
```

## Datos y alcance
- `datos_reales.csv`: 29 órdenes físicas auditadas, sin muestras sintéticas. 15 éxitos, 14 fallos/cancelaciones, 26 replanificaciones.
- D4→A4: 23 intentos, 15 éxitos. D1→A1: 6 intentos, 0 éxitos. No mezclar ambas rutas para estimar tiempos de entrega.
- Tiempo de entrega: 15 misiones exitosas de D4→A4; tiempo sumado de etapas registrado por firmware, no necesariamente latencia extremo a extremo. Distancia frontal mínima CBF: las mismas 15 para el análisis principal; sensibilidad con 22 intentos D4→A4 con parada por obstáculo y los 29 intentos completos/incompletos.
- Las velocidades 0,123 / 0,150 / 0,193 m/s son nominales y no velocidades instantáneas verificadas; alpha 0,8 / 1,0 / 1,2. Se conservan los fallos para KPIs; no se convierten en entregas exitosas ni se imputan colisiones. En los 29 registros, la colisión es desconocida.
- Validación cruzada LeaveOneGroupOut por combinación velocidad-alpha; 8 grupos para las entregas y 9 para las otras bases de distancia. Los resultados sirven para comparación exploratoria de modelos, no son validación independiente de un óptimo ni una evaluación de generalización a nuevas rutas. Regresión lineal y polinómica con escalado dentro de cada fold; bosque de 200 árboles, mínimo 2 muestras por hoja, semilla 42. Referencia: media del entrenamiento por fold. La selección del modelo por MAE y su evaluación comparten CV, por lo que las métricas pueden ser optimistas.
- Malla 20×20 dentro de los parámetros nominales observados (0,123–0,193 m/s y alpha 0,8–1,2), además de las 9 combinaciones discretas. Los puntos intermedios son predicciones y no se presume que el firmware pueda ejecutarlos. LOW/0,8 carece de entregas exitosas, así que su predicción de tiempo es una extrapolación dentro del dominio factorial nominal. En particular, alpha puede estar limitado por el perfil de velocidad y no implica un cambio efectivo de PWM en todas las circunstancias.

## Resultados
- Tiempo: regresión polinómica, MAE 0,305420 s; RMSE 0,356728 s; R² 0,853537 (redondeados).
- Distancia en entregas: Random Forest, MAE 5,894 mm; RMSE 6,592 mm; R² -0,208. La media de referencia logra menor MAE (5,615 mm). El modelo de distancia no es fiable para certificar separación.
- Sensibilidad, distancia de los 22 intentos D4→A4 con obstáculo detectado: Random Forest, MAE 4,842 mm, RMSE 6,126 mm, R² -0,070; la referencia por media también obtiene menor MAE (4,664 mm).
- 0 de 400 puntos y 0 de 9 combinaciones discretas tienen distancia predicha >= 0,100 m en los dos análisis de D4→A4. Por tanto no existe óptimo factible en esta búsqueda, bajo estos modelos exploratorios. No demuestra imposibilidad física.
- Mínimo temporal sin restricción: v=0,174579 m/s, alpha=0,947368, t=27,039 s, distancia de entregas predicha 91,535 mm; no factible ni validado.
- Mayor distancia predicha en entregas: v=0,159842 m/s, alpha=1,115789, distancia 96,547 mm; tampoco factible.
- Mejor configuración observada por éxito global: HIGH/0,8, 4/5, tiempo exitoso medio 27,343 s, mínimo CBF de todos sus intentos 84 mm. Es una referencia para investigación, no un óptimo seguro.
- 4/15 entregas exitosas registraron distancia frontal mínima CBF >=100 mm. No se puede acreditar ausencia de colisiones.

## Archivos
`analisis.py`: programa reproducible; `metricas_cv.csv`: métricas por modelo y población; `predicciones_cv.csv`: predicciones fuera de grupo; `malla_400.csv` y `combinaciones_9.csv`: resultados de búsqueda; `resumen_factorial.csv`: KPIs por configuración; PNG: figuras de predicción y malla.

## Pendientes físicos
Una repetición MEDIUM/1,2 para completar tres intentos por combinación global, seis ensayos adicionales para cubrir D4→A4 con tres por celda (contando cancelaciones), mejora y validación de la separación, cinco órdenes nuevas de la configuración factible si se obtiene, verificación de colisiones, validación MLP embebida y comparación inicial–optimizada. No sustituir estos resultados con muestras sintéticas. 
