# AMR V1.5.1 — Locomotion UI Hotfix
Base: V1.5.0. Cambios exclusivamente en JavaScript de LOC_PAGE y etiquetas de versión.
- La consulta periódica ya no deshabilita entradas ni botones por estar en curso.
- Las órdenes esperan una consulta pendiente; se comprueban token, epoch, disponibilidad y armado antes de enviarlas.
- Las condiciones de bloqueo, STOP, watchdog y heartbeat se conservan; un error de comunicación desarma.
- MotorModel.h, Locomotion.h, MotorBench.h, MicroROS_AP.h y ACI_Model.h intactos.

## Instalación
Extraer AMR_v1_5_1, abrir AMR_v1_5_1.ino, compilar con misma placa/core/partición. Actualizar OTA solo si cabe. VM desconectada durante carga y primer arranque. Recargar /locomocion con Ctrl+F5.

## Validación
Con VM desconectada, escribir 0.19 y 0, verificar foco y valores, calcular. Continuar P03–P05 sin movimiento. Ver README_V1_5_0.md para restricciones y ensayos físicos. Pruebas previas de escritorio se conservan como historial, no sustituyen validación ESP32.
