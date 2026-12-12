# Estado y ruta de cierre

## Mamdani V2 (diseño A01–A05)
Entrada distancia frontal filtrada (cm), normalización clamp(d/alpha,0,100). Cerca [0,0,20,40], media [25,45,70], lejos [55,80,100,100]. Tres reglas cerca→LOW, media→MEDIUM, lejos→HIGH; mínimo, máximo, centroide. Centros de salida 11.121749 / 14.187874 / 17.253999 cm/s, semiancho triangular 3.066125 cm/s. Factores 0.8 / 1.0 / 1.2. Cuantización al centro más próximo, empate inferior, máximo por orden. Histéresis asimétrica candidata 4 cm físicos: desaceleración inmediata, aceleración con margen adicional. Datos de simulación en `simulaciones/A05_Mamdani_V2/`.

La distancia de parada física de 15 cm es objetivo, no umbral instalado. La protección frontal existente de 20 cm no se reduce sin evidencia de frenado y giro. Las pérdidas de eco no equivalen a espacio libre. No hay validación física de retorno seguro en esta etapa.

## Secuencia
A01–A05: diseño/simulación disponibles. B01–B07: implementar y verificar firmware candidato, supervisor y métricas. C01–C04: matriz experimental y órdenes reales. D01–D03: limpieza de órdenes. E01–E05: regresiones y selección. F01–F04: repositorio, informe, video, auditoría. No sustituye la numeración académica original.

La rúbrica oficial se encuentra en el documento del curso «Proyecto 1 — AMR logístico en almacén», secciones 8 y 9. No se redistribuye el documento docente.
