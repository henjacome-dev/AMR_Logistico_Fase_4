# V1.8.0 — Multi-Segment Mission Executor (candidato para validación física)

Base exacta: AMR V1.7.9 Advanced Navigation Profile Studio. Abrir `AMR_v1_8_0.ino` en carpeta `AMR_v1_8_0`, compilar para el mismo ESP32 clásico y la misma configuración de placa/particiones/librerías que V1.7.9. No contiene binario compilado. No instalar sin compilar y revisar el consumo de flash/RAM. Conservar V1.7.9 para rollback.

## Uso

- Entrar a `http://192.168.4.1/navegacion` y abrir el enlace **Misión multisegmento (V1.8.0)**, o ir directamente a `/mision`.
- Profile Studio y navegación rectilínea histórica se mantienen en `/navegacion`. Elegir perfil por P01–P05; los valores internos de base/mode del protocolo anterior siguen funcionando como identificadores de compatibilidad, no representan el PWM real de los perfiles nuevos.
- Fábrica: CONTROL 25 % (90 mm/s, 5000 ms, referencia histórica), LOW 30 % (123 mm/s, 3667 ms), MEDIUM 35 % (150 mm/s, 3000 ms), HIGH 40 % (193 mm/s, 2333 ms). Los cuatro son los JSON consolidados anteriores, con control 10 ms, confirmación 2 muestras, 101 120/120 ms, recuperación 25 %, límite por segmento 15000 ms, duración global 0. P05 reserva conserva el antiguo experimental 40. Archivos en `perfiles_fabrica/`.
- NVS nuevo `navprofiles180`. No borra ni migra `navprofiles` de V1.7.9: previene una correspondencia errónea de nombres y ajustes anteriores. Exportar ajustes previos antes del cambio; importar manualmente si se necesitan. El formato de 90 parámetros y schema 17901 se conserva. En cada misión se copia el perfil y el plan; no se modifican mientras se mueve.
- Seleccionar origen, destino, orientación física N/E/S/O y perfil. Horizontal primero o vertical primero: ruta Manhattan determinista; personalizada: seleccionar nodos adyacentes (hasta 25 puntos, 24 segmentos, permite repetir nodos). El navegador genera el plan, el ESP32 verifica adyacencia y lo ejecuta íntegramente. No A*, Mamdani ni replanteamiento. Al detectar obstáculo se detiene.
- En esta primera versión de misión el robot debe estar sobre el nodo de origen con patrón 111 y orientación declarada. No iniciar desde 010. Requiere IR y ultrasonidos válidos, frontal y laterales libres según el perfil. El panel conserva supervisión WS, nunca auto-reanuda tras desconexión.

## Maniobras y centrado

Giros físicos en coordenadas I/D: 90° I −50/+50, 600 ms; 90° D +50/−50, 600 ms; 180° I −50/+50, 1080 ms; 180° D +50/−50, 1030 ms. Se conserva la estrategia de arranque individual y rampa manual de giro. Los parámetros de giro y centrado son editables por misión en el nuevo panel, no persistentes en NVS. Para 180° elegir el sentido de giro en el panel.

**Centrado de fábrica 0 ms = no calibrado.** Bloquea rutas que requieren giros. No es una orden de girar directamente al leer 111. Usar modo **Ensayo de centrado aislado**, con patrón 111 sobre el origen y mismo posicionamiento de la barra que al detectar un nodo. Medir distancia del punto medio del eje motriz al centro del nodo; 25/25 % con rampa rápida y sin impulso de arranque, pausa desenergizada 100 ms. Estimar tiempo inicial a partir de distancia/velocidad de centrado (90 mm/s solo referencia previa) y ajustar con pruebas pequeñas supervisadas. El ensayo no cuenta nodos y termina inmóvil. Si el PWM no vence la fricción o si se pierde línea, interrumpir, ajustar y repetir. Confirmar eje centrado antes de probar un giro. El centrado debe verificarse tanto desde origen como tras aproximación, incluyendo inercia de parada y carga real.

En un giro intermedio el nodo se cuenta una vez, se desenergiza, espera, centra, vuelve a desenergizar, gira durante el tiempo configurado, desenergiza, espera y readquiere. No se cuentan patrones 111 ni 101 durante giro. Se exige 010 continuo (100 ms y >=3 muestras nuevas por defecto) antes de reanudar. El tiempo máximo de readquisición es 1000 ms. Opcional: corrección postgiro de una sola ráfaga hasta 350 ms, desactivada de fábrica; solo si ya se observa un patrón válido de seguimiento descentrado. Usa matriz de recuperación 25 %; se deshabilita al aparecer 010, luego exige confirmación estacionaria. No busca a ciegas sobre 000, 101, 111. Si no consigue 010, para. El recuento y presupuesto de recuperaciones se mantienen a lo largo de la ruta.

El seguidor de línea conserva su recuperación contextual en tramos. Si pierde la línea y la recupera, la misión queda marcada como incierta; al próximo nodo se detiene en vez de girar hacia una rama que no se puede confirmar. Una readquisición 010 no confirma identidad de rama ni orientación absoluta: el mapa es estimado, no odometría. Sin IMU/encoders y sin identificación de cada nodo, la verificación física es indispensable.

## Protecciones

El mismo worker y mutex de MotorBench controla todas las fases; no hay arranques separados por segmento ni instrucciones PWM del navegador. Conserva watchdog 500 ms, STOP, parada OTA, límite PWM, verificación sensorial, interbloqueo, timeout por segmento, límite global si se configura (en rutas expirar NO equivale a éxito). Durante centrado/giro/readquisición se comprueba frontal y ambos laterales. STBY bajo = rueda libre, no freno activo. No permitir pruebas sin corte de VM accesible. No bajar umbral frontal para forzar un giro. Verificar STOP, watchdog, dirección de giro y sensores con ruedas suspendidas antes de pista. La prueba de host no certifica seguridad.

## Registro

Mapa por último nodo contado y orientación estimada; nodos, giros confirmados, recuperaciones, fase, tiempos y PWM. Exportar la última misión JSON antes de arrancar otra prueba o reiniciar. El registro de eventos de ruta es RAM, capacidad 192 (indicador de truncamiento; evento final conservado). Cada fila `[ms,codigo,nodo,orientacion,patron_bits]`. Nodos 0=A1 ... 15=D4; orientación 0=N,1=E,2=S,3=O; patrón bit0=I bit1=C bit2=D. Código 0 inicio; 1 seguimiento; 2 pausa antes de centrar; 3 centrando; 4 pausa antes de girar; 5 girando; 6 pausa después; 7 readquisición; 30 nodo; 40 giro confirmado por línea; 41 corrección postgiro; 42 corrección detenida; 50+fase de NodeTracker (ver NodeTracker.h); 100+resultado MotorBench (ver MotorBench.h). JSON contiene plan, settings, slot/revisión. Exportar también las últimas 8 calibraciones con los 90 parámetros del perfil mediante Profile Studio. Las trazas PWM detalladas anteriores se conservan bajo demanda; exportar y liberar antes de otro arranque.

## Validación pendiente y próxima prueba

1. Compilar, cargar OTA, registrar flash y RAM. Abrir panel y comprobar perfiles.
2. Ruedas suspendidas: STOP, watchdog, polaridad y salida segura durante maniobras.
3. MN.01 centrado aislado, mínimo tres repeticiones. Medir error longitudinal del centro de eje. No seleccionar rutas con giro hasta establecer un valor.
4. LOW 30 %: D2→C2→C1 (N inicial), luego D2→C2→C3, luego D2→C2→D2. Tres repeticiones por ruta. Verificar físicamente rama y nodo final.
5. Rutas de varios giros y más de tres nodos, recuperación y pruebas de fallo supervisadas. No aprobar C08/C09 solo por las pruebas de host.

## Pruebas reproducibles

`python tests/run_v180.py` (g++, Python, Playwright y Chromium). Las pruebas de V1.7.9 relativas a fábrica, NVS, nombres y tiempos se adaptaron explícitamente a la nueva configuración, sin cambiar las verificaciones de protección. Se mantienen pruebas históricas. Los resultados de host no son compilación completa con SDK ESP32: stubs de hardware, NVS simulada y extracción de manejadores reales de .ino, navegador con WS/fetch simulados. No se midió heap, stack, frecuencia real, latencia o movimiento físico.
