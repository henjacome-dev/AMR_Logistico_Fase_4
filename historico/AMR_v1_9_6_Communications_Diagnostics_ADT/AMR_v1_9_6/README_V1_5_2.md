# AMR V1.5.2 — Locomotion Dashboard Edition
Base V1.5.1. Rediseño responsive de LOC_PAGE. Flechas preparan y calculan referencias (avance/retroceso ±0.19 m/s, giro ±3 rad/s), nunca envían start. Arranque explícito de 5 s con polaridades verificadas, armado y confirmación. STOP, heartbeat, watchdog, límites, rampas y backend intactos. Los cambios de referencia invalidan el cálculo anterior y desarman. Los PWM aplicados se muestran desde status; RPM son referencias, no mediciones.

Instalación: compilar AMR_v1_5_2.ino con la misma placa y partición; OTA solo si cabe, VM desconectada durante actualización y primer arranque. Ctrl+F5 en /locomocion. Ensayos únicamente con ruedas suspendidas. No hay frenado activo ni parada ultrasónica manual.
