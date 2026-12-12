# Inventario de parámetros V1.7.9

Valores de fábrica serializados por el código de perfiles. Rangos experimentales sujetos a validación cruzada. I = motor B; D = motor A.

| Grupo | Campo | Descripción | Rango | P01 | P02 | P03 | P04 | P05 |
|---|---|---|---|---:|---:|---:|---:|---:|
| Misión | `duration` | Duración global ms (0 = sin límite) | 0–60000 | 15000 | 15000 | 15000 | 15000 | 15000 |
| Misión | `segmentMax` | Timeout por segmento ms | 1000–60000 | 15000 | 15000 | 15000 | 15000 | 15000 |
| Misión | `segment` | Tiempo nominal 45 cm ms | 500–15000 | 5000 | 1966 | 1966 | 2613 | 2613 |
| Misión | `speedMmS` | Velocidad de referencia mm/s | 20–400 | 90 | 229 | 229 | 172 | 172 |
| Actuación | `crossPeriod` | Control cruce ms | 10–50 | 10 | 20 | 20 | 20 | 20 |
| Actuación | `crossRampStep` | Rampa cruce cuentas LEDC | 10–102 | 102 | 51 | 51 | 51 | 51 |
| Actuación | `crossRampMs` | Intervalo rampa cruce ms | 10–100 | 10 | 20 | 20 | 20 | 20 |
| Recuperación | `exitMemory` | Memoria de desviación en salida ms | 50–3000 | 1500 | 1500 | 1500 | 1500 | 1500 |
| Actuación | `period` | Intervalo control ms | 10–50 | 10 | 20 | 20 | 20 | 20 |
| Actuación | `rampStep` | Paso rampa LEDC (1023=100%) | 10–102 | 102 | 51 | 51 | 51 | 51 |
| Actuación | `rampMs` | Intervalo rampa ms | 10–100 | 10 | 20 | 20 | 20 | 20 |
| Nodo | `confirmSamples` | Muestras 111 | 2–20 | 2 | 2 | 4 | 2 | 4 |
| Nodo | `confirmMs` | Confirmación mínima ms | 0–500 | 0 | 0 | 60 | 0 | 60 |
| Nodo | `rearmSamples` | Muestras rearme | 3–30 | 3 | 3 | 3 | 3 | 3 |
| Nodo | `rearmMs` | Línea válida continua ms | 100–1000 | 150 | 150 | 200 | 150 | 200 |
| Nodo | `minExit` | Mínimo desde nodo ms | 100–1000 | 150 | 150 | 150 | 150 | 150 |
| Nodo | `maxExit` | Timeout salida ms | 500–3000 | 1500 | 1500 | 1500 | 1500 | 1500 |
| 101 | `entry101` | Presupuesto entrada ms | 0–300 | 120 | 120 | 120 | 120 | 120 |
| 101 | `exit101` | Presupuesto salida ms | 0–300 | 120 | 120 | 120 | 120 | 120 |
| 101 | `gateMin` | Inicio ventana % | 20–100 | 55 | 55 | 55 | 55 | 55 |
| 101 | `gateMax` | Fin ventana % | 100–250 | 180 | 180 | 180 | 180 | 180 |
| 101 | `trackAge` | Historial válido ms | 10–100 | 100 | 100 | 100 | 100 | 100 |
| 101 | `badSamples` | Muestras fallo ambiguo | 2–5 | 2 | 2 | 2 | 2 | 2 |
| Recuperación | `lossSamples` | Muestras pérdida | 2–5 | 2 | 2 | 2 | 2 | 2 |
| Recuperación | `pauseMs` | Pausa ms | 50–300 | 100 | 100 | 100 | 100 | 100 |
| Recuperación | `searchMs` | Arco máximo ms | 100–500 | 350 | 350 | 350 | 350 | 350 |
| Recuperación | `recoveryMs` | Episodio máximo ms | 200–1200 | 700 | 700 | 700 | 700 | 700 |
| Recuperación | `maxRecoveries` | Búsquedas máximas | 0–3 | 2 | 2 | 2 | 2 | 2 |
| Recuperación | `recentMs` | Memoria desviación ms | 50–600 | 400 | 400 | 400 | 400 | 400 |
| Recuperación | `alignMs` | Alineación ms | 50–500 | 100 | 100 | 100 | 100 | 100 |
| Recuperación | `alignSamples` | Muestras centradas | 3–30 | 3 | 3 | 3 | 3 | 3 |
| Recuperación | `recoveryPeriod` | Control recuperación ms | 10–50 | 10 | 10 | 10 | 10 | 10 |
| Recuperación | `recoveryStep` | Paso rampa recuperación LEDC | 10–102 | 102 | 102 | 102 | 102 | 102 |
| Recuperación | `recoveryRamp` | Intervalo rampa recuperación ms | 10–100 | 10 | 10 | 10 | 10 | 10 |
| Recuperación | `searchLI` | Arco izq I % | 0–60 | 0 | 0 | 0 | 0 | 0 |
| Recuperación | `searchLD` | Arco izq D % | 0–60 | 40 | 40 | 40 | 40 | 40 |
| Recuperación | `searchRI` | Arco der I % | 0–60 | 35 | 35 | 35 | 35 | 35 |
| Recuperación | `searchRD` | Arco der D % | 0–60 | 0 | 0 | 0 | 0 | 0 |
| Arranque | `boostI` | Impulso I % | 25–60 | 55 | 55 | 55 | 55 | 55 |
| Arranque | `boostD` | Impulso D % | 20–60 | 35 | 35 | 35 | 35 | 35 |
| Arranque | `boostBothI` | Impulso simultáneo I % | 25–60 | 55 | 55 | 55 | 55 | 55 |
| Arranque | `boostBothD` | Impulso simultáneo D % | 20–60 | 55 | 55 | 55 | 55 | 55 |
| Arranque | `boostHold` | Mantenimiento impulso ms | 100–400 | 200 | 200 | 200 | 200 | 200 |
| Arranque | `launchMs` | Límite lanzamiento ms | 100–500 | 400 | 400 | 400 | 400 | 400 |
| Arranque | `boostStep` | Paso impulso LEDC | 10–102 | 102 | 102 | 102 | 102 | 102 |
| Arranque | `boostPeriod` | Intervalo impulso ms | 10–50 | 20 | 20 | 20 | 20 | 20 |
| Arranque | `minI` | Mínimo I % | 25–40 | 25 | 25 | 25 | 25 | 25 |
| Arranque | `minD` | Mínimo D % | 20–40 | 20 | 20 | 20 | 20 | 20 |
| Seguridad | `frontMm` | Distancia frontal mm | 200–1000 | 200 | 200 | 200 | 200 | 200 |
| Seguridad | `sideMm` | Distancia lateral mm | 200–1000 | 200 | 200 | 200 | 200 | 200 |
| Seguridad | `irAge` | Antigüedad IR ms | 20–100 | 100 | 100 | 100 | 100 | 100 |
| Seguridad | `usAge` | Antigüedad ultrasónica ms | 200–350 | 350 | 350 | 350 | 350 | 350 |
| follow | `follow1I` | 100 I % | 25–60 | 25 | 40 | 40 | 30 | 30 |
| follow | `follow1D` | 100 D % | 20–60 | 40 | 60 | 60 | 50 | 50 |
| follow | `follow2I` | 010 I % | 25–60 | 25 | 50 | 50 | 40 | 40 |
| follow | `follow2D` | 010 D % | 20–60 | 25 | 50 | 50 | 40 | 40 |
| follow | `follow3I` | 110 I % | 25–60 | 25 | 45 | 45 | 35 | 35 |
| follow | `follow3D` | 110 D % | 20–60 | 35 | 55 | 55 | 45 | 45 |
| follow | `follow4I` | 001 I % | 25–60 | 35 | 60 | 60 | 50 | 50 |
| follow | `follow4D` | 001 D % | 20–60 | 20 | 40 | 40 | 30 | 30 |
| follow | `follow6I` | 011 I % | 25–60 | 30 | 55 | 55 | 45 | 45 |
| follow | `follow6D` | 011 D % | 20–60 | 20 | 45 | 45 | 35 | 35 |
| cross | `cross1I` | 100 I % | 25–60 | 25 | 40 | 30 | 30 | 25 |
| cross | `cross1D` | 100 D % | 20–60 | 40 | 60 | 50 | 50 | 45 |
| cross | `cross2I` | 010 I % | 25–60 | 25 | 50 | 40 | 40 | 35 |
| cross | `cross2D` | 010 D % | 20–60 | 25 | 50 | 40 | 40 | 35 |
| cross | `cross3I` | 110 I % | 25–60 | 25 | 45 | 35 | 35 | 30 |
| cross | `cross3D` | 110 D % | 20–60 | 35 | 55 | 45 | 45 | 40 |
| cross | `cross4I` | 001 I % | 25–60 | 35 | 60 | 50 | 50 | 45 |
| cross | `cross4D` | 001 D % | 20–60 | 20 | 40 | 30 | 30 | 25 |
| cross | `cross6I` | 011 I % | 25–60 | 30 | 55 | 45 | 45 | 40 |
| cross | `cross6D` | 011 D % | 20–60 | 20 | 45 | 35 | 35 | 30 |
| recover | `recover1I` | 100 I % | 25–60 | 25 | 25 | 25 | 25 | 25 |
| recover | `recover1D` | 100 D % | 20–60 | 40 | 40 | 40 | 40 | 40 |
| recover | `recover2I` | 010 I % | 25–60 | 25 | 25 | 25 | 25 | 25 |
| recover | `recover2D` | 010 D % | 20–60 | 25 | 25 | 25 | 25 | 25 |
| recover | `recover3I` | 110 I % | 25–60 | 25 | 25 | 25 | 25 | 25 |
| recover | `recover3D` | 110 D % | 20–60 | 35 | 35 | 35 | 35 | 35 |
| recover | `recover4I` | 001 I % | 25–60 | 35 | 35 | 35 | 35 | 35 |
| recover | `recover4D` | 001 D % | 20–60 | 20 | 20 | 20 | 20 | 20 |
| recover | `recover6I` | 011 I % | 25–60 | 30 | 30 | 30 | 30 | 30 |
| recover | `recover6D` | 011 D % | 20–60 | 20 | 20 | 20 | 20 | 20 |
| Cruce | `nodeI` | node I % | 25–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `nodeD` | node D % | 20–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `entryI` | entry I % | 25–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `entryD` | entry D % | 20–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `exitI` | exit I % | 25–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `exitD` | exit D % | 20–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `launchI` | launch I % | 25–60 | 25 | 50 | 40 | 40 | 35 |
| Cruce | `launchD` | launch D % | 20–60 | 25 | 50 | 40 | 40 | 35 |
