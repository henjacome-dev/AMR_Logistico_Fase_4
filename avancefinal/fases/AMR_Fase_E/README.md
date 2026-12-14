# AMR-001 — Fase E: evaluación del impacto

Paquete independiente del robot. No modifica firmware ni envía comandos. El recap (sección 7.3 y líneas 1324–1332) exige comparar 10 órdenes iniciales y 10 optimizadas con las mismas parejas origen–destino y obstáculos, media, desviación estándar, mejora porcentual y KPIs simulación–realidad. El PDF original de la rúbrica no está incluido entre los archivos inspeccionados.

## Ejecución inicial (PowerShell, desde carpeta descomprimida)

```powershell
python -m pip install -r requirements.txt
python evaluar.py
```

Estado real inicial: 0/10 + 0/10; no hay resultado experimental comparativo. La copia de `datos/ordenes_auditadas.csv` contiene una misión RC25 sin metadatos de campaña ni distancia/colisión acreditadas. No utilizar esta misión como una de las 20 sin evidencia. `datos/estado_fase_d.json` registra que aún no hay óptimo experimental.

## Protocolo

1. Antes de ejecutar, definir diez parejas P01–P10, escenarios (origen, destino, orientación, ubicación y naturaleza de los obstáculos), condiciones de iluminación, batería y carga, pista y protocolo. Mantener versión, geometría, umbral, fuente de medición y algoritmo constantes; cambiar solo los factores estudiados (velocidad/escala). Alternar o aleatorizar el orden de configuraciones cuando sea viable, sin comprometer seguridad. Congelar el candidato de la Fase D y completar su validación independiente de cinco órdenes antes de reclamar optimización validada. No enviar órdenes automáticamente desde este paquete.
2. En cada escenario registrar todos los intentos, también fallidos; no elegir retrospectivamente las diez misiones más exitosas. Si hay más intentos de desarrollo, conservarlos aparte con trazabilidad y delimitar la campaña evaluada prospectivamente. Usar IDs independientes del entrenamiento y de la validación D. El identificador configuration_id representa protocolo común, excluyendo velocidad y escala. No inferir ausencia de colisión por ausencia de alarma.
3. Procesar los registros en Fase C con `campaign=baseline` o `optimized`. Mantener `scenario_id` idéntico entre miembros de la pareja; cada `order_id` es único. Completar `datos/parejas_plantilla.csv` (ID de pareja, escenario, ID inicial, ID optimizado y nota de evidencia de equivalencia); no inventar evidencia. Se permiten escenarios repetidos con parejas e IDs distintos.
4. Ejecutar con el CSV **auditado** completo de Fase C, no únicamente el elegible, porque omitir los fallos sesgaría la comparación. Este flujo exige diez intentos auditados por grupo y `fuzzy_active=1` en ambos (coherente con Fases C/D). Si se acuerda una línea base sin difuso, será necesario adaptar la metodología y documentar el cambio; no falsificar ese campo.

```powershell
python evaluar.py --entrada "C:\ruta\AMR_Fase_C\resultados\ordenes_auditadas.csv" --parejas datos/parejas_plantilla.csv --seleccion "C:\ruta\AMR_Fase_D\resultados\seleccion.json" --confirmar-comparabilidad --salida resultados_nuevos
```

`--confirmar-comparabilidad` solo tras revisar condiciones reales. El código comprueba coincidencias de campos y el candidato RC25 auto-replan de D; no certifica seguridad, la ejecución de las cinco validaciones ni la autenticidad de los metadatos. Verificar manualmente que no se reutilicen órdenes de validación. Si falta la selección D, se permite comparación provisional con dos configuraciones diferentes, pero no se acredita optimización. Si cambia el firmware o la geometría, no mezclar sin protocolo revisado.

## Indicadores

- Éxito, éxito sin colisión y colisiones: denominador diez intentos por campaña. En `estadisticas.csv` estas medias están en proporción (0–1); `impacto.csv` las presenta en porcentaje, diferencias en puntos porcentuales.
- Tiempo de entrega: media de órdenes exitosas sin colisión por grupo. Mejora principal: solo parejas donde ambas órdenes terminan sin colisión, `100*(media_inicial-media_optimizada)/media_inicial`; reportar n efectivo y sesgo de selección. Duración de intento incluye fallos (no confundir con tiempo de entrega). Una misión fallida rápidamente no demuestra ahorro de tiempo.
- Distancia: mínimo frontal filtrado/reportado por orden; no equivale a separación lateral o global. Se incluye media, SD muestral y mínimo observado. El umbral de 0.10 m de D es una restricción predicha, no certificación de seguridad. Replanificaciones: media y SD de conteos, con todos los intentos.
- SD muestral (n−1), mediana y rango. Sin pares exitosos, el tiempo comparado no se calcula. Mejoras relativas con base cero se dejan vacías. No se realiza inferencia causal o prueba de significancia con datos insuficientes.

## Simulación frente a realidad

No se localizaron registros de órdenes del simulador comparables en los paquetes C/D y RC25 disponibles. `datos/simulacion_plantilla.csv` está vacía y no contiene datos sintéticos. Cuando estén disponibles, registrar 20 ensayos simulados separados, identificados por pair_id y campaign, domain=simulation, archivo fuente, versión del simulador, escenario, parámetros y métricas en las mismas unidades. Revisar también equivalencia de dinámica, distancias y definición de éxito. No usar las predicciones de regresión D como simulación física. Añadir `--simulacion datos/simulacion_plantilla.csv` al comando anterior solo tras completar el archivo. El programa calcula medias, SD, diferencia real−sim y MAE de los registros emparejados; éxito y colisión en proporciones, tiempo solo si ambos terminan sin colisión. Los registros de simulación nunca se incorporan al dataset experimental real.

## Salidas
- `estado.json`: estado, número de intentos/elegibles y huellas SHA256 de entradas.
- `auditoria.csv`: motivos de no elegibilidad por intento.
- Tras comparación: `estadisticas.csv`, `parejas.csv`, `impacto.csv`, `criterios.csv`, `comparacion.png`.
- Con simulación comparable: `sim_real.csv`, `sim_real.png`.
- `diagnostico_historico.csv`: estados terminales de RC24, evidencia separada; no son causas raíz ni resultado de optimización.
- `analisis_brechas.md`: análisis cualitativo y límites; no afirma resultados inexistentes.

Pruebas: `python -m unittest discover -s pruebas -v`. Los datos ficticios se construyen en memoria y las salidas se eliminan al finalizar cada prueba. No se exportan como resultados del proyecto. El programa no necesita MATLAB, ROS ni ESP32.
