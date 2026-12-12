# Actualización propuesta del informe — sensibilidad IQR

Se identificaron 137 de 1.600 lecturas (8,56 %) mediante la regla de Tukey (1,5·IQR), agrupando por estación, altura e iluminación y marcando una fila cuando al menos un canal RGBC quedaba fuera de sus límites. Ninguna lectura incumplió los criterios operativos de validez. Se generó una alternativa de 1.463 registros (535 de entrenamiento), conservando las particiones e hiperparámetros originales. Se repitieron CV5, clasificación, selección de características, k-means y PCA; la evaluación comparativa se realizó sobre las mismas pruebas no filtradas. Como control se recalcularon los límites únicamente en el entrenamiento de cada fold.

## Tabla 3. Comparación de clasificadores y sensibilidad al IQR

| Modelo | CV5 Acc./F1 (ambos) | Alta Acc. original → filtrado | Alta F1 original → filtrado | 50 mm Acc. original → filtrado | 50 mm F1 original → filtrado |
|---|---|---|---|---|---|
| kNN | 100% / 1,000 | 75.00% → 75.00% | 0.667 → 0.667 | 100.00% → 100.00% | 1.000 → 1.000 |
| Arbol | 100% / 1,000 | 50.00% → 75.00% | 0.375 → 0.667 | 100.00% → 75.00% | 1.000 → 0.667 |
| SVM | 100% / 1,000 | 75.00% → 75.00% | 0.667 → 0.667 | 100.00% → 100.00% | 1.000 → 1.000 |
| MLP | 100% / 1,000 | 100.00% → 100.00% | 1.000 → 1.000 | 100.00% → 100.00% | 1.000 → 1.000 |
| Umbral_HSV | 100% / 1,000 | 100.00% → 100.00% | 1.000 → 1.000 | 100.00% → 100.00% | 1.000 → 1.000 |

Prueba interna: 120/120 aciertos y F1 macro=1 en todas las configuraciones. Las mediciones de inferencia nuevas y las originales se guardan por separado; no mezclar entornos.

La exclusión no mejoró MLP, kNN, SVM ni HSV; el árbol pasó de 50% a 75% en iluminación alta pero descendió de 100% a 75% a 50 mm. K-means mantuvo k=4, ARI interno=1 y ARI externo de iluminación alta=0,712743; la silueta pasó de 0,970512 a 0,971094. PCA explicó 99,9061% frente a 99,9108%. Se mantuvieron r, b y G/C. Se selecciona el dataset original de 1.600 lecturas por conservar variabilidad física válida sin degradar la MLP. La prueba a 50 mm y la de iluminación alta no se usaron para ajustar modelos. Los límites descriptivos completos no constituyen un filtro prospectivo libre de fuga; por ello se comprobó adicionalmente el filtrado ajustado por fold. Las muestras son correlacionadas por captura; CV por lectura no equivale a independencia entre sesiones.

## Instrucciones
Extraer el ZIP en la raíz del repositorio conservando carpetas. El notebook 09 y el script necesitan los archivos originales del repositorio. Ejecutar `python herramientas/auditoria_iqr.py` para reproducir los resultados; los CSV Tabla3 son exportaciones de la ejecución adjunta. No se sobrescriben los datos/modelos originales. El informe original no estaba disponible, por lo que este texto es un bloque sustitutivo y no una edición del documento.