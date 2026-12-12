"""Controlador difuso Mamdani con scikit-fuzzy (pip install scikit-fuzzy).
Caso 1: robot móvil (distancia -> velocidad).  Caso 2: brazo robótico (fragilidad, tamaño -> fuerza).
Autómatas y Expertos · Unidad 2 · Sesión 4"""
import numpy as np
import skfuzzy as fuzz
from skfuzzy import control as ctrl

# ---------- Caso 1: robot móvil ----------
distancia = ctrl.Antecedent(np.arange(0, 6.01, 0.01), "distancia")   # m
velocidad = ctrl.Consequent(np.arange(0, 1.001, 0.001), "velocidad") # m/s
distancia["Cerca"] = fuzz.trimf(distancia.universe, [0, 0, 2])
distancia["Media"] = fuzz.trimf(distancia.universe, [1, 2.5, 4])
distancia["Lejos"] = fuzz.trapmf(distancia.universe, [3, 5, 6, 6])
velocidad["Lenta"] = fuzz.trimf(velocidad.universe, [0, 0, 0.3])
velocidad["Media"] = fuzz.trimf(velocidad.universe, [0.2, 0.5, 0.8])
velocidad["Rapida"] = fuzz.trimf(velocidad.universe, [0.7, 1, 1])
velocidad.defuzzify_method = "centroid"
reglas = [ctrl.Rule(distancia["Cerca"], velocidad["Lenta"]),
          ctrl.Rule(distancia["Media"], velocidad["Media"]),
          ctrl.Rule(distancia["Lejos"], velocidad["Rapida"])]
robot = ctrl.ControlSystemSimulation(ctrl.ControlSystem(reglas))
for d in (0.5, 1.5, 2.5, 3.5, 5.0):
    robot.input["distancia"] = d
    robot.compute()
    print(f"distancia = {d:.1f} m -> velocidad = {robot.output['velocidad']:.3f} m/s")

# ---------- Caso 2: brazo robótico ----------
tamano = ctrl.Antecedent(np.arange(0, 10.01, 0.01), "tamano")        # cm
fragilidad = ctrl.Antecedent(np.arange(0, 1.001, 0.001), "fragilidad")
fuerza = ctrl.Consequent(np.arange(0, 100.1, 0.1), "fuerza")         # %
tamano["Pequeno"] = fuzz.trimf(tamano.universe, [0, 0, 6])
tamano["Grande"] = fuzz.trimf(tamano.universe, [4, 10, 10])
fragilidad["Baja"] = fuzz.trimf(fragilidad.universe, [0, 0, 0.5])
fragilidad["Media"] = fuzz.trimf(fragilidad.universe, [0.25, 0.5, 0.75])
fragilidad["Alta"] = fuzz.trimf(fragilidad.universe, [0.5, 1, 1])
fuerza["Baja"] = fuzz.trimf(fuerza.universe, [0, 0, 50])
fuerza["Media"] = fuzz.trimf(fuerza.universe, [25, 50, 75])
fuerza["Alta"] = fuzz.trimf(fuerza.universe, [50, 100, 100])
reglas_b = [ctrl.Rule(tamano["Pequeno"] & fragilidad["Baja"], fuerza["Media"]),
            ctrl.Rule(tamano["Pequeno"] & fragilidad["Media"], fuerza["Media"]),
            ctrl.Rule(tamano["Pequeno"] & fragilidad["Alta"], fuerza["Baja"]),
            ctrl.Rule(tamano["Grande"] & fragilidad["Baja"], fuerza["Alta"]),
            ctrl.Rule(tamano["Grande"] & fragilidad["Media"], fuerza["Media"]),
            ctrl.Rule(tamano["Grande"] & fragilidad["Alta"], fuerza["Baja"])]
brazo = ctrl.ControlSystemSimulation(ctrl.ControlSystem(reglas_b))
for t, f in ((8, 0.1), (2, 0.1), (5, 0.5), (5, 0.9), (4.5, 0.7)):
    brazo.input["tamano"], brazo.input["fragilidad"] = t, f
    brazo.compute()
    print(f"tamaño = {t} cm, fragilidad = {f} -> fuerza = {brazo.output['fuerza']:.1f} %")
