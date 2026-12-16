# R14 — validación independiente HIGH / α=1,2

Cinco nuevas órdenes D4→A4 con bloqueo B4, Astra experimental, vmax nominal 0,193 m/s, parada CBF 120 mm. Se conserva el entrenamiento de 35 registros: **no reentrenar con estas cinco pruebas** para mantener su carácter independiente. Predicciones congeladas extraídas de `referencia_35/combinaciones_9.csv` (lineal para tiempo, polinómica de grado 2 para distancia de entregas). La carpeta referencia_35 reproduce las tablas de la campaña previa, sin sustituirla.

- Éxito de navegación: 5/5; 5 replanificaciones y 15 giros registrados.
- Tiempo acumulado del firmware: 30,4772 ± 0,4983 s (DE muestral); predicción 28,910708 s; MAE 1,566492 s; RMSE 1,628662 s.
- CBF frontal mínimo: media 103,8 ± 6,9785 mm; predicción 101,377422 mm; MAE 5,924516 mm; RMSE 6,695438 mm. Tres de cinco alcanzan 100 mm; fallan los registros 99 y 95 mm. Distancia bruta mínima media 107,8 mm, no intercambiable con CBF.
- Dictamen: validación experimental ejecutada y criterio de éxito superado; restricción de distancia no cumplida en todos los ensayos. No se certifica óptimo seguro. Colisiones no acreditadas por JSON; requieren observación del operador. No se ha validado Perfil Final ni llegada a cartulinas.
- Tiempo es suma de duraciones finales de submisiones; excluye pausas externas del supervisor. No equivale a tiempo extremo a extremo. CBF frontal no es distancia geométrica a cualquier obstáculo. No se estima R² de prueba porque la configuración es única y la predicción constante.
- No se considera esta campaña una evaluación antes/después controlada de 10+10.

Reproducción: `py -3 analizar_validacion.py` desde esta carpeta, Python estándar sin dependencias. Los cinco JSON originales se conservan byte a byte. `validacion_5.csv` y `metricas.json` son derivados reproducibles.
