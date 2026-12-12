# AMR V1.4.5 — micro-ROS Integration Edition (candidata)

Basada en el ZIP original de V1.4.4. Mantiene las rutinas originales y el pinout; revisar que el cableado actual corresponda al original antes de alimentar motores. No modifica calibracion, ACI, CBF, EOE, AP, OTA ni banco de motores. No implementa control de movimiento desde ROS. Consulte README_V1_4_4.md para las precauciones electricas y de montaje.

## Compilacion y seguridad
- Extraer el ZIP completo. Abrir AMR_v1_4_5/AMR_v1_4_5.ino en Arduino IDE 2.3.6. Mantener ESP32 Dev Module, core 3.3.11, particion y bibliotecas anteriores. Requiere micro_ros_arduino Humble ya instalado y WebSockets de Links2004.
- Verificar con Ctrl+R primero. No hay compilacion completa en el entorno de generacion; ni binario ni validacion real. La prueba anterior del usuario solo acredita compilacion de un sketch micro-ROS aislado.
- Si el binario no cabe en la particion OTA actual, no cambiar la particion ni cargar a ciegas. Revisar antes el mapa de flash y la ruta de recuperacion USB.
- Para la carga posterior mantener VM del TB6612FNG desconectado, ruedas suspendidas, sin doble alimentacion USB/VIN. Conservar el ZIP V1.4.4 como respaldo. Confirmar que las credenciales originales y pinout corresponden a la placa real.

## Comunicacion
- ESP32 conserva AP 192.168.4.1. IP de destino 192.168.4.2 (Windows), UDP 8888; puerto local UDP 8890. Si DHCP cambia la IP del PC, modificar AGENT_IP en MicroROS_AP.h antes de compilar. No llama WiFi.begin ni cambia modo de WiFi.
- Puente Windows previamente probado en 192.168.4.2:8888 hacia WSL 172.31.201.154:8888; comprobar IP actual al reiniciar. El puente debe autorizar solo al ESP32. No desactivar firewall.
- Agent: ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888 -v6
- Una tarea de baja prioridad en core 0 gestiona micro-ROS, con reintento de conexion. Sin acceso a actuadores. OTA activa suspende publicacion. Sensores originales permanecen en core 1.
- Nodo /amr_001; topics /rango_frontal, /rango_izq, /rango_der; sensor_msgs/msg/Range, QoS fiable, aproximadamente 5.13 Hz por sensor (nueva lectura cada ~195 ms). Valores mediana del firmware, convertidos de mm a m. La mediana usa hasta 5 muestras validas; tras timeout se reinicia el historial. No se aplican CBF/normalizacion al mensaje publicado; siguen disponibles en el panel. Valores invalidos o caducados: NaN, no 0 ni distancia libre. Sin duplicar lecturas. FOV nominal 15 grados (no medido), rango nominal 0.02-4 m (calibracion anterior 0.10-1.00 m). Marca temporal estimada a partir de la sincronizacion con el Agent; cero cuando no esta sincronizado.
- No usar estas distancias para autorizar marcha sin supervisor de seguridad. Esta version es de telemetria, no de navegacion.

## Validacion pendiente
1. Compilar sin cargar. Registrar flash y RAM.
2. Cargar con motores sin potencia. Comprobar dashboard, OTA y arranque.
3. Comprobar que Agent registra sesion y tres publicadores. ros2 topic list -t
4. ros2 topic echo /rango_frontal --once; repetir izq y der. Medir con regla y comparar mediana del dashboard. ros2 topic hz /rango_frontal (repetir lateralmente).
5. Comprobar lecturas invalidas y reconexion al reiniciar Agent/puente. Medir latencia y heap; validar que no empeoran las tareas originales.

Cambio de codigo: consultar CAMBIOS_V145.diff y MicroROS_AP.h. A03-A05 pendientes de prueba real.
