"""Compara las dos exportaciones originales: ESP32 eFLL vs MATLAB base."""
from pathlib import Path
from decimal import Decimal as D
from statistics import mean, median, stdev
import csv
import hashlib
import json

ROOT = Path(__file__).resolve().parent
TOL = D("0.05")

def read(name):
    with (ROOT/name).open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    result = {int(d["id"]): d for d in rows}
    assert len(rows) == len(result) == 10 and set(result) == set(range(1, 11))
    return result

e = read("resultados_efll.csv")
m = read("resultados_matlab.csv")
r = read("referencia_numerica.csv")
rows, errors, latency, ref_errors = [], [], [], []
for i in sorted(e):
    a, b, c = e[i], m[i], r[i]
    assert all(D(a[k]) == D(b[k]) == D(c[k]) for k in ("mm", "alpha10"))
    assert D(a["referencia_cm_s"]) == D(c["referencia_cm_s"])
    assert a["engine"] == "2"
    assert b["metodo"] == "Mamdani_numerico_MATLAB_base"
    ev, mv, rv = D(a["efll_cm_s"]), D(b["matlab_cm_s"]), D(c["referencia_cm_s"])
    assert all(v.is_finite() for v in (ev,mv,rv))
    error, er = abs(ev-mv), abs(ev-rv)
    t = int(a["latencia_us"])
    assert t >= 0
    errors.append(error); ref_errors.append(er); latency.append(t)
    rows.append({"id":i,"mm":int(a["mm"]),"alpha10":int(a["alpha10"]),
                 "referencia_cm_s":str(rv),"efll_cm_s":str(ev),"matlab_cm_s":str(mv),
                 "error_matlab_efll_cm_s":str(error),"error_efll_ref_cm_s":str(er),
                 "error_matlab_ref_cm_s":str(abs(mv-rv)),"latencia_us":t,
                 "estado":"PASS" if error <= TOL else "FAIL"})
with (ROOT/"comparacion_final.csv").open("w",encoding="utf-8",newline="") as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n");w.writeheader();w.writerows(rows)

def stats(vals):
    return {"MAE_cm_s":float(mean(vals)), "RMSE_cm_s":float(mean(x*x for x in vals).sqrt()), "max_cm_s":float(max(vals)),
            "casos_dentro_tolerancia":sum(x<=TOL for x in vals)}
data={"fecha":"2026-12-16","n":10,"motor":"Astra","engine":2,"tolerancia_cm_s":float(TOL),
      "metodo_matlab":"Mamdani_numerico_MATLAB_base","Fuzzy_Logic_Toolbox":False,
      "comparacion_matlab_efll":stats(errors),"comparacion_efll_referencia":stats(ref_errors),
      "latencia_efll_us":{"media":mean(latency),"mediana":median(latency),"min":min(latency),"max":max(latency),"desviacion_estandar_muestral":stdev(latency)},
      "sha256_originales":{f:hashlib.sha256((ROOT/f).read_bytes()).hexdigest() for f in ("resultados_efll.csv","resultados_matlab.csv")}}
(ROOT/"metricas.json").write_text(json.dumps(data,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
print(json.dumps(data,ensure_ascii=False,indent=2))
assert data["comparacion_matlab_efll"]["casos_dentro_tolerancia"] == 10
