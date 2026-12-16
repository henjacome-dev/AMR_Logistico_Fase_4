# R14 — consultar primero [LEEME_R14.md](LEEME_R14.md)

El texto siguiente es el antecedente histórico de R13. Para instalar R14 y usar el cuarto modo, seguir la guía R14.

# AMR R13 — Dashboard nativo ESP32

Un único sketch y los tres modelos de R12. No requiere Python, computadora ni un servidor externo para operar. La interfaz y A* se alojan en Flash del ESP32 y el supervisor de órdenes se ejecuta en el navegador del dispositivo conectado a su AP. El motor y watchdog permanecen en el firmware. El cambio de modelo desde la interfaz reinicia el ESP32, no requiere reflashear. No arrancará automáticamente tras el reinicio.

## Instalación desde R12
1. Descomprime el ZIP y copia localmente `firmware/AMR_Unificado/Credenciales.h` de R12 a la misma ruta de R13. No publiques este archivo.
2. Abre `firmware/AMR_Unificado/AMR_Unificado.ino`. Conserva la misma placa, core, bibliotecas y esquema de particiones que permitieron compilar R12.
3. Con motores desenergizados, compila y, si no hay errores, carga por USB. Confirma arranque en el monitor serie a 115200. R13 no se ha compilado en ESP32 en el entorno de desarrollo; verifica flash/DRAM y heap real. Recursos web nuevos compartidos: 56251 bytes gzip en Flash; la RAM estática no contiene una copia del HTML por modelo.
4. Conecta el celular al Wi-Fi del AMR (acepta permanecer conectado aunque indique que no hay Internet) y abre **http://192.168.4.1/**. También sirven `/mision` y `/navegacion`. Si el navegador conserva la página anterior, recarga o abre una pestaña privada. El encabezado debe indicar R13. No ejecutes bridge.py.
5. Verifica sensores y selección de modelos con motores desenergizados. Cuando cambies de modelo, espera que se confirme la identidad después del reinicio. Valida STOP y corte físico antes de movimiento. Mantén abierta y visible la pestaña durante la misión: ocultarla, bloquear el teléfono o cerrar la conexión cancela el movimiento (watchdog independiente en el firmware). No se garantiza continuidad cuando el navegador está suspendido.

## Alcance
- Se conserva R12 en los tres controladores, política IR, CBF, ADC de diagnóstico en reposo, asignación dinámica de buffers y motores. Solo cambia el alojamiento, número de revisión y supervisor web. A* usa la misma implementación del Dashboard, con orientación y exclusión de giro directo de 180°. Astra replanifica después de certificar checkpoint y registro de recuperación; no reinicia si no hay ruta. RC1 no se habilita para replanificación automática. El navegador registra los paquetes ultrasónicos recibidos y eventos paginados de cada tramo; no garantiza persistencia si se cierra la página antes de exportar. El JSON completo de la última misión se exporta desde la interfaz; no se inventan mediciones.
- Calibración de motores y recolección conservan los paneles nativos (mismo origen), disponibles mediante Conectar panel físico.
- Los límites de los contratos históricos de R12 siguen vigentes; no se modificó la lógica motriz ni se acreditó frenado físico. No usar los ensayos en zonas transitadas. Mantener corte de potencia independiente accesible.
- Validación en escritorio: `node pruebas/test_native.js` (HTTP/WS simulados), `python dashboard/test_mobile_r13.py` (Chromium y HTTP simulado). No equivalen a compilación ESP32, prueba de celular real ni validación física.
