# B01 activo — 1.9.6-b01a

Candidato de prueba rectilínea manual. No modifica Mamdani, sensores, micro-ROS, seguimiento de línea, ADT, tablas de motores, ni perfiles. Solo se añade el modo activo `kin_ground` y un temporizador local de duración fija en MotorBench. PWM común objetivo 30–40 %, ambos motores en avance, boost existente 55 %, rampa 5 puntos/20 ms, hold 200 ms. El boost está fuera del dominio del ajuste: medir en régimen. `v=0` solo preview; arranque válido no nulo; omega=0. No actualizaciones en sesión fija, incluso mediante modos previos. Watchdog 500 ms, límite local 1000–12000 ms; STOP físico accesible. En este modo manual NO hay detección de obstáculos ni seguimiento de línea; no es una misión autónoma. No se alteraron las rutinas de proximidad. La desconexión de VM y el espacio libre son imprescindibles. Parada en rueda libre, no frenado activo.

## Compilar
Abrir `AMR_v1_9_6/AMR_v1_9_6.ino` en Arduino IDE. Usar placa, core, particiones, bibliotecas de V1.9.6 ya operativa. Compilar antes de cargar. Guardar copia de V1.9.6 y del candidato diagnóstico. No se requieren cambios de perfiles ni calibraciones. Cerrar otros clientes de control. Después de cargar comprobar `/api/boot` muestra `1.9.6-b01a`. El dashboard anterior permanece intacto; el modo nuevo se usa por API desde Python.

## Primera prueba (ruedas elevadas)
Conectar PC al AP, micro-ROS desactivado, robot estable y ambas ruedas libres, operador junto al corte VM. En Ubuntu desde esta carpeta:

```bash
python3 b01_run.py --setup banco --label BANCO01 --v 0.15 --duration-ms 1000
```
El ejecutor pide ARMAR explícitamente; inicia una sola sesión. Comprueba 372 cuentas en ambos objetivos y régimen (traza), fin local y PWM final cero. Verificar visualmente que ambas ruedas giran hacia delante; si falla, cortar VM y no pasar a suelo. JSON en `evidencias_B01/`. No reintentar automáticamente. No se prueba movimiento físico en el entorno de desarrollo.

## Ensayos físicos (solo tras banco aprobado)
Corredor plano libre de 3 m como mínimo; sin personas/animales/obstáculos. Operador supervisa con acceso inmediato al corte VM. Colocar una marca inicial 0,25 m por delante de la referencia del centro del eje de ruedas, y otra 0,90 m más adelante. Grabar fijo desde arriba o lateral perpendicular con escala y ambas marcas visibles. Usar el mismo punto de referencia del robot en ambas marcas; verificar visualmente que llega a la primera ya en régimen. Si no, aumentar aproximación y ajustar longitud/tiempo dentro del límite; no extrapolar. Ensayos 12 s máximo; abortar si hay deriva, colisión, atasco o peligro. Dejar espacio libre tras la meta para parada por rueda libre. El robot no se detiene por detectar las marcas, solo por temporizador/STOP/watchdog. No usar la navegación ni GUI simultáneamente. Si el recorrido no es recto, registrar desvío lateral y no maquillar mediciones.

Primera corrida de suelo:
```bash
python3 b01_run.py --setup suelo --label L1 --v 0.11121749 --duration-ms 12000
```
Tres repeticiones por referencia L 0.11121749, M 0.14187874, I 0.15414324 (37%), H 0.17253999. Ejecutar una a la vez tras recolocar el robot y revisar evidencia. Mantener condiciones y carga similares. Completar `B01_mediciones.csv` con distancia realmente medida, FPS real (video de tasa constante, o usar timestamps reales), fotogramas y desviación. Tiempo = (frame_fin-frame_inicio)/FPS; v = distancia/tiempo. Guardar videos y JSON con ID de ensayo. La medición externa no es una estimación basada en PWM. Registrar cualquier intento fallido. Propuesta: MAPE por nivel <=5%, máximo individual <=10%, CV por nivel <=5%, 0 colisiones, desvío lateral <=0.05 m. Si no cumple, informar diferencia de dominio entre calibración A17 con seguimiento de línea y ensayo manual, no recalibrar sobre los datos de validación sin nueva prueba independiente. No hay realimentación de velocidad ni medición de omega; no se acredita giros.

El archivo JSON documenta inicio, heartbeat, comandos LEDC y fin de sesión, no RPM ni velocidad física. Si se obtienen `electrical_pass:false`, no contabilizar como ensayo completo, guardar evidencia. El runner no modifica sensores; no utiliza la API de proximidad.
