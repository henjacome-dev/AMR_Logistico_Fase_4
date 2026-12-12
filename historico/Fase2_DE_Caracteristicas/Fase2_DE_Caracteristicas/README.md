# Avance 4 — Fase 2 · D01–D06 y E01–E12

Ejecutar `notebooks/01_auditoria_limpieza.ipynb` y luego `notebooks/02_caracteristicas.ipynb` de principio a fin. Ambos notebooks conservan resultados ejecutados. Dependencias: pandas, numpy, matplotlib, jupyter, ipykernel. En Ubuntu, preferir un entorno virtual con `python3 -m venv .venv`, `source .venv/bin/activate`, `pip install pandas numpy matplotlib jupyter ipykernel`, `jupyter notebook` (requiere Internet para instalar dependencias).

- `datos/color_crudo.csv`: copia del original, 1200 filas.
- `datos/color_limpio.csv`: salida D; criterios de saturación provisionales (ATIME=0xEB histórico), límite inferior de C pendiente.
- `datos/color_caracteristicas.csv`: 19 columnas originales + 8 calculadas, 12 entradas candidatas en total. H en grados, S en [0,1].
- `resultados/`: auditoría D, pruebas numéricas E, estadísticas, sensibilidad descriptiva y gráficos.

No se imputan alturas ni se añaden muestras sintéticas. Una altura física sin mm documentados. Análisis de iluminación descriptivo, no selección ni ajuste de modelos. Para F/G reservar una iluminación y ajustar selección y escalado exclusivamente sobre entrenamiento. No utilizar metadatos como entradas. El dataset de órdenes todavía falta.
