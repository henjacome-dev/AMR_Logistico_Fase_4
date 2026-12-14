# AMR logístico en almacén — MEC451

Proyecto de Autómatas y Expertos. Consolidación de archivos disponibles al 11 de diciembre de 2026 (Ecuador). **Estado: desarrollo del Avance 4; no es una entrega final validada.**

## Arquitectura y estado

AMR diferencial con ESP32, TB6612FNG, sensores HC-SR04, TCRT5000 y TCS34725. PC para planificación A*, comunicación y análisis ML. El firmware base recuperado es `1.9.6-b01h1` (carpeta `firmware/AMR_v1_9_6`). Los perfiles originales de seguimiento de línea no se han alterado durante esta consolidación. Las credenciales se sustituyeron por marcadores; configurar localmente antes de compilar/cargar. No publicar contraseñas ni tokens.

| Componente | Estado / ubicación |
|---|---|
| Firmware y diagnóstico HTTP | `firmware/` — código recuperado; no recompilado en esta consolidación |
| Datos de color | `datos/` — CSV crudos/procesados; 1.600 lecturas según documentación consolidada |
| ML de color | `notebooks/`, `modelos/`, `resultados/` — ocho notebooks; consultar resultados y limitaciones |
| Evidencias reales previas | `evidencias/` — JSON, CSV, logs, ensayos de navegación y comunicaciones |
| Simulaciones | `simulaciones/` — B06 y A05, datos **sintéticos** separados |
| Herramientas | `herramientas/` — scripts de prueba y referencias de control difuso |
| Versiones anteriores | `historico/` — snapshots, no firmware activo |

## Reproducción

Para color, consultar `docs/color_README.md` y `requirements.txt`. Ejecutar los notebooks desde la raíz o según sus instrucciones. Los modelos serializados joblib son artefactos de las ejecuciones previas; no cargar modelos de fuentes no confiables. Para simulaciones, seguir el README de cada paquete. En A05, ejecutar `python a05.py` desde la carpeta que contiene ese script, con numpy y pandas. No mezclar sus CSV con datos físicos.

Para el firmware, consultar los README y scripts incluidos en `firmware/`. Restaurar únicamente en una copia local las credenciales de AP/OTA, revisar dependencias de Arduino ESP32/micro-ROS y compilar para la placa correspondiente. Los marcadores de credenciales no son claves de producción. Este repositorio no modifica el firmware instalado en el robot.

## Avance 4: pendientes críticos

- Fase A (Mamdani SISO): diseño A01–A05 y simulación longitudinal disponibles. Integración B01–B07 pendiente. STOP físico objetivo 15 cm; protección instalada 20 cm. Giro, retorno y replanificación físicos no validados por A05.
- 15 órdenes reales con tres velocidades máximas y tres factores de escala; no considerar las misiones preliminares ni los ensayos sintéticos como órdenes válidas. Completar 27 para la final.
- Limpieza de órdenes y regresiones lineal, polinómica de grado 2 y bosque aleatorio con MAE y R². No se incluyen métricas inventadas.
- Informe de 2 páginas, video de revisión (máximo 8 minutos), y etiqueta `avance4` cuando exista entrega real. No se crea esa etiqueta prematuramente.
- Presentación final: evasión local, equivalencia MATLAB/eFLL, optimización y validación real; cámara OV7670/ESP32-S como alternativa futura, no integrada.

Consultar `docs/ESTADO.md`, `docs/INVENTARIO.csv` y `docs/SEGURIDAD.md`. Se excluyeron deliberadamente conversaciones privadas, perfiles personales, material docente y fotografías/capturas no revisadas. Este repositorio conserva los archivos técnicos disponibles, no acredita automáticamente los avances 1–3 de Gazebo si sus proyectos originales no están presentes.


<!-- AMR-AVANCEFINAL -->
## Entrega final - AMR-001 (14/12/2026)

- [Indice tecnico, resultados y limitaciones](avancefinal/README.md)
- [Informe IEEE de ocho paginas](avancefinal/informe/AMR_001_Informe_Tecnico_IEEE.pdf)
- [Reproduccion de las pruebas y pipelines](avancefinal/REPRODUCCION.md)

Etiquetas de esta entrega: `avancefinal` y `final`. Se conserva `avance4`.
<!-- /AMR-AVANCEFINAL -->
