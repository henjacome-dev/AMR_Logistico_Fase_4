# Justificación técnica de conservación de las lecturas — MEC451

**Grupo 1 · AMR-001 · Avance 4**

Se presenta para revisión docente el análisis de sensibilidad IQR. Se identificaron 137 de 1.600 lecturas (8,5625 %) aplicando la regla de Tukey de 1,5 IQR por estación, altura e iluminación a los cuatro canales RGBC. Ninguna incumplió los criterios operativos de validez establecidos. Se adjunta una alternativa de 1.463 lecturas que excluye las 137 marcas, sin sustituir el conjunto original.

La comparación usa las mismas pruebas originales para ambas alternativas. La MLP mantuvo 100 % de exactitud y F1 macro de 1,000 en iluminación alta y altura de 50 mm; el árbol mejoró de 50 a 75 % en iluminación alta, pero disminuyó de 100 a 75 % a 50 mm. K-means mantuvo k=4 y los mismos ARI; la silueta solo aumentó de 0,970512 a 0,971094. La concentración de 126 marcas en azul y amarillo (91,97 % de las marcas) modifica la composición de las clases al excluirlas. Por ello se propone conservar las 1.600 lecturas válidas como dataset definitivo, con las marcas documentadas, y presentar el dataset depurado como evidencia de sensibilidad.

## Evidencias en el repositorio

- [Dataset crudo alternativo (1.463)](../datos/IQR/color_crudo_sin_IQR.csv)
- [Dataset procesado alternativo (1.463)](../datos/IQR/color_procesado_sin_IQR.csv)
- [Registro individual de las 137 marcas](../datos/IQR/lecturas_137.csv)
- [Notebook comparativo](../notebooks/09_sensibilidad_IQR.ipynb)
- [Código reproducible](../herramientas/auditoria_iqr.py)
- [Auditoría PDF](../resultados/Auditoria_IQR_AMR.pdf)
- [Tabla 3 comparativa](../resultados/IQR/Tabla3_comparativa.csv)
- [Resultados por variante y partición, incluida V3](../resultados/IQR/metricas.csv)
- [Validación cruzada por fold](../resultados/IQR/cv5_folds.csv)
- [Resumen CV5 de las tres variantes](../resultados/IQR/cv5_resumen.csv)

Los CSV y el código complementan el PDF, que sintetiza resultados aportados y no constituye una ejecución independiente. La comprobación de los archivos de publicación confirma que las claves de captura y muestra de la alternativa y del registro de marcas son disjuntas y su unión coincide exactamente con las 1.600 claves originales. La CV5 por lectura no acredita independencia entre sesiones de captura. V3 ajusta IQR exclusivamente al entrenamiento de cada fold; los resultados externos mantienen las mismas muestras de prueba. La aceptación de la conservación de atípicos como alternativa al criterio de eliminación corresponde al docente y aún no está acreditada.
