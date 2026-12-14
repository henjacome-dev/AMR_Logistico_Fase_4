# ASTRA RC25 — Línea base exitosa reconstruida

**Transferencia técnica, 13 de diciembre de 2026 (Ecuador).** Base: `AMR_RC25_giros_y_seguimiento.zip` de Astra, firmware `1.10.0-rc25-adt-precision`. No es nuestro otro RC25 de recuperación integral. No es una copia binaria de la instalación física: se reconstruye a partir del ZIP original, los instaladores efectivamente entregados y los cambios PowerShell registrados en la conversación. La misión original fue exitosa; esta reconstrucción pasó ensayos host, pero no se ha compilado para ESP32 ni ejecutado físicamente. No contiene Credenciales.h. No publicar claves ni tokens.

## Resultado que se preserva
Orden `325a829aba2241b3905250a61a9f9a1d`, success=1, reason=completed, metrics_complete=1. HIGH, 0.17253999 m/s modelados; tiempo 78.625 s; 3 paradas, 3 retornos con checkpoints, 3 replans; C1,C2,C3 bloqueados; 8 giros con evento de confirmación 010. `collision=UNVERIFIED`; no se afirma ausencia de colisiones ni repetibilidad estadística. La fuente de motores es regulada a 5 V según el operador; no atribuir variaciones a caída progresiva de batería sin medición bajo carga. La batería se apagó después, de modo que no se dispone del JSON integral de esta misión ni de telemetría volátil. Véase `Transferencia/DOCTRINA_NO_NEGOCIABLE.md` y `Transferencia/evidencia_mision.csv` (transcripción del resumen de consola, no archivo bruto).

## Preparación local (solo si se necesita desplegar)
La prioridad es conservar la instalación que ya funcionó. No sobrescribirla. Para preparar una copia independiente, usar `python .\preparar_rc25.py "$env:USERPROFILE\Downloads\AMR_1_10_0_generado"` desde la raíz, con la fuente RC24 propia para importar credenciales locales. Si ya existe Credenciales.h en la instalación física, no enviarlo a Astra. Conservar placa, core, librerías, particiones y perfiles NVS originales. Consultar las instrucciones originales archivadas en Transferencia. Compilar con potencia de motores desconectada, verificar STOP, watchdog, polaridades y sensores antes de pruebas físicas. No se requiere desplegar este ZIP para enviar el código a Astra.

## Comando de referencia (Windows)
```
python mission_v110_rc25.py A4 D2 --heading W --interior --vmax HIGH --alpha 1.2 --stop-mm 120 --validated-stop --auto-replan --recovery-center-ms 500 --linea suave --centro-paso-ms 550 --giro-i-ms 600 --giro-d-ms 600
```
Añadir `--preview` para planificar sin conexión ni movimiento. Para una prueba física mantener pista cerrada, supervisión directa, corredor posterior despejado y corte físico accesible. No hay sensor trasero. No transmitir órdenes desde el dashboard en paralelo. El umbral 120 es predeterminado en la navegación normal y 200 se rechaza. Los modos especiales de medición conservan 200 mm por contrato original; no son navegación normal. El techo de adquisición de 2000 ms se envía en stage para rutas normales y se preservan 1500 ms para mediciones. No se modifica AS07_stage.py ni los límites del firmware.

## Diferencias y verificaciones
- Solo tres archivos de producción difieren del original: MotorBench.h, AdtTiming.h, Windows/mission_v110_rc25.py. Ver diff en Transferencia.
- Reconstrucción de la interfaz: no conocemos el rango exacto de centrado que quedó en el PC, por lo que se habilita la unión de 300–800 ms por 10 con el rango original 682–802 por 10. Se fijan 550 y 600 como defaults de centrado y giro derecho para evitar volver accidentalmente a 742/610. Estas son decisiones de empaquetado, no cambios físicamente ensayados; el comando explícito exitoso es idéntico. El default de vmax original MEDIUM no cambia; indicar HIGH explícitamente.
- Se conservan los ensayos originales y se añaden comprobaciones de la reconstrucción. `python Pruebas/probar.py` (g++ C++17, Python, sin hardware). Los resultados nuevos están en `Transferencia/PRUEBAS_HOST.txt`. Los archivos de Resultados y LEEME_original_Astra.md son históricos del paquete inicial, no resultados de la misión exitosa.
- Verificar SHA256SUMS.txt. El diff permite cotejar la instalación física, que es la fuente de verdad. No se ha podido verificar identidad bit a bit con el PC del operador.
