# R13 + MLP — complemento estrictamente aislado

Base: AMR_UNIFICADO_R13 (1).zip. Los 136 archivos originales no modificados se verificaron por SHA-256. Solo se tocaron los tres `src/{v1,v110,astra}/Engine.cpp`, mediante dos inserciones (include y ruta HTTP). El modelo neuronal `MLP_Model.h` es idéntico, byte por byte, al exportado en Fase A; no se entrenó de nuevo. `CAMBIOS_MLP.diff` y `AUDITORIA_R13_MLP.json` acreditan los cambios. El dashboard sigue mostrando R13, intencionalmente. Los manifiestos antiguos se conservan como antecedentes; el manifiesto de esta modificación es AUDITORIA_R13_MLP.json.

## Instalar
1. Conservar una copia del R13 funcional, con su Credenciales.h local y configuración de placa/particiones/bibliotecas. No sustituir la carpeta original. Descomprimir esta versión en otra carpeta. Copiar únicamente el archivo local `Credenciales.h` al mismo lugar (`firmware/AMR_Unificado/`); no compartir credenciales.
2. Desconectar la potencia de motores y abrir `firmware/AMR_Unificado/AMR_Unificado.ino` en Arduino IDE. Usar exactamente la configuración de R13. Compilar; si no cabe en Flash o aparece error, no cargar. Registrar tamaño de sketch y memoria estática de compilación. No cambiar particiones o bibliotecas solo para forzar el despliegue.
3. Cargar por USB/OTA según el procedimiento ya validado de R13, con motores desenergizados y sin alimentación simultánea USB/VIN. Verificar primero los sensores y dashboard originales. No se cambian credenciales, perfiles ni selección de modelos.
4. Conectarse a la red Wi-Fi del AMR. Abrir `http://192.168.4.1/api/mlp` en una pestaña independiente. Colocar una tarjeta cromática bajo el TCS34725, actualizar la página. E1 azul, E2 amarillo, E3 verde, E4 rojo. Se usa la última muestra RGBC existente; no se cambia I2C ni frecuencia de captura. WAIT debe estar activado (predeterminado original). No ejecutar durante movimiento, preparación de misión, OTA, calibración, diagnóstico ADC o micro-ROS activo: en esos casos el endpoint puede responder HTTP 409. No alterar los ajustes de navegación para hacer esta prueba.

## Interpretación
`station`, `color` y `probabilities` corresponden a la red 3-8-4. El orden de las probabilidades es E1, E2, E3, E4. `valid` significa muestra apta para inferencia, no confirmación física del destino: la MLP es de cuatro clases cerradas, no distingue automáticamente colores fuera del conjunto de entrenamiento. `status` distingue predicción, muestra inexistente, obsoleta (>180 ms), modo incorrecto y fuera de rango. Las muestras inválidas no reciben clase y las probabilidades son null. Los valores inválidos no se deben contabilizar como aciertos. El ACI-AR de nueve colores y todos sus consumidores permanecen originales.

`inference_us` mide evaluación MLP y guardas inmediatas en ESP32, no adquisición ni HTTP. `parameter_bytes` = 272 y `scaler_bytes` = 24 son tamaños teóricos de arrays. Heap antes/después y mínimo son del firmware completo; no son RAM atribuible a la MLP. `sketch_bytes` mide todo el firmware. Comparar la salida de compilación de R13 base y R13+MLP con idéntica configuración para medir diferencia de flash y memoria estática. No se afirma una latencia física hasta ejecutar el endpoint real.

## Captura opcional desde PC
Desde la carpeta del ZIP descomprimido (motores sin potencia, navegador de misión cerrado, micro-ROS y calibración inactivos):

```
python capturar_mlp.py --estacion E1 --muestras 100 --salida evidencias/mlp_E1.csv
```
Repetir con E2, E3, E4 y nombres de archivo diferentes, colocando la tarjeta correcta y manteniendo condiciones de iluminación no usadas para entrenar; documentar iluminación/altura/sesión. El script usa biblioteca estándar, conserva muestras inválidas y descarta duplicados por contador. No manda órdenes al robot. El CSV se conserva incluso si la captura se interrumpe; revisar que se alcanzaron 100 muestras por clase. No confundir exactitud histórica de PC con esta validación nueva.

## Alcance y reversión
La MLP es una observación bajo demanda, solo estacionaria. No reemplaza ACI-AR ni modifica seguimiento, giro, Mamdani, rutas, dashboard o watchdog. No se añade tarea, polling periódico, calibración ni escritura NVS. No confirma automáticamente la estación al finalizar una orden: hacerlo requeriría intervenir el contrato de misión y validar nuevamente la integración, expresamente fuera de este cambio conservador. Puede consultarse manualmente cuando la misión haya terminado y el robot esté detenido. La ruta se registra en V1, RC1 (v110) y Astra sin alterar su selección.

Pruebas PC: 1700/1700 predicciones, 10 estados inválidos y frontera de vigencia, serialización JSON, selector, aislamiento y seis escenarios del supervisor simulado. No se dispone de Arduino-ESP32, por lo que no se acredita compilación/link, consumo real, ni ejecución física. Tras comprobar el arranque con motores desconectados y validar STOP, evaluar la locomoción con el procedimiento original. Si aparece cualquier regresión, reinstalar R13 original; no modificar perfiles para intentar ocultar una regresión.
