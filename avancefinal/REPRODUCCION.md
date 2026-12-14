# Reproducción y trazabilidad

Ejecutar desde la carpeta de cada fase. Python 3.10+; seguir versiones de `requirements.txt` y README de cada paquete. Los archivos Joblib son serializaciones de Python: cargarlos solo si se confía en su origen y con versiones compatibles con las indicadas en el paquete. No se requiere ESP32 para C–F. No ejecutar scripts de movimiento para una demostración offline.

```powershell
# Desde la raíz del repositorio:
Push-Location avancefinal/fases/AMR_Fase_C
python procesar.py
python -m unittest discover -s pruebas -v
Pop-Location
Push-Location avancefinal/fases/AMR_Fase_D
python -m pip install -r requirements.txt
python optimizar.py
python -m unittest discover -s pruebas -v
Pop-Location
Push-Location avancefinal/fases/AMR_Fase_E
python -m pip install -r requirements.txt
python evaluar.py
python -m unittest discover -s pruebas -v
Pop-Location
Push-Location avancefinal/fases/AMR_Fase_F
python -m pip install -r requirements.txt
python acreditar.py
Pop-Location
```

Las ejecuciones por defecto de D/E reproducen el estado bloqueado del dataset distribuido; no entrenan modelos con datos reales inexistentes. Para actualizar C/D/E usar las opciones documentadas en los README respectivos y registrar la nueva evidencia con un commit distinto. No modificar ni mover etiquetas ya publicadas.

A/B: seguir sus instrucciones locales de compilación y prueba con los motores sin alimentación. La validación en ESP32 y MATLAB/eFLL debe registrarse separadamente. La fuente IEEE se compila con la plantilla IEEEtran; se conserva el PDF ya generado y revisado.

El manifiesto documenta los archivos originales en el momento de preparar esta entrega. Las salidas regeneradas pueden cambiar después de ejecutar los programas.
