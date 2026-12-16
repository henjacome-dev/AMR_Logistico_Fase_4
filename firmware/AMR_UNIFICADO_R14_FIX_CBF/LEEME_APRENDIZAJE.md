# R13 + MLP — Aprendizaje

Instalar como R13 + MLP: conservar la base funcional, copiar Credenciales.h local, usar las mismas bibliotecas/placa/particiones, compilar y cargar con la potencia de motores desconectada. Abrir 192.168.4.1 conectado al Wi-Fi del robot, pulsar Aprendizaje y Leer y clasificar. Si el navegador conserva la interfaz anterior, recargar sin caché.

La pestaña consulta /api/mlp únicamente al pulsar el botón, sin polling adicional ni órdenes de movimiento. No cambia ACI-AR, pesos de la MLP, sensores, supervisor ni controladores. Los tres Engine.cpp son idénticos al ZIP R13+MLP. El resultado es puntual, no una confirmación de destino ni entrenamiento en ESP32. Las guardas del endpoint se conservan; si responde HTTP 409, no se anulan. Las probabilidades no son exactitud experimental. La memoria de firmware y heap corresponden al sistema completo.

Los cuatro archivos originales modificados son las fuentes index.html, dashboard.js y sus recursos GZIP DashboardAssets.cpp/.h. Los manifiestos y notas previos son históricos; consultar AUDITORIA_APRENDIZAJE.json para esta versión. Pruebas de navegador con transporte simulado, no ensayos físicos. Pendiente compilación Arduino-ESP32, carga, prueba física y regresión en pista.
