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

## Avance 4 — Fase 3, bloques I/J
Ejecutar `notebooks/05_clasificacion_validacion.ipynb` después de 01–04. Cuatro modelos sobre r, b, G_C, con StandardScaler ajustado dentro de cada fold; línea base de tono fijo (30, 90, 180, 300 grados). CV5 estratificada en las 560 muestras de entrenamiento, 448/112 por fold; semilla 42. Los cinco métodos alcanzan 100 % de exactitud y F1 macro 1 en CV, validación y prueba interna. En alta: kNN 75 %, árbol 50 %, SVM 75 %, MLP 100 %, umbral HSV 100 %. F1 macro en alta: 0.6667, 0.375, 0.6667, 1, 1 respectivamente. La MLP es la mejor opción entrenable para estudiar despliegue (página 14 permite MLP o árbol); el umbral fijo iguala su exactitud observada y es más rápido en este entorno. No afirmar superioridad de MLP frente a HSV. El margen del amarillo hacia 90° es pequeño (mínimo 2.317° en alta), y faltan otras alturas y sesiones. No hay validación prospectiva ni medición en ESP32. La CV es condicional a la selección F/G, no anidada; las filas de una captura no son independientes.

Resultados: `resultados/IJ_comparativa_final.csv`, `IJ_cv5_folds.csv`, `IJ_cv5_resumen.csv`, `IJ_control_iluminacion.csv`, `IJ_metricas_particiones.csv`, `IJ_metricas_estaciones.csv`, 20 matrices de confusión, 3 gráficas y tiempos individuales. `datos/IJ_folds.csv`, `IJ_predicciones_cv.csv`, `IJ_predicciones.csv`; cuatro modelos `.joblib` con escalador. Medición de latencia de extremo a extremo RGBC→etiqueta, 1000 llamadas unitarias por método, un hilo, 100 calentamientos; entorno Linux AMD EPYC 9V74, no la PC del usuario. Los tiempos deben repetirse en Ubuntu local.

### Ejecución local (Ubuntu/WSL, desde la carpeta extraída)
Con conexión a Internet para instalar dependencias (si no están disponibles):
```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python -m ipykernel install --user --name amr-avance4 --display-name 'AMR Avance 4'
jupyter notebook
```
Abrir 05 y ejecutar todas las celdas con el kernel AMR Avance 4. Para reconstruir datos/modelos, ejecutar 01–05 en orden. No cargar joblib de una versión distinta: reentrenar con el notebook. Los notebooks previos se preservan del paquete H; 05 se ejecutó íntegramente aquí, no se reejecutaron 01–04 en esta revisión. En Ubuntu 3.10 instalar versiones compatibles resueltas por pip, que pueden diferir de las del entorno de generación. El bloque K requiere órdenes experimentales válidas, no incluidas ni simuladas aquí.

## A15 — Ampliación a dos alturas
Ejecutar `notebooks/06_A15_validacion_altura.ipynb` después de 01–05. Incluye 400 lecturas a 50 mm (100 por estación), conserva los originales y los modelos sin reentrenar. Los CSV ampliados llevan prefijo A15. Altura original de 150 mm confirmada por el operador. Iluminación nueva no confirmada; D03 independiente y pendiente de oscuridad. No sobrescribir los CSV históricos con los ampliados si se quiere reproducir la evaluación original.


## D03 — Adenda de calibración óptica
Ejecutar notebooks/07_D03_rango_util.ipynb después de los seis anteriores. Incluye tres capturas independientes, umbral operativo provisional C >= 60 y C < 16128 (preventivo, condicionado a ATIME=0xEB), auditoría de las 1600 lecturas y validación de E4 protegida sin reentrenar. No mide ruido oscuro ni acredita todo el intervalo continuo. Se adjunta el ZIP de evidencias de ejecución local J sin modificar. El notebook 07 fue ejecutado en el entorno de análisis, no en el PC del usuario.
