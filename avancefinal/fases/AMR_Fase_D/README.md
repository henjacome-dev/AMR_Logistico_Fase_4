# AMR-001 | Fase D — Regresión y optimización

Paquete computacional independiente. No modifica firmware, no envía órdenes ni requiere conexión al ESP32. Requisitos del recap: regresión lineal, polinómica de grado 2 y Random Forest; MAE y R²; malla 20 × 20; minimizar tiempo con distancia frontal mínima predicha ≥ 0,10 m; cinco órdenes nuevas.

## Instalación y ejecución (PowerShell, desde la carpeta descomprimida)

```powershell
python -m pip install -r requirements.txt
python optimizar.py
```

La copia de `datos/ordenes_elegibles.csv` corresponde a la Fase C y contiene solo cabeceras: el estado inicial es BLOQUEADO. No hay resultados experimentales de regresión. Para usar datos nuevos, ejecutar primero `procesar.py` de la Fase C. Después:

```powershell
python optimizar.py --entrada "C:\ruta\AMR_Fase_C\resultados\ordenes_elegibles.csv" --salida resultados_nuevos
```

Usar **ordenes_elegibles.csv**, no regresion_candidatas.csv, porque necesitamos incluir los fallos y colisiones en la evaluación por configuración. Si hay más de una versión o configuración, seleccionar un subconjunto comparable con `--configuration ID --firmware VERSION`, y opcionalmente `--scenario ID`. El identificador configuration_id debe representar el protocolo común, excluyendo los factores experimentales velocidad y alfa. No fusionar protocolos diferentes sin justificación. Revisar que cada orden sea independiente, que el factor difuso afecte realmente al movimiento y que los escenarios estén equilibrados entre combinaciones. Mantener umbral de frenado y fuente de distancia comparables. Si se cambia la calibración de velocidades o perfiles, revisar la constante SPEED, y las restricciones del supervisor antes de utilizar los resultados.

Una vez auditados esos requisitos, añadir `--confirmar-comparabilidad`. El programa solo genera la malla si hay ≥3 intentos en cada una de las nueve combinaciones y al menos un éxito sin colisión en cada una; también exige ≥10 éxitos y ≥6 combinaciones para calcular regresiones provisionales. Estos últimos umbrales son decisiones metodológicas conservadoras, no criterios oficiales. Los candidatos continuos se generan dentro de los rangos experimentales. La selección entre modelos minimiza MAE fuera de muestra por objetivo; R² se reporta sobre las predicciones fuera de muestra agrupadas. Se usa GroupKFold hasta cinco particiones si existen varios escenarios; con uno solo, KFold5 no demuestra generalización a otros escenarios. La elección de modelo mediante la misma CV puede introducir optimismo; la validación posterior debe ser independiente. Las regresiones se ajustan solo a éxitos sin colisión; los fallos se conservan en tasas y cobertura, y se reconoce el sesgo de selección. No se elimina ningún atípico automáticamente.

## Límites de la RC25

Fuente inspeccionada: Astra_RC25_BASE_EXITOSA(1).zip, `AMR_RC25/Windows/mission_v110_rc25.py` (restricciones de CLI alrededor de líneas 198–212) y `AMR_RC25/AMR_v1_10_0/MamdaniV2.h`. El supervisor rechaza LOW como perfil de crucero y exige alfa 1.2 con auto-replan, centrado 500 ms y otras condiciones. El firmware admite alfa discreto 0.8/1.0/1.2. El programa distingue la malla académica (400 predicciones, no ensayos), los nueve puntos discretos y los dos puntos que cumplen las restricciones de perfil y alfa del auto-replan de RC25. Las demás condiciones de ejecución y seguridad no están acreditadas por este filtro. La matriz factorial completa no se puede adquirir con esa CLI sin una versión que soporte los factores; no se propone cambiarla aquí. Los valores de SPEED proceden de Fase C: consignas modeladas, no mediciones nuevas.

La restricción de distancia usa `min_front_m`, no distancia global a todos los obstáculos. La selección discreta exige cero colisiones observadas y tasa de éxito sin colisión ≥80% en las observaciones disponibles; esto no garantiza el rendimiento futuro. El margen adicional distancia predicha menos MAE es heurístico, no intervalo de confianza ni garantía de seguridad. No despliega automáticamente ningún candidato. Si no hay punto factible, se informa y no se fuerza una solución.

## Validación con cinco órdenes nuevas

Congelar `seleccion.json` antes de los ensayos, conservar copia de los CSV de entrenamiento y el SHA256 de `estado.json`. Después de adquirir cinco órdenes independientes bajo el candidato RC25 y registrar `campaign=validation` mediante Fase C:

```powershell
python optimizar.py --entrada "C:\ruta\resultados\ordenes_elegibles.csv" --validar resultados_nuevos/seleccion.json --salida validacion
```

Comprueba coincidencia de parámetros, protocolo, fuente de distancia, firmware y ausencia de IDs factoriales. Reporta todos los intentos elegibles, éxito sin colisión, colisiones, distancia observada y errores de predicción en órdenes exitosas. Nunca reentrena con las validaciones. El código no garantiza que los registros sean físicamente independientes: verificarlo. Esta comparación presupone escenarios compatibles con el diseño factorial, porque los regresores solo reciben dos variables. No utilizar registros de prueba sintéticos como mediciones.

## Archivos
- `optimizar.py`: pipeline ejecutable.
- `06_regresion_optimizacion.ipynb`: interfaz reproducible al mismo pipeline.
- `datos/`: copias de Fase C, sin observaciones inventadas.
- `resultados/estado.json`: estado real del conjunto disponible.
- `resultados/pruebas_software.txt`: pruebas de software, sin métricas experimentales.
- Salidas futuras: `cv_metricas.csv`, `cv_predicciones.csv`, `cv_pliegues.csv`, `cobertura.csv`, `tasa_exito.csv`, `malla_400.csv`, `configuraciones_discretas.csv`, `seleccion.json`, `malla.png`, `validacion_5.csv`, `validacion_resumen.json`.

Pruebas: `python -m unittest discover -s pruebas -v`. Las entradas ficticias se crean en memoria y los resultados temporales se eliminan automáticamente. No se entregan como evidencia física.
