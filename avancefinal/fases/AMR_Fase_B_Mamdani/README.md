# Fase B — Mamdani RC25, verificación aislada

No modifica la navegación. Se copian intactos MamdaniV2.h y ObstacleV2.h del ZIP Astra RC25. Los stubs de pruebas de RC25 NO son eFLL y no se usan para esta comparación. La referencia numérica Python usa mínimo, máximo y centroide con 100001 puntos; los diez casos son entradas de prueba, no mediciones físicas. La salida es velocidad continua antes de cuantización, histéresis, limitación y parada de seguridad. El valor positivo a distancia cero no representa una orden de movimiento.

## Validado aquí
- Diez casos numéricos de referencia y 501 puntos finitos y monótonos con alpha=1.
- No se dispone de MATLAB ni de biblioteca eFLL real/toolchain ESP32 en este entorno; no se afirma equivalencia MATLAB/eFLL ejecutada.

## Ejecutar después
1. Abrir `comparar_matlab.m` en MATLAB con Fuzzy Logic Toolbox y ejecutar. Produce `resultados_matlab.csv` y `RC25_MamdaniV2.fis`.
2. Guardar respaldo restaurable del firmware RC25; preferir otro ESP32. Desconectar físicamente alimentación de motores. Instalar eFLL (la misma versión que RC25) en Arduino IDE. Abrir `Mamdani_Bench/Mamdani_Bench.ino`, compilar y cargar por USB. Cerrar monitor serial.
3. Desde la carpeta raíz, `python -m pip install pyserial` y `python comparar.py --port COM5` (ajustar puerto). Se genera `resultados_efll.csv` incluso si MATLAB aún no se ejecutó. Posteriormente `python comparar.py` produce `comparacion_final.csv` cuando ambos resultados existan.
4. Registrar versión MATLAB, eFLL, ESP32 core y placa. Conservar los tres CSV. Tolerancia propuesta 0.05 cm/s, no oficial; si falla, investigar método de centroide de biblioteca, no alterar parámetros para forzar coincidencia. La prueba no acredita el rodeo ni control físico integrado.

Regeneración de referencia y figuras: `python -m pip install numpy matplotlib`, `python referencia.py`, `python graficas.py`. Se requiere NumPy 2.x.
