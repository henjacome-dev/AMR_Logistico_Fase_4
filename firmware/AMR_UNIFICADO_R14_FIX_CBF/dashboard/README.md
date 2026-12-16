# Dashboard AMR R6 — TCRT5000 original

Vista frontal, tarjetas por canal, historial ADC y digital restaurados desde PANEL.html de V1.9.6. GPIO39 se visualiza solo si se recibe su ADC. Importación local, sin comandos ADC ni conexión física; cada instantánea añade una muestra, escala radar no añade muestras. Vista superior original trasladada al indicador IR de misión, estimación cualitativa por patrón. No cambia A*, simulación ni locomoción.

# Dashboard AMR R5 — indicadores siempre visibles

Los tres indicadores bajo el mapa permanecen visibles y apagados durante planificación, simulación A* y después de finalizar o cancelar reproducción. Ejecutar misión los activa con los datos disponibles del registro. El JSON de referencia 1553982118 no tiene serie temporal ultrasónica; solo contiene la instantánea al fallo, que se conserva en el resumen final. No se inventan distancias ni se cambia el funcionamiento físico de los sensores. Prototipo local sin conexión ESP32.

# Dashboard AMR R4 — simulación por nodos

Sustituye los bloqueos por segmentos de R3. Tras crear una ruta, pulsa Bloquear nodos y toca un nodo para marcarlo con X o quitarlo. El origen no se bloquea porque está ocupado por el robot; el destino sí puede bloquearse para probar una parada sin alternativa. Se conserva la ruta inicial y A* excluye los nodos conforme se descubren, sin entrar en ellos. Conserva la orientación y la restricción de no invertir 180°. No hay órdenes físicas. La distribución y reproducción de R3 se conservan.

Ejecutar `python test_dashboard.py` con Playwright y Chromium para verificar.

## Historial de versiones (no describe la interfaz actual)

# Dashboard AMR R2 — simulación por segmentos

Abrir `index.html` o el HTML autónomo entregado. Primero crear ruta A* o personalizada. En Simulación, activar Bloquear intersecciones y pulsar cualquier segmento (24 aristas bidireccionales); otra pulsación elimina la X. Simular conserva la ruta original y el robot avanza un nodo por paso. Los bloqueos solo se incorporan al conocimiento de A* al intentar cruzarlos. A* parte del último nodo confirmado, conserva orientación y evita giros de 180°. Si no hay alternativa, se detiene y marca ese nodo. STOP cancela también el temporizador de replanificación. Nueva ruta / Borrar ruta limpia bloqueos y simulación. La simulación A* es independiente del modelo físico elegido. No representa dinámica, sensores, distancias ni marcha atrás física. Ejecutar misión permanece deshabilitado hasta integrar el firmware.

Verificación: `python test_dashboard.py` (Playwright/Chromium). Se comprobaron 24 segmentos, creación/eliminación de bloqueos, replanificación exitosa, ausencia de ruta, parada manual, ruta personalizada, reproducción, Profile Studio y radar.

## Antecedentes de R1

# AMR — Dashboard R0

**Prototipo ejecutable local, sin conexión a motores. No es firmware ESP32.** Abrir `index.html` tras extraer todos los archivos. El archivo `Dashboard_AMR_R0.html` es la edición autocontenida. No requiere instalar dependencias para usarlo. Los únicos datos reproducidos son un registro real V1; el botón de detección simulada y la replanificación de demostración están identificados como tales. El botón físico de ejecución no está conectado.

## Entregado
- Mapa táctil 4×4, origen/destino, A* con estado de orientación, recorrido personalizado adyacente sin inversión de 180°, orientación inicial derivada del primer tramo, animación de planificación y de replanificación de demostración.
- Umbrales visuales de misión: posible objeto <=20 cm, obstáculo <=12 cm; no constituyen una distancia física de frenado validada.
- Configuración local por modelo; referencias de V1 y Astra; V1.10 independiente sin valores inventados. Los valores de Astra son parcialmente de referencia y deben cotejarse contra la instalación exacta; no se presentan como un perfil íntegro validado.
- Reproducción acelerada de JSON V1, mapa, nodo, orientación, PWM, patrones y estados; exportación de registro completo. Distancia US solo si consta en fallo; no se interpola. Los códigos de estado son una selección de eventos V1.
- Studio: matrices de seguimiento de fábrica V1 LOW/MEDIUM/HIGH recuperadas del ZIP; edición local y orientaciones de ajuste. No son configuraciones NVS verificadas del robot.
- Radar de instantáneas `/datos`: distancias CBF, brutas, normalizadas, antigüedad, escala 25–200 cm. No hay conexión activa; la clasificación 25–70 cm es propuesta según soporte de la membresía Medium de Astra, a ratificar con el criterio para solapes y alpha. TCS se presenta como datos importados, no se ha integrado todavía el panel existente.
- Pestañas Telemetría, Motores y Recolección: arquitectura y entradas de datos importadas; las acciones reales están pendientes.

## Decisiones y pendientes de integración
1. Congelar los archivos de cada motor y perfiles NVS. V1: `AMR_V1_LINE.zip`. Astra: `Astra_RC25_BASE_EXITOSA(2).zip` (reconstrucción, no binario físico). V1.10 independiente: falta fuente exacta. `AMR_V1_10_0_RC1.zip` es generador con hashes y supervisor, no prueba de instalación exitosa. No tratarlo como la tercera referencia validada. No copiar código DUAL/LATERAL/RC37 por conveniencia.
2. Dashboard web común, un solo propietario de órdenes. Contrato propuesto `mission.plan`, `mission.start`, `mission.stop`, `mission.status`, `mission.export`, `profile.get`, `profile.save`, `profile.reset`. No son endpoints existentes. A* es común a la planificación; solo modelos con recuperación/replanificación pueden solicitar nuevo plan. La orientación inicial es una instrucción física, no una medición. Inicio 111: V1 debe comprobar factibilidad de arrancar detenido en nodo y del primer tramo; ensayos previos aquí usados de V1 partieron del exterior. No trasladar parámetros sin verificar geometría.
3. Adaptadores reales: V1 y Astra exponen `/api/nav/profile`, `/api/route/stage`, `/api/motor/start`, `/api/motor/stop`, `/api/motor/status`, `/api/route/log`, `/api/comms/log`, y WebSocket de heartbeat. Recuperar protocolo existente (token, owner, guard, checksum, secuencia). Astra actualmente hace A* y coordinación de replanificación con supervisor Python; migrar su orquestación al Dashboard requiere equivalencia de estados, no solo sustituir HTML. El navegador no debe enviar órdenes concurrentes con el supervisor. No ejecutar movimiento durante animaciones de replan; reanudar solo desde checkpoint validado.
4. Política IR: no selector en interfaz de misión. No introducir un requisito universal de eco para modelos que no usan US. En V1, IR solo no proporciona protección ultrasónica; ensayos exclusivamente en pista cerrada, despejada, supervisada, con corte físico. En modelos que usan Mamdani y detección de obstáculos, separar dato desconocido de distancia libre; no convertir falta de eco o fallo en distancia válida ficticia. Conservar STOP, watchdog, límites físicos y lógica segura de confirmación/retorno. Mostrar «Sin eco» en UI, conservar la causa y edad real en JSON. No se ha cambiado ninguna política de firmware en R0.
5. Todos los parámetros propios visibles solo para su modelo; entrada editable sin rangos UI arbitrarios. Validar representabilidad y límites eléctricos/temporales necesarios antes de aplicar. Restablecer defaults por modelo y velocidad; mantenerlos separados en NVS. No prometer que toda combinación sea operable.
6. Sensores: conservar TCS34725 y diagnóstico TCRT5000 existentes de PANEL.html; incorporar sus widgets a la pestaña Sensores. `/datos` ofrece filteredUS/rawUS/normUS/edadUS, li/lc/ld, ir_diag y color. CBF estándar original: DEFAULT_CBF=1 (3,2358% en UI). Energía DEFAULT_PROFILE=1. GPIO39 es ADC1_CH3 del ESP32 clásico; V1 ya tiene IR={39,33,32}, pero IR_ADC_INDEX[2]={2,1} y las estructuras/serialización/gráficas están dimensionadas a dos canales. Ampliar de forma consistente y probar en diagnóstico, no tocar lectura digital crítica. Medir tensión solo si señal <= rango admisible del ESP32; DO de comparador no representa reflectancia analógica. Marcar actividad observada tras cambio, no certificación de exactitud. Mantener bruto/edad real.
7. Telemetría: conservar `/api/runtime`, `/api/http/diag`, `/api/boot`, `/api/ros`, `/api/telemetry` y datos de OTA. Planificar lectura no bloqueante compatible con heartbeat; en V1 se limitan observadores durante misión. Fusionar UI original MOTORES y LOCOMOCION sobre `/api/loc/*` y `/api/motor/*`; renombrar CALIBRACION sin cambiar flujo `/api/cal/*`. No borrar funciones que requiere el backend; ocultar navegación redundante. Empaquetar con `tools/pack_web.py` tras integración.
8. Aceptación: pruebas unitarias de motores idénticas a V1, test de rutas/replanificación, telemetría y latencias, compilación ESP32, prueba sin motores, pista controlada a baja velocidad. No asumir que un umbral de 12 cm asegura parada física. No modificar ni flashear la base hasta superar regresión.

## Pruebas de R0
- Node: 4352 casos A* origen/destino sin bloqueo y con un nodo bloqueado, validación de adyacencia y caso sin salida; JS syntax check.
- Chromium mediante Playwright (contenido inyectado porque file:// está bloqueado en este entorno): selección táctil, ruta manual, A*, modelos, alertas 20/12 cm, replan demostración, carga/reproducción/STOP, Studio, radar. `test_dashboard.py` reproduce las pruebas si Chromium/Playwright están instalados.
- No se ha compilado para ESP32. Sin pruebas físicas, OTA, micro-ROS ni comando real de misión.


## R1 — Edición de rutas
- A*: Nueva ruta limpia origen y destino; el primer clic selecciona origen, el segundo destino.
- Personalizada: Borrar ruta limpia toda la selección; tocar un nodo anterior recorta la ruta hasta él. No se dibujan rutas personalizadas con animación A*.
- Se eliminaron Deshacer y Cambiar origen. Cambiar de modo inicia una selección nueva.
- Como decisión de interacción, tocar un nodo ya incluido vuelve a él y no permite añadir un ciclo que repita ese nodo.

## R3 — Estado de misión debajo del mapa
- Estado del robot, IR frontal y radar forman una franja justo debajo de la planificación; permanecen ocultos al planificar, cargar un registro o simular A*.
- Ejecutar misión y STOP están juntos, debajo de Simular. Para probar la interfaz sin hardware, cargar un registro V1 y pulsar Ejecutar misión: reproduce el registro, no envía órdenes físicas. La ejecución de una ruta nueva permanece deshabilitada hasta integrar el firmware.
- Durante la reproducción, se oculta calibración, se actualizan los indicadores con los eventos registrados y se deshabilitan los controles de edición. STOP o fin de registro ocultan la franja y restauran calibración. STOP también cancela la simulación A*.
- El radar no inventa distancias: el registro incluido no tiene serie ultrasónica completa. Se distingue ausencia de datos de una lectura final sin eco.
- Prueba Chromium: regresión R2, visibilidad de la franja, botones adyacentes, reproducción y STOP aprobados.

## R7 — TCS34725
- Recuperado panel SVG, clase ACI, RGBC bruto/compensado/normalizado, barras RGB, régimen, índice, candidato, saturación y modo, historial de 60 s y CSV desde PANEL.html original de V1.
- Se marca operativo tras un cambio RGBC entre dos instantáneas válidas; no certifica calibración. Solo se representa clasificación recibida del firmware. Historial local de importaciones, no muestreo continuo. La captura física RGBC sigue pendiente.
- Sin cambios en planner.js, datos de misión ni motores.

## R8 — Telemetría, calibración de motores y recolección de datos
- Se reemplazan los marcadores de posición R7 por los paneles de V1.9.6. Diagnóstico/OTA, cold boot, eficiencia y micro-ROS se muestran desde los campos reales de una instantánea `/datos` importada. Sin datos, se muestran guiones, no valores simulados.
- Banco individual y locomoción reunidos en una pestaña con dos vistas internas. Se preservan sus controles, gráficas y scripts en vistas aisladas sin transporte de red. Recolección de datos conserva selección, referencia, protocolo, captura, progreso, CSV y liberación de RAM de la interfaz original. Los botones de acción física están inactivos hasta integrar un transporte real.
- Los originales sin modificar están en `originales_v1/`; no cargar este prototipo en el ESP32. Las vistas son de previsualización, no ejecutan ensayos físicos. No se cambió el planificador ni los modelos de movimiento.
- `test_panels.py`: PASS en Chromium, incluyendo importación de datos de diagnóstico, selección de controles, desconexión y ausencia de solicitudes HTTP o excepciones JavaScript.
