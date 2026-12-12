# AMR logístico — Avance 4 | Datos y aprendizaje
Actualización 11-12-2026. A16/D05/RV07/RV08/RV09/RV11.

## Datos definitivos de color
`datos/color_crudo.csv`, `color_limpio.csv`, `color_caracteristicas.csv` y `color_procesado.csv`: 1600 filas (400 por estación). 1200 a 150 mm, 400 a 50 mm. A 150 mm: baja/normal/alta, 100 por estación y condición. A 50 mm: normal, confirmado por el operador. No factorial completo. Firmware histórico 1.4.2, segunda altura 1.9.6; no se puede aislar altura de sesión y firmware. Metadatos de protector histórico no documentados. E3 etiqueta histórica Produccion, estación oficial Empaque; se preserva la etiqueta original. Las capturas originales y los archivos `*_historico_150mm.csv` se preservan; el CSV histórico crudo conserva metadatos originales, incluso altura vacía. D03: tres capturas independientes, 300 lecturas fuera del dataset clasificatorio.

## Pipeline reproducible
Ejecutar notebooks 01–08 en orden. 01–05 usan archivos `*_historico_150mm.csv` para reproducir las particiones/modelos originales sin contaminación por datos posteriores. 06 construye A15 y evalúa las 400 lecturas externas sin reentrenar. 07 calibra y audita D03. 08 consolida nombres oficiales y recalcula IQR. Los resultados IQR1600_* son la auditoría ampliada; los resultados anteriores sin prefijo son históricos. `color_procesado.csv` incluye partición de cada fila. `color_caracteristicas.csv` incluye 12 candidatas (RGBC, r,g,b,H,S,R_C,G_C,B_C). `color_limpio.csv` conserva 1600 filas. Los CSV normalizados y particiones de F/G corresponden al experimento histórico de 1200 filas, no al conjunto ampliado.

- D02: saturación condicional a ATIME=0xEB (50.4 ms), ganancia 4x documentada en historial, fuente V1.4.2 no disponible. Saturación 21504; preventivo C < 16128. D03: mínimo operativo observado 60 (rojo, LED encendido, barrera lateral, sin luz ambiente); no es medición de ruido oscuro ni garantía del intervalo completo. C observado 86–8740 en clasificación. 0 descartes. IQR 1.5: 400 marcadas por estación (todas alta), 22 por estación/altura, 137 por estación/altura/iluminación; no se descartan por IQR sin prueba de error. No hay datos sintéticos.
- F/G: alta reservada (400); baja/normal 800: 560/120/120 estratificadas por estación, semilla 42; selección sobre train r,b,G_C, escalado train. MLP RGB 25% y seleccionadas 100% en alta.
- H: K-means k=2..6, 50 inicializaciones, k=4 por codo y silueta, silueta 0.97051; ARI interno 1, alta 0.71274; PCA 2D 99.9061% de varianza de entrenamiento. Características seleccionadas previamente con etiquetas.
- I/J: kNN, CART, SVM RBF, MLP 3–8–4, umbral HSV. CV5 estratificada condicional a selección previa, no anidada. Exactitud CV5 e interna 100%; alta 75/50/75/100/100%. F1 macro alta 0.6667/0.375/0.6667/1/1. Prueba externa 50 mm 400/400 en todos. D03 rojo protegido 100/100 en todos. No implica robustez universal: pocas sesiones, muestras correlacionadas. No afirmar superioridad de MLP sobre HSV ni rendimiento embebido.
- J: evidencia original `evidencias/J_Evidencias_PC.zip` (Ubuntu WSL2, Python 3.10.12, sklearn 1.7.2, i7-12700KF). Medianas en us: kNN 621.021, árbol 151.2075, SVM 161.014, MLP 154.46, HSV 44.532. 1000 inferencias por modelo, 100 calentamientos, un hilo. Los resultados regenerados en otro equipo NO reemplazan la evidencia local. 07–08 pendientes de reproducción local.

## Ubuntu / WSL2
Usar entorno virtual existente `~/.venv`; no alterar ROS 2. Instalar requirements si faltan. Regenerar modelos con versiones locales antes de cargar joblib (archivos confiables únicamente). Desde la raíz extraída:
```bash
source ~/.venv/bin/activate
set -o pipefail
( set -e; for nb in notebooks/0*.ipynb; do
  echo "EJECUTANDO: $nb"
  jupyter nbconvert --to notebook --execute --inplace --ExecutePreprocessor.kernel_name=amr-avance4 --ExecutePreprocessor.timeout=300 "$nb"
done; echo "PIPELINE COMPLETADO CORRECTAMENTE" ) 2>&1 | tee ejecucion_AV4.log
```
## Estado físico y pendientes
Cuadrícula 45 cm aprobada por docente según operador; tres HC-SR04 operativos según operador. Código V1.9.6 contiene mediana de cinco válidas y tres publicadores ROS; revalidación funcional A03/A04 pendiente. B01 integración calibrada, B06 Mamdani, B08 físico, B09–B13, C09/C10 pendientes. C04 excluido, C05 diferido. D07/D08 y K bloqueados por órdenes reales. No hay órdenes calificadas en este paquete. No se modifican resultados históricos ni se afirma entrega oficial.
