# Validación experimental de MLP-3-8-4 en ESP32 — AMR-001 R14

**Fecha:** 16 de diciembre de 2026, 13:09–13:15 (Ecuador, UTC−5; marcas UTC en nombres de archivo).  
**Plataforma:** ESP32, sensor cromático TCS34725, firmware R14 FIX CBF con exportación JSON; motor de navegación Astra (engine = 2).  
**Alcance:** reconocimiento cromático de cuatro clases cerradas mediante una red neuronal MLP 3–8–4, ejecutada en el microcontrolador.

## Protocolo y trazabilidad

El operador presentó los colores de las estaciones E1–E4 y obtuvo inferencias puntuales mediante la pestaña Aprendizaje. Se conservaron 40 respuestas JSON originales, cada una con un contador de muestras distinto. No se ejecutó entrenamiento en el ESP32. El operador confirmó expresamente que las 40 clasificaciones coincidieron con el color físico presentado (40/40); no se suministró una lista de etiquetas independiente anterior a la predicción. Esta confirmación se registra por separado de los datos originales en `validacion_operador.json`.

Los 40 JSON contienen `valid: true`, `status: predicted`, `sample_mode: 1` y probabilidades consistentes con la clase predicha. La clasificación de la tarjeta no constituye por sí sola confirmación automática de llegada del robot a su destino.

## Exactitud y rendimiento por clase

| Estación | Color | Pruebas | Aciertos confirmados | Confianza media (%) | Confianza mín.–máx. (%) | Latencia media (µs) |
|---|---|---:|---:|---:|---:|---:|
| E1 | Azul | 10 | 10 | 99,9784 | 99,9770–99,9793 | 143,00 |
| E2 | Amarillo | 10 | 10 | 99,9451 | 99,9417–99,9477 | 145,20 |
| E3 | Verde | 10 | 10 | 99,8534 | 99,8371–99,8698 | 146,50 |
| E4 | Rojo | 10 | 10 | 99,9863 | 99,9861–99,9864 | 143,10 |
| **Total** | | **40** | **40 (100 %)** | **99,9408** | **99,8371–99,9864** | **144,45** |

La exactitud es el cociente entre aciertos confirmados y ensayos: 40/40 = 100 %. La confianza es la media de la probabilidad asignada por la red a la clase predicha; no es la exactitud experimental. El ensayo se limita a las tarjetas y condiciones físicas ensayadas; no se documentó una campaña de iluminación no vista ni una prueba de generalización a colores desconocidos.

## Latencia y adquisición

| Métrica | Resultado |
|---|---:|
| Latencia de inferencia media | 144,45 µs (0,14445 ms) |
| Mediana | 143 µs |
| Desviación estándar muestral | 5,62 µs |
| Intervalo observado | 140–160 µs |
| Antigüedad media de la muestra | 38,075 ms |
| Antigüedad mínima–máxima | 4–59 ms |

La latencia reportada por `inference_us` excluye adquisición óptica y transporte HTTP. La antigüedad de muestra no es el tiempo de respuesta integral. El resultado caracteriza la ejecución puntual de la red, no garantiza frecuencias de navegación ni plazos de tiempo real.

## Memoria

| Métrica | Resultado |
|---|---:|
| Parámetros de la MLP | 272 B |
| Normalización | 24 B |
| Total de parámetros y normalización | 296 B |
| Heap libre antes, media | 89.303,9 B |
| Heap libre después, media | 89.303,9 B |
| Heap libre antes/después, intervalo | 88.552–89.460 B |
| Diferencia después − antes | 0 B en las 40 mediciones |
| Heap libre mínimo histórico del sistema | 44.628 B |
| Tamaño del firmware completo | 1.603.792 B |

Los 296 B corresponden a los parámetros y normalización informados, no al consumo total de RAM de la MLP ni a su código ejecutable. El mínimo histórico y el tamaño del sketch corresponden al sistema completo. No se observó pérdida neta de heap durante cada inferencia; ello no descarta asignaciones transitorias, fragmentación o fugas fuera de la ventana medida.

## Reproducción y evidencia

- [Telemetría original](telemetria_original/): 40 JSON tal como fueron exportados.
- [Muestras consolidadas](muestras.csv): contiene todas las variables de telemetría, probabilidades sin redondear, etiquetas confirmadas por el operador y hash individual.
- [Resumen por clase](resumen_por_clase.csv): estadísticos y medias RGBC.
- [Métricas completas](metricas.json): estadísticas globales y por clase.
- [Confirmación del operador](validacion_operador.json): fuente de la exactitud experimental.
- [Manifiesto SHA-256](manifiesto_sha256.csv): hashes de los archivos originales.
- [Script reproducible](analizar_mlp.py): Python 3, biblioteca estándar; ejecutar `python analizar_mlp.py` desde esta carpeta. No modifica los JSON originales.

**Conclusión:** para las 40 pruebas físicas documentadas, la MLP obtuvo 100 % de exactitud según confirmación del operador, con latencia media de 144,45 µs y 296 B de parámetros/normalización. Estos datos validan la inferencia embebida bajo las condiciones examinadas. La robustez a iluminación no vista y la integración de la identificación con la misión automática requieren ensayos adicionales.
