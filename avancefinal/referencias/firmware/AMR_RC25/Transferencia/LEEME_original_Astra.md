# AMR RC25 · Centrado del eje, giro de 90° y seguimiento

**Candidata experimental para el ESP32 del proyecto RC24.** Se entrega el código fuente. Las pruebas se ejecutaron en escritorio. Falta compilar con tu entorno Arduino y medir en tu chasis. El programa usa los tres sensores IR existentes. El ángulo y la posición del eje se comprueban sobre la pista.

## 1. Preparar sin modificar RC24

1. Descomprime este ZIP y el RAR original. Conserva la carpeta activa de RC24, sus perfiles y el firmware anterior para volver atrás. No borres la memoria NVS.
2. En PowerShell, abre la carpeta que contiene este archivo y ejecuta lo siguiente. Cambia la ruta del RAR descomprimido si está en otro sitio.

```powershell
python .\preparar_rc25.py "$env:USERPROFILE\Downloads\AMR_1_10_0_generado"
python -m pip install -r .\Windows\requirements.txt
```

El primer comando copia solo las tres constantes de red y OTA del sketch RC24 a un archivo privado local, `AMR_v1_10_0\Credenciales.h`. También acepta la ruta exacta de tu .ino de RC24. Si las carpetas AMR_RC25 y AMR_1_10_0_generado están una junto a otra, basta con `python .\preparar_rc25.py`. Usa la copia que corresponda al robot. Mantén las claves en privado. Si la carpeta contiene otras claves, el programa evita sobrescribirlas.

3. Abre `AMR_v1_10_0\AMR_v1_10_0.ino` en Arduino IDE. Conserva placa ESP32 clásico, partición, core, WebSockets, eFLL y micro_ros_arduino de la instalación que ya compila RC24. Las páginas web están en WebAssets.h. No copies los archivos de Pruebas al sketch.
4. Compila primero, revisa el tamaño y carga con la alimentación de potencia de motores desconectada. Confirma en `http://192.168.4.1/api/boot` la versión `1.10.0-rc25-adt-precision`. Usa el supervisor nuevo para las pruebas. El panel conserva sus modos anteriores.
5. Con ruedas elevadas, confirma polaridad de cada rueda, lectura IR izquierda–centro–derecha, STOP y parada al perder comunicación. La concesión de movimiento caduca a los 500 ms. Si falla una prueba, corta la potencia y revisa antes de tocar la pista.

## 2. Ensayos por separado

Desde la misma ventana de PowerShell, entra en la carpeta del supervisor. Los comandos con `--preview` calculan la ruta sin conectarse al AMR.

```powershell
cd .\Windows
python .\mission_v110_rc25.py A4 A1 --heading W --interior --linea original --preview
python .\mission_v110_rc25.py A4 A1 --heading W --interior --linea suave --preview
python .\mission_v110_rc25.py A4 B2 --heading W --interior --medir-centro --preview
python .\mission_v110_rc25.py A4 B2 --heading W --interior --medir-giro --preview
python .\mission_v110_rc25.py D4 C3 --heading W --interior --medir-giro --preview
```

**Para una prueba física** verifica la ruta impresa, la posición de origen en 111 y el sentido W hacia la columna anterior. Utiliza pista cerrada sin obstáculos, personas ni animales, con supervisión directa y corte de potencia al alcance. Ejecuta solo el ensayo elegido quitando `--preview`. El supervisor pide escribir `ARRANCAR`. Vuelve a colocar el robot en la misma pose antes de cada repetición. No envíes otras órdenes desde el panel en paralelo.

| Ensayo | Dónde se detiene | Qué medir |
|---|---|---|
| A4 a A1 en recta | A1 | Máxima desviación lateral en mm, pérdidas y cambios de lado por 100 lecturas. |
| A4 a B2 con --medir-centro | A2, antes de girar | Distancia longitudinal del punto medio entre ruedas motrices al centro del cruce, tras detenerse. Positiva si se pasó. |
| A4 a B2 con --medir-giro | A2, al terminar el giro izquierdo | Ángulo desde la dirección de llegada, desplazamiento del eje y patrón IR en reposo. |
| D4 a C3 con --medir-giro | D3, al terminar el giro derecho | Las mismas mediciones en sentido contrario. |
| A4 a B2 sin modo de medición | B2 si se confirma la salida | El evento 93 debe mostrar 010 antes de reanudar el conteo de nodos. |

En ambos ensayos de medición el destino define la dirección de salida. El robot omite el último tramo. Un ensayo terminado registra `measurement_complete=1` y `success=0` porque no llegó al destino. Un 000 persistente tras la pausa termina en fallo con los motores desactivados. No se intenta corregir a ciegas en esa fase.

**Límite del sistema heredado.** La política de espacio abierto de RC24 puede tratar un NO_ECHO o FAULT frontal reciente como distancia lejana. Los laterales son informativos en las misiones difusas. Una lectura inválida no demuestra que el camino esté libre. Si detectas fallos de eco, detén el ensayo. No hay sensor posterior en esta configuración. Los ensayos propuestos mantienen la reversa y la replanificación desactivadas.

## 3. Calibrar sin recompilar

Usa la misma carga, batería, superficie y posición de inicio. Marca sobre el chasis la línea que une los centros de las ruedas motrices y el punto medio. Una cámara fija desde arriba y una referencia de 90° permiten comprobar si el robot gira alrededor de ese punto.

1. Compara cinco rectas con cada opción de línea. Alterna el orden. Conserva `suave` si reduce el vaivén físico sin aumentar pérdidas ni error lateral. `original` desactiva exclusivamente el suavizado de recta y conserva el giro RC25.
2. Prueba el centrado antes de tocar los ángulos. Si en tres ensayos seguidos el eje se queda corto, suma 10 ms con `--centro-paso-ms 752`. Si se pasa, prueba `--centro-paso-ms 732`. Empieza en 742 ms. Repite y comprueba de nuevo el eje. El tiempo de centrado inicial desde extensión exterior sigue en 525 ms y el retorno conserva su ajuste independiente.
3. Con el centro ya ajustado, mide cinco giros por sentido. Si la mediana queda por debajo de 90° y el sentido del error es consistente, suma 10 ms al lado afectado. Si supera 90°, resta 10 ms. Por ejemplo, para una izquierda corta, añade `--giro-i-ms 610`. Para una derecha larga, añade `--giro-d-ms 600`. Si el error cambia de signo, revisa dispersión de la posición inicial, deslizamiento, batería y carga. El patrón IR aislado no mide grados.
4. Repite los parámetros elegidos en cada orden. No quedan grabados en NVS. Ejemplo de previsualización con los valores iniciales para una misión corta.

```powershell
python .\mission_v110_rc25.py A4 B2 --heading W --interior --vmax MEDIUM --centro-paso-ms 742 --giro-i-ms 600 --giro-d-ms 610 --linea suave --preview
```

El supervisor admite ajustes en pasos de 10 ms. El rango experimental de centrado es de 682 a 802 ms, el izquierdo de 560 a 640 ms y el derecho de 570 a 650 ms. Son límites de ajuste propuestos para esta candidata. Que un valor sea aceptado por el programa no acredita su precisión.

## 4. Revisar evidencia y volver a RC24

Usa el siguiente comando desde Windows para generar tablas con los JSON ya guardados.

```powershell
python .\analizar.py .\evidencias_110_rc25 --salida .\analisis_rc25
```

Abre `tramos.csv` y `giros.csv`. Importa las columnas IR como texto para conservar ceros iniciales. Completa `Resultados\mediciones_pista.csv` con las mediciones físicas. Para interpretar los eventos y los ensayos en escritorio, consulta `Resultados\DIAGNOSTICO.md`.

Si la prueba empeora el control, interrumpe el ensayo. Con el AMR detenido y los motores sin alimentación, vuelve a compilar y cargar la copia original de RC24 y usa su supervisor correspondiente. Los archivos originales quedan intactos.
