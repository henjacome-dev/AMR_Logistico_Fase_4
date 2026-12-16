# Validación del controlador Mamdani eFLL frente a MATLAB básico — AMR R14

**Fecha:** 16 de diciembre de 2026. **Motor activo:** Astra (engine 2). **Plataforma:** ESP32, benchmark estacionario de 10 casos.

## Protocolo

Desde Lógica Difusa del dashboard del AMR se ejecutaron diez inferencias estacionarias y se exportó el CSV original antes de desconectar el robot. El banco eFLL es independiente del controlador que conduce el robot; las entradas son distancias asignadas y factores α, no mediciones de velocidad física. La respuesta incluye la salida defuzzificada y la latencia de cálculo. El factor α se codifica como alpha10 = 10α; la distancia normalizada (cm) es min(100, max(0, mm/alpha10)).

El 16 de diciembre se ejecutó una segunda implementación del mismo FIS de Mamdani en **MATLAB Online (basic), R2026b Update 2, sin Fuzzy Logic Toolbox**, con las funciones de pertenencia de RC25/MamdaniV2, inferencia mínimo–máximo, agregación máximo y centroide calculado por integración trapezoidal sobre 100.001 puntos. Se conserva la salida original de MATLAB y el script que se proporcionó para su ejecución.

La comparación se realiza por ID, distancia y alpha10, con tolerancia propuesta de 0,05 cm/s. Es una comparación entre dos implementaciones del mismo modelo, no una validación independiente de la velocidad física ni una certificación de seguridad.

## Resultados

| Indicador | Resultado |
|---|---:|
| Casos dentro de tolerancia | 10/10 (100 %) |
| MAE MATLAB–eFLL | 0,00000091325 cm/s |
| RMSE MATLAB–eFLL | 0,000001062895 cm/s |
| Error máximo MATLAB–eFLL | 0,0000024166667 cm/s |
| Tolerancia propuesta | 0,05 cm/s |
| Latencia eFLL media | 585 µs |
| Mediana | 393 µs |
| Latencia mínima | 368 µs |
| Latencia máxima | 1.245 µs |
| Desviación estándar muestral | 296,37 µs |

El máximo error se observa a 600 mm con α = 1.0. Los tres valores de α (0.8, 1.0 y 1.2) están presentes; el conjunto no constituye una exploración exhaustiva de todas las entradas. El dashboard redondea errores muy pequeños a cero, pero los CSV permiten conservar la precisión numérica.

**Conclusión:** las 10 inferencias registradas físicamente en ESP32 concuerdan numéricamente con MATLAB bajo la tolerancia propuesta. La latencia corresponde exclusivamente al banco eFLL; la latencia de MATLAB, la velocidad real de los motores, la robustez dinámica y CBF no se evaluaron en esta prueba. El valor positivo de salida de Mamdani para distancia cero no autoriza movimiento: las protecciones de navegación están fuera de este banco.

## Evidencia reproducible

- [Exportación original eFLL](resultados_efll.csv)
- [Exportación original MATLAB](resultados_matlab.csv)
- [Referencia numérica histórica](referencia_numerica.csv)
- [Script MATLAB base](comparar_matlab_base.m): no requiere toolbox.
- [Comparación caso a caso](comparacion_final.csv)
- [Métricas](metricas.json)
- [Analizador Python](analizar_validacion.py): biblioteca estándar, ejecutar `python analizar_validacion.py`. Lee las dos exportaciones sin alterarlas.
- [Manifiesto de integridad](manifiesto_sha256.csv)

No se generó ni se atribuye una salida Fuzzy Logic Toolbox ni un archivo .fis. No se modificó el firmware.
