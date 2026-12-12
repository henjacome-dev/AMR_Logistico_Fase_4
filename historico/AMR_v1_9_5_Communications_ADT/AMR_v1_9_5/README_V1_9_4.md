# AMR V1.9.4 — ADT / estabilidad de interfaz

## Instalación
Base: V1.9.3 IR Only Track Test. Abrir AMR_v1_9_4.ino en carpeta AMR_v1_9_4. Mantener configuración de placa, librerías, partición, pines, Wi-Fi, OTA, 20 kHz y NVS existentes. No borrar flash/NVS. No se incluye binario compilado. Exportar registros y perfiles antes de actualizar; recargar página sin caché después. Los HTML ya están empaquetados en WebAssets.h.

## ADT experimental
En /mision seleccionar maniobra ADT. Por defecto MEDIUM (P03), centrado exterior 525 ms, interior 742 ms, giro izquierdo 600 ms, derecho 610 ms, I/D 50/50%, pausa 500 ms, impulso de aproximación 55/55% 100 ms, readquisición 1500 ms. Estos son valores iniciales editables por misión, no un nuevo perfil NVS. 525/742 y 600/610 fueron validados visualmente por el operador bajo el hardware actual, 3/3 cada uno. Los otros modos conservan su lógica y valores anteriores. ADT no incluye 180°, giro por pulsos, frecuencia baja ni desaceleración. En nodo sin extensión, se requiere el centrado estático habitual si hay giro inicial.

El giro principal es diferencial temporizado. Tras la pausa se requiere patrón de seguimiento fresco y estable (010, 110, 100, 011, 001), más evidencia de abandono de línea original durante el giro. El ensayo de un giro termina detenido en ese patrón; el ángulo y el eje deben comprobarse físicamente. En misión completa se aplican consignas forward de la matriz cross del perfil, con rampa continua y sin boost simétrico 55/55 al salir. Se requiere 010 estable mientras se recupera la salida, con un mínimo de 150 ms desde la orden de movimiento. No se cuenta un nuevo nodo durante ACQUIRE. Tras confirmación se entra a FOLLOW con el conteo original y el rearme contextual. Si 000, 101 o 111 aparecen en ACQUIRE, o el presupuesto temporal se agota, se detiene; no hay búsqueda ciega ni pulsos. Las consignas PWM no prueban desplazamiento físico. Sin encoders, el movimiento y la alineación deben observarse.

### Primera prueba: ADT.04.1
1. Con motores detenidos, pista cerrada libre, corte VM accesible, seleccionar /mision > maniobra ADT > ruta «ADT: ensayo aislado de salida IR (sin mapa real)». No usar nodo real, colocar en tramo recto con espacio antes de siguiente cruce. El campo origen es solo etiqueta de registro. El modo selecciona posición en nodo para el protocolo, pero la condición física es el patrón declarado, NO 111.
2. Seleccionar patrón 010. Confirmar estado fresco y la posición. Política STRICT por defecto. SOLO IR únicamente en pista cerrada sin personas ni animales, supervisión física y confirmación explícita. No se admite OPEN SPACE en el ensayo aislado.
3. Iniciar una vez. Debe avanzar brevemente, estabilizar 010 y detenerse. Resultado adt_exit_done, sin conteo de nodos. Exportar JSON. Verificar ambos motores, distancia, ausencia de desvío; abortar inmediatamente si alguna rueda queda inmóvil, el robot se desvía o se aproxima a obstáculos.
4. Repetir 3 veces si satisfactorio. Después probar 110, 100, 011 y 001 individualmente. No iniciar misión completa hasta caracterizar la recuperación. Matriz cross editable en /linea (Profile Studio); no se cambió la matriz existente ni se modificó NVS.

### Eventos nuevos
90 patrón inicial estable, 91 inicio de recuperación, 92 cambio de patrón, 93 010 estable durante salida, 131 adt_exit_done. Campos JSON settings.adtMode (0 legado, 1 ADT, 2 ensayo aislado), adtExteriorCenter, adtStartPattern (bits internos I=1,C=2,D=4).

## Estabilidad UI
MOTORES y CALIBRACION ya no alternan los bloqueos de edición al renderizar la respuesta de una consulta en vuelo. LOCOMOCION y LINEA separan edición de consignas de autorización para mover/guardar. MISION mantiene edición local en desconexión, reduce sondeo idle y evita reemplazar mapa idéntico; botones de movimiento siguen sujetos a estado vigente, perfil, conexión, confirmaciones y lease. PANEL conserva selecciones manuales frente a actualizaciones de telemetría. LINEA distingue vigencia IR de vigencia frontal y muestra edades; reintenta carga de perfil fallida con backoff. No se falsea frescura; un ultrasonido inválido sigue bloqueando el modo estricto. No se garantiza que una avería real de sensor o del enlace quede resuelta.

## Validación
Pruebas host y browser con datos simulados, no compilación ESP32, carga OTA ni prueba física. Ver tests/RESULTS_V194.txt. Conservados STOP, watchdog de 500 ms de navegación, límites PWM y validación de armado. No abrir otras pestañas de control mientras se mueve. Versiones anteriores quedan disponibles como respaldo.
