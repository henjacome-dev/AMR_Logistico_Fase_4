# AMR-001 — Fase C: procesamiento experimental

Herramienta independiente del robot; Python 3.10+ (biblioteca estándar). No escribe en el firmware.

## Ejecutar
Desde la raíz descomprimida: `python procesar.py`.
Copiar a `entrada/` los CSV y JSON de órdenes (incluidos fallos y parciales). Para entradas fuera de esta carpeta: `python procesar.py --entrada ruta --salida resultados_nuevos`.

El formato original de `Windows/mission_v110_rc25.py` es compatible: CSV `orders_cbf.csv` y JSON con `summary`. Los parciales sin summary se registran por separado. Los CSV de tramos y giros no se confunden con órdenes. Se deduplica por order_id y los conflictos no se resuelven silenciosamente. Si hay esquemas posteriores distintos, adaptar los alias previa inspección.

## Evidencia y metadatos
`entrada/RC25_resumen_transcrito.csv` es una transcripción explícita de `AMR_RC25/LEEME.md`, no un JSON bruto. La misión original fue exitosa pero el JSON integral falta. La velocidad es modelada, no una velocidad real medida. El valor de metrics_complete es el reportado por el supervisor, no una auditoría de la telemetría. No se conocen la distancia mínima ni la colisión real. No se cuenta como ensayo factorial acreditado. Los cuatro CSV restantes de entrada son copias del ZIP RC25.

Copiar `datos/confirmaciones_plantilla.csv` como `entrada/confirmaciones.csv` y completar exclusivamente con evidencias verificables. `collision`: 0/1 según observación física; nunca deducir 0 por falta de alarmas. `fuzzy_active`: 1 solo si se acredita que Mamdani intervino efectivamente; `campaign`: factorial, validation, baseline, optimized; `scenario_id`: pareja origen/destino + obstáculos y orientación comparables; `configuration_id`: configuración completa identificada (versión, línea, geometría, protecciones, etc.). Registrar origen de confirmación en evidence_note. No inventar datos faltantes. Los conflictos entre fuentes se remiten a revisión. El auditor comprueba campos, no certifica la veracidad de la confirmación. `min_front_m` conserva la distancia frontal reportada, que no demuestra distancia mínima global; `min_raw_m` se conserva aparte. `vmax_m_s` es la consigna modelada en RC25. No sustituir por velocidad medida sin documentarlo.

## Salidas
- `ordenes_auditadas.csv`: registros únicos, problemas y fuente.
- `ordenes_elegibles.csv`: registros con campos requeridos y metadatos confirmados; verificar comparabilidad física antes de analizarlos.
- `regresion_candidatas.csv`: órdenes factoriales elegibles, completadas y sin colisión observada. Los fallos se conservan en la evaluación de éxito; no se imputan como tiempos de entrega. Esto puede inducir sesgo de selección; informar fallos por configuración.
- `cobertura_factorial.csv`: nueve celdas, tres repeticiones por celda. Cuenta intentos elegibles, no éxitos. No sustituye la verificación de independencia ni de una configuración comparable.
- `diagnostico_tramos.csv`: terminal registrado por orden histórica. No es una clasificación de causa raíz.
- `atipicos_revision.csv`: IQR por combinación solo con al menos cuatro candidatos; no elimina automáticamente datos. Con tres repeticiones no aplica este criterio.
- `inventario.csv`, `parciales.csv`, `errores_importacion.csv`, `resumen.json`.

## Pruebas
`python -m unittest discover -s pruebas -v`. Las pruebas usan registros sintéticos identificados TEST, dentro de carpetas temporales. No se incluyen en el dataset experimental. `resultados/pruebas_software.txt` registra su ejecución.

## Alcance y límites
No se ha modificado la navegación, no se ha generado telemetría y no se han validado los problemas de integración. El importador ha sido ensayado contra el formato RC25 y casos de software simulados; versiones posteriores pueden necesitar adaptación. El dataset definitivo depende de registros reales, colisiones observadas y efecto efectivo del factor difuso. El diseño es 3 perfiles LOW/MEDIUM/HIGH × 3 escalas 0.8/1.0/1.2 × 3 repeticiones. El optimizador posterior debe respetar la capacidad discreta del firmware y no confundir 400 predicciones con 400 ensayos.
