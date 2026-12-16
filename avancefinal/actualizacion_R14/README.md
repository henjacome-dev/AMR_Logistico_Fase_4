# Actualización experimental AMR-001 / R14

Corte de consolidación: 16-12-2026. Complemento del informe final publicado anteriormente; no reemplaza el historial ni acredita ensayos inexistentes.

## Archivos recuperados
- [Firmware R14 FIX CBF](../../firmware/AMR_UNIFICADO_R14_FIX_CBF/LEEME_R14.md): supervisión A* en navegador, modo factorial y pestañas Aprendizaje y Lógica Difusa. Código fuente y pruebas de escritorio. La ejecución física específica del FIX CBF requiere confirmación.
- `datos/ordenes_originales/`: 29 JSON originales; identificadores cotejados con CSV auditado. `AMR_R14_27_ordenes_auditadas.csv` es el corte inicial, no 27 ensayos adicionales. Los otros dos CSV de 29 son representaciones del mismo conjunto.
- `optimizacion/`: análisis original, requisitos, resultados de CV, predicciones, nueve configuraciones y malla de 400. Ver LEEME.md. Los objetos de modelo entrenados no se guardaron en el paquete de origen; se ajustan al reproducir `analisis.py`.
- [Anexo R14](../../resultados/Anexo_tecnico_R14.pdf): 15/29 entregas, 51,72%; 26 órdenes con replanificación registrada; CBF mínimo 82 mm. Cero colisiones observadas, según equipo (sin etiqueta independiente en JSON). MLP 40/40 (100 % de exactitud confirmada por el operador); véase la [validación física del 16 de diciembre](mlp_validacion/README.md), que documenta los 40 JSON, latencia media de 144,45 µs y memoria. No consta iluminación nueva. Predicción temporal polinómica MAE 0,305 s, R² 0,854; ninguna combinación predicha alcanza 100 mm. Resultados exploratorios, sin óptimo seguro.
- [Validación MLP en ESP32](mlp_validacion/README.md): 40 inferencias originales, CSV individual, métricas por clase, confirmación de exactitud 40/40 y script reproducible. Parámetros más normalización: 296 B; diferencia neta de heap durante cada inferencia: 0 B.
- `evidencias/`: recortes de capturas de la interfaz del 14 de diciembre. Benchmark eFLL 10/10 contra referencia numérica; latencia individual histórica 365 µs.
- [Validación Mamdani eFLL–MATLAB](efll_validacion/README.md): el 16 de diciembre se recuperaron los 10 casos originales del ESP32 y se ejecutó una implementación numérica independiente en MATLAB Online (basic), sin Fuzzy Logic Toolbox. 10/10 dentro de 0,05 cm/s; MAE 0,00000091325 cm/s, error máximo 0,0000024166667 cm/s y latencia eFLL media 585 µs. Se validan salidas de inferencia, no velocidad física.
- [Presentación PDF](../../resultados/MEC451_P1_Grupo1_Presentacion.pdf) y [PPTX](../../resultados/MEC451_P1_Grupo1_Presentacion.pptx): copia del archivo de Drive del equipo (11 diapositivas), exportada a PDF. Versión anterior a los resultados R14; debe actualizarse. Guía docente recomienda 12–15 diapositivas.
- [Video original](../../resultados/AMR_Demostracion_2026-12-12.mp4): copia del enlace del informe, 33,37 s, anterior a R14. No se certifica demostración R14 completa o ausencia de cortes.
- [Ficha A4](../../docs/AMR_Ficha_A4_Conexiones.pdf).

## Pendientes
Validación MLP con iluminación no vista (telemetría de las 40 pruebas, latencia y diferencia neta de heap ya documentadas); comprobar el FIX CBF en hardware; completar factorial (una celda global o seis ensayos D4–A4), obtener óptimo seguro, cinco validaciones nuevas y diez pares comparativos; evidencia de reconocimiento automático del destino, rodeo libre y repetibilidad de giros. Las evidencias ROS/Gazebo de simulación ya fueron entregadas al docente según el equipo; consultar el [repositorio separado AMR_Logistico_Fase_0](https://github.com/henjacome-dev/AMR_Logistico_Fase_0), que contiene, entre otras, evidencias de navegación y curvas CNN. No se duplican ni se confunden con la campaña física R14. No se ha auditado exhaustivamente el resto de los registros históricos de los avances 1–3. El anexo contiene las novedades; el informe canónico y las diapositivas necesitan armonización. No se incluyeron datos sintéticos.

## Enlaces de origen de la entrega
- [Presentación en Drive](https://docs.google.com/presentation/d/1BqHSjA8t83aZf9YI_eCOrSxeRPZwHmSE/edit)
- [Video en Drive](https://drive.google.com/file/d/1qOCJsikQG7GmTgtQqEsnAZucC-tTTZ5V/view)
