# Avance 4 — Fase 2 · D01–D06
Ejecutar notebooks/01_auditoria_limpieza.ipynb de principio a fin en Jupyter.
Dependencias: pandas, numpy, jupyter, ipykernel.
Original: datos/color_crudo.csv (copia sin modificaciones).
Resultados: datos/color_limpio.csv y resultados/ con auditoría, descartes y límites IQR.
ATIME=0xEB es una hipótesis histórica, no metadata del CSV. Umbral de C inferior pendiente de calibración; una sola altura física sin valor en mm. No sustituye el dataset de órdenes. IQR global solo descriptivo; selección y escalado posterior exclusivamente con entrenamiento.
