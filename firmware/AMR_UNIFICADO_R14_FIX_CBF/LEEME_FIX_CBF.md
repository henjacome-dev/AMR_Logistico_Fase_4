# R14 — FIX CBF

Base: AMR_UNIFICADO_R14 (1).zip. Conserva el modo factorial y todos los controladores de marcha.

El endpoint /datos no incluye ecoUS; sus valores filteredUS inválidos se codifican como -1. El botón Usar frontal de telemetría acepta el campo ecoUS ausente, pero si está presente exige VALID. Conserva límites de edad, distancia, modo CBF Standard y reposo. No efectúa inferencia ni actuación al copiar; Evaluar Mamdani llama al banco separado.

Pruebas de escritorio: navegador móvil con transporte simulado, 16,1 cm -> 161 mm, rechazo de lecturas inválidas/obsoletas, MLP y benchmark difuso, modo factorial, 19 escenarios de supervisor. Los seis recursos gzip coinciden con los fuentes. No se compiló para ESP32 ni se realizó una prueba física.

Extraer en una carpeta nueva; copiar Credenciales.h privado; abrir firmware/AMR_Unificado/AMR_Unificado.ino con la configuración previa. Cargar con potencia de motores desconectada. Recargar dashboard con Ctrl+F5. En Lógica Difusa pulsar Usar frontal de telemetría y luego Evaluar Mamdani.
