# AMR-001 | Entrega final — MEC451

Universidad Ecotec · Autómatas y Expertos · Proyecto 1 · corte: 14/12/2026.

Esta carpeta complementa el Avance 4 existente. No sustituye los datos, notebooks, simulaciones ni el historial de la entrega anterior. La etiqueta prevista es `avancefinal`; `final` es un alias para el requisito de entrega final. Ambas deben apuntar al mismo commit.

## Entregables

| Frente | Evidencia y código | Estado al corte |
|---|---|---|
| A — MLP | [Fase A](fases/AMR_Fase_A_MLP/README.md) · [Equivalencia host](fases/AMR_Fase_A_MLP/resultados/resumen_host.csv) | 1.700/1.700 predicciones coincidentes Python/C++; despliegue y mediciones ESP32 pendientes |
| B — Mamdani | [Fase B](fases/AMR_Fase_B_Mamdani/README.md) · [10 referencias](fases/AMR_Fase_B_Mamdani/referencia_numerica.csv) | Referencia numérica y banco eFLL; comparación real MATLAB/eFLL pendiente |
| C — Datos | [Fase C](fases/AMR_Fase_C/README.md) · [Auditoría](fases/AMR_Fase_C/resultados/resumen.json) | 22 órdenes históricas de diagnóstico, 0/27 factoriales elegibles |
| D — Optimización | [Fase D](fases/AMR_Fase_D/README.md) · [Notebook](fases/AMR_Fase_D/06_regresion_optimizacion.ipynb) | Pipeline y malla 20×20 implementados; entrenamiento y óptimo experimental pendientes |
| E — Impacto | [Fase E](fases/AMR_Fase_E/README.md) · [Brechas](fases/AMR_Fase_E/analisis_brechas.md) | Evaluador implementado; 0/10 iniciales y 0/10 optimizadas acreditadas |
| F — A* | [Fase F](fases/AMR_Fase_F/README.md) · [Resultados](fases/AMR_Fase_F/resultados/resumen.json) | 14.400/14.400 comparaciones A*/BFS, 17 pruebas específicas; offline |
| G — Informe | [PDF IEEE](informe/AMR_001_Informe_Tecnico_IEEE.pdf) · [Fuente LaTeX](informe/latex/AMR_001_IEEE.tex) | 8 páginas; autoría colectiva por completar si corresponde |
| H — Repositorio | Este índice, manifiesto y documentación de reproducción | Publicación por el titular del repositorio |
| I — Presentación | No incluida en este corte | Diapositivas, video y defensa pendientes |

## Referencias de implementación

- [RC25](referencias/firmware/AMR_RC25/LEEME.md): base histórica de la misión exitosa; no representa necesariamente el firmware más reciente instalado. No se incluyen credenciales privadas; la preparación local requiere las propias. No cargar ni ejecutar órdenes físicas como parte de la reproducción offline.
- [Modelos y datos cromáticos](referencias/machine_learning/Fase3_HIJ_Modelos/README.md): paquete acumulativo A15/D03 conservado en un subdirectorio independiente para evitar sobrescribir el Avance 4. Incluye registros, notebooks, modelos y resultados existentes.
- [Evidencias PC](referencias/evidencias_PC/): archivos originales de la ejecución J.

## Reproducción

Consultar [REPRODUCCION.md](REPRODUCCION.md) y el README de cada fase. Las pruebas de escritorio no certifican el movimiento físico. Los datos sintéticos de tests no son registros experimentales.

## Estado técnico y limitaciones

Se conserva como evidencia histórica la misión A4 → D2 de RC25 (78,625 s, tres replanificaciones, ocho adquisiciones 010). El registro integral original no está disponible en el paquete, y la colisión está sin verificar. La distancia frontal CBF mínima reportada fue 81 mm. RC25 bloquea nodos completos, no aristas individuales. El rodeo local no se implementó; se emplea retorno y replanificación, sin equivalencia automática con el requisito docente. La red MLP se exportó a C++ nativo, no a TensorFlow Lite Micro; el reconocimiento físico, la latencia y la memoria efectiva están pendientes. Los resultados de las fases D/E no se presentan como mediciones reales. No se ha certificado repetibilidad de la integración física.

Las credenciales, exportaciones privadas de conversaciones y datos ajenos a la entrega se excluyen. Consultar [MANIFIESTO.json](MANIFIESTO.json) para las huellas SHA-256 del contenido distribuido (excluye el propio manifiesto).
