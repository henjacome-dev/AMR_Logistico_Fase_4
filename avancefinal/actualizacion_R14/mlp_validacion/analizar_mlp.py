"""Reproduce las métricas de las 40 inferencias MLP R14, sin dependencias externas."""
import csv
import hashlib
import json
import math
from collections import Counter
from pathlib import Path
from statistics import mean, median, stdev

ROOT = Path(__file__).resolve().parent
CLASES = {"E1": "azul", "E2": "amarillo", "E3": "verde", "E4": "rojo"}
operador = json.loads((ROOT / "validacion_operador.json").read_text(encoding="utf-8"))
rows = []
for p in sorted((ROOT / "telemetria_original").glob("*.json")):
    raw = p.read_bytes()
    d = json.loads(raw)
    assert d["model"] == "MLP-3-8-4" and d["engine"] == 2
    assert d["status"] == "predicted" and d["valid"] is True and d["sample_mode"] == 1
    assert d["station"] in CLASES and CLASES[d["station"]] == d["color"]
    probs = d["probabilities"]
    assert len(probs) == 4 and all(math.isfinite(x) and 0 <= x <= 1 for x in probs)
    assert abs(sum(probs) - 1) < 1e-6
    assert max(range(4), key=probs.__getitem__) == list(CLASES).index(d["station"])
    assert p.name.startswith(f"AMR-MLP-{d['station']}-muestra-{d['samples']}-")
    rows.append({"archivo": p.name, "sha256": hashlib.sha256(raw).hexdigest(),
                 **d, **{f"p_E{i+1}": x for i, x in enumerate(probs)},
                 "confianza_pct": max(probs)*100,
                 "delta_heap_bytes": d["heap_after_bytes"] - d["heap_before_bytes"]})
rows.sort(key=lambda d: d["samples"])
assert len(rows) == operador["telemetrias_json"] == 40
assert len({d["samples"] for d in rows}) == 40
assert Counter(d["station"] for d in rows) == {k:10 for k in CLASES}
assert operador["pruebas_fisicas"] == operador["clasificaciones_correctas"] == len(rows)
# La identidad de etiqueta y predicción se sustenta en la confirmación humana,
# no en un segundo campo de clase real dentro del JSON.
for d in rows:
    d["clase_real_confirmada_operador"] = d["station"]
    d["acierto_confirmado_operador"] = 1

def stats(vals):
    return {"min": min(vals), "max": max(vals), "mean": mean(vals),
            "median": median(vals), "std_muestral": stdev(vals)}

def csv_write(path, records):
    with (ROOT / path).open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(records[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(records)

csv_write("muestras.csv", [{k:v for k,v in d.items() if k != "probabilities"} for d in rows])
csv_write("manifiesto_sha256.csv", [{"archivo": d["archivo"], "sha256": d["sha256"]} for d in rows])
per_class = []
for station, color in CLASES.items():
    rr = [d for d in rows if d["station"] == station]
    p, t = stats([d["confianza_pct"] for d in rr]), stats([d["inference_us"] for d in rr])
    per_class.append({"estacion":station, "color": color, "n":len(rr),
        "aciertos_confirmados_operador":sum(d["acierto_confirmado_operador"] for d in rr),
        "exactitud_confirmada_pct":100.0,
        **{f"confianza_pct_{k}": v for k,v in p.items()},
        **{f"latencia_us_{k}":v for k,v in t.items()},
        **{f"{k}_media":mean(d[k] for d in rr) for k in ("r","g","b","c")}})
csv_write("resumen_por_clase.csv",per_class)
metric_keys = ["confianza_pct","inference_us","age_ms","parameter_bytes","scaler_bytes",
    "heap_before_bytes","heap_after_bytes","min_heap_bytes","delta_heap_bytes","sketch_bytes"]
metrics = {"modelo":"MLP-3-8-4","n":len(rows),"validas":sum(d["valid"] for d in rows),
    "aciertos_confirmados_operador":sum(d["acierto_confirmado_operador"] for d in rows),
    "exactitud_confirmada_pct":100*operador["clasificaciones_correctas"]/operador["pruebas_fisicas"],
    "parametros_y_normalizacion_bytes":rows[0]["parameter_bytes"]+rows[0]["scaler_bytes"],
    "metricas":{k:stats([d[k] for d in rows]) for k in metric_keys},
    "por_clase":per_class}
(ROOT/"metricas.json").write_text(json.dumps(metrics,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
print(f"OK: {len(rows)} JSON válidos, 40/40 correctas por confirmación del operador. Latencia media: {metrics['metricas']['inference_us']['mean']:.2f} us.")
