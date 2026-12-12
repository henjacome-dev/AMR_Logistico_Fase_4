# AMR V1.7.2 — Unified Dashboard
Base V1.7.1. Rediseño exclusivamente de presentación: navegación común, mapa y configuración agrupados, fallos visibles, diagnósticos desplegables, panel de sensores priorizado. Conserva todos los IDs de DOM y scripts (salvo identificadores de versión), módulos de control y endpoints de mando. Se añade únicamente GET /ui.css, servido desde PROGMEM; sin dependencias de Internet. La raíz sigue siendo Sensores y /linea y /navegacion muestran el mismo panel de misión.

## Instalación
Mantener V1.7.1 como referencia. Esta versión no está compilada para ESP32. Compilar AMR_v1_7_2.ino con configuración previa, VM desconectada, verificar OTA y las cinco páginas. Verificar primero V1.7.1 si se quiere aislar la validación C08 de la nueva presentación. Ruedas suspendidas antes de ensayos físicos; verificar STOP/watchdog y contador. No navegar entre módulos durante marcha; se conserva la política de parada original.

## Tamaño de recursos web (no tamaño de firmware compilado)
V1.7.1: 109578 bytes de 5 cadenas HTML; V1.7.2: 112446 bytes HTML + 4402 bytes CSS común = 116848 bytes. Diferencia: +7270 bytes. Excluye terminadores y overhead de código/compilación. Esta versión NO pretende reducir flash; para medir tamaño real comparar binarios y capacidad de partición OTA con idéntica configuración de compilación. Los archivos HTML sueltos, README y pruebas no equivalen a recursos duplicados en flash; las cadenas PROGMEM sí se incorporan al sketch. La mejora futura puede minificar y comprimir recursos, previa prueba de servidor, caché, latencia y heap; no recortar seguridad.

## Validación de software
PASS: tests V170, V163, V157 con stubs C++ (nodos, seguimiento, giros y protecciones). PASS: TEST_V172_BROWSER.py con telemetría simulada (ruta, contador, posición, fallo, desconexión, STOP y ancho móvil). PASS: TEST_V172_PAGES.py con CSS inyectado y fetch sin telemetría (5 paneles, ancho 1100 y 390 px, menú, sin excepciones JS). El entorno Chromium bloquea navegación HTTP directa, por eso los tests de navegador usan set_content; no prueban la entrega HTTP real de /ui.css. Comparación estática: todos los IDs originales y scripts conservados, módulos de control idénticos, sketch no visual idéntico salvo versión e incorporación de /ui.css. Falta compilación ESP32, RAM/flash real, OTA y C08. No se alteró la calibración ni el progreso oficial.

Consultar README_V1_7_1.md para comportamiento y limitaciones del estimador y del sistema multinodo.
