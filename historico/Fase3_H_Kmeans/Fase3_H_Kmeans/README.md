# Avance 4 — Fase 2 · D01–D06 y E01–E12

Ejecutar `notebooks/01_auditoria_limpieza.ipynb` y luego `notebooks/02_caracteristicas.ipynb` de principio a fin. Ambos notebooks conservan resultados ejecutados. Dependencias: pandas, numpy, matplotlib, jupyter, ipykernel. En Ubuntu, preferir un entorno virtual con `python3 -m venv .venv`, `source .venv/bin/activate`, `pip install pandas numpy matplotlib jupyter ipykernel`, `jupyter notebook` (requiere Internet para instalar dependencias).

- `datos/color_crudo.csv`: copia del original, 1200 filas.
- `datos/color_limpio.csv`: salida D; criterios de saturación provisionales (ATIME=0xEB histórico), límite inferior de C pendiente.
- `datos/color_caracteristicas.csv`: 19 columnas originales + 8 calculadas, 12 entradas candidatas en total. H en grados, S en [0,1].
- `resultados/`: auditoría D, pruebas numéricas E, estadísticas, sensibilidad descriptiva y gráficos.

No se imputan alturas ni se añaden muestras sintéticas. Una altura física sin mm documentados. Análisis de iluminación descriptivo, no selección ni ajuste de modelos. Para F/G reservar una iluminación y ajustar selección y escalado exclusivamente sobre entrenamiento. No utilizar metadatos como entradas. El dataset de órdenes todavía falta.

## F/G — Selección y normalización
Ejecutar `notebooks/03_seleccion_normalizacion.ipynb` después de 01 y 02. Se reservan las 400 muestras de iluminación alta. Las otras 800 se dividen en 560/120/120, estratificadas por estación (semilla 42). Selección exclusiva sobre entrenamiento: r, b, G_C. Comparación MLP 3–8–4: RGB crudo 25 % y seleccionadas 100 % en alta. Ambos modelos 100 % en prueba interna; las muestras de una misma captura son correlacionadas y no representan experimentos independientes. No se afirma generalización a otra altura o sesión. El notebook explica los criterios de selección y exporta predicciones, matrices, métricas y modelos con normalizador.

Para Fase 3 utilizar `datos/color_procesado.csv` sin escalar y ajustar el escalador dentro de cada fold. Los CSV normalizados reproducen solamente esta evaluación. Mantener alta reservada si se realiza selección/ajuste adicional. Los modelos joblib requieren versiones compatibles (cargar únicamente archivos de confianza). Ejecución verificada en Python 3.13.5, NumPy 2.3.5, Pandas 2.2.3 y scikit-learn 1.8.0; Ubuntu 3.10 puede necesitar versiones compatibles distintas y reentrenamiento. No se ha probado en el Ubuntu del robot.

Pendientes: D02–D03 confirmación óptica; D07–D08 dataset real de órdenes; segunda altura real. F/G completados de forma provisional para datos disponibles. 

## Avance 4 — Fase 3, bloque H
Ejecutar `notebooks/04_kmeans_PCA.ipynb` después de los tres notebooks de fase 2. Usa las particiones congeladas de color_procesado.csv. K-means k=2..6, 50 inicializaciones, semilla 42. Codo y máximo de silueta seleccionan k=4. ARI entrenamiento/validación/prueba=1; iluminación alta=0.71274298 (E2 y E4 comparten clúster). PCA 2D explica 99.9061% de varianza de entrenamiento. Resultados en resultados/H_*, asignaciones en datos/H_clusters_PCA.csv, modelo en modelos/H_kmeans.joblib. Una altura real; muestras correlacionadas; características seleccionadas mediante etiquetas en fase 2. No implica validación prospectiva ni reconocimiento autónomo en ESP32.
