# Actualización de Tabla 4 — MEC451

Dataset definitivo: 1.600 lecturas, conservando las marcas IQR. Se mantienen los folds IJ originales.

| Modelo | Exactitud CV5 (%) | F1 CV5 | Mediana PC (µs) | Exactitud prueba (%) | Exactitud alta (%) | F1 alta | Exactitud 50 mm (%) | F1 50 mm |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| kNN | 100 | 1.000 | 722.98 | 100 | 75 | 0.667 | 100 | 1.000 |
| Árbol de decisión | 100 | 1.000 | 112.41 | 100 | 50 | 0.375 | 100 | 1.000 |
| SVM | 100 | 1.000 | 121.82 | 100 | 75 | 0.667 | 100 | 1.000 |
| MLP | 100 | 1.000 | 170.14 | 100 | 100 | 1.000 | 100 | 1.000 |
| Umbral fijo r, b, G/C | 100 | 1.000 | 20.70 | 100 | 50 | 0.375 | 100 | 1.000 |
| Umbral HSV (referencia) | 100 | 1.000 | 13.83 | 100 | 100 | 1.000 | 100 | 1.000 |

## Método y justificación
Se agregó una línea base de tres umbrales escalares sobre r, b y G/C, con prioridad rojo, verde, azul y amarillo por descarte. Cada umbral se obtiene como punto medio entre el mínimo de la clase objetivo y el máximo de las otras clases en el entrenamiento. En cada fold se recalibran con 448 muestras y se evalúan las 112 restantes; el ajuste definitivo utiliza 560 muestras. Los límites finales son r=0,4543239369; G/C=0,4506756757; b=0,3759053738. No se ajustan con validación o pruebas externas. El modelo alcanza 100 % de exactitud y F1 macro 1,000 en CV5, prueba interna y a 50 mm. Con iluminación alta, 200/400 aciertos y F1 macro 0,375; las 100 lecturas azules y las 100 rojas se clasifican como amarillas. La MLP y la referencia HSV mantienen 100 % en ambas pruebas externas. El umbral fijo cumple la comparación sobre características comunes, pero no sustituye a la MLP por su menor robustez observada.

## Reproducción
Desde la raíz del repositorio: `python herramientas/validacion_umbrales.py` o ejecutar `notebooks/10_umbrales_caracteristicas.ipynb`. Se necesitan los archivos existentes `datos/color_procesado.csv` y `datos/IJ_folds.csv`. Los hashes de entrada están en entorno.json. Se midieron 1.000 inferencias por modelo tras 100 calentamientos, con un hilo, incluyendo extracción desde RGBC. Los tiempos dependen del equipo y no son tiempos del ESP32. CV5 es por lectura, no por sesión; las pruebas externas son las ya conocidas del proyecto, no una nueva prueba ciega. Se conserva la topología elegida sin optimizarla sobre las pruebas. No se modifica el dataset ni el firmware. Esta tabla es una propuesta de sustitución: el informe original no está disponible para edición directa.
