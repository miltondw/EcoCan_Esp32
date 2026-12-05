# EcoCan Fase 2 - Firmware modular

El archivo `EcoCan_Fase2_Modular.ino` permanece en la raiz para abrir el proyecto
como sketch en Arduino IDE. El codigo fuente adicional esta dentro de `src/`,
agrupado por responsabilidad:

- `src/config/`: pines y parametros del dispositivo.
- `src/core/`: estado compartido.
- `src/storage/`: persistencia en Preferences.
- `src/sensors/`: sensores infrarrojo y ultrasonicos.
- `src/actuators/`: control del servo.
- `src/network/`: Wi-Fi y API HTTP.
- `src/console/`: comandos del monitor serial.

Abre la carpeta del proyecto o el archivo `.ino` en Arduino IDE; la carpeta
`src/` se compila junto con el sketch.

Antes de usar la API HTTP, configura `EcoConfig::API_KEY` en
`src/config/Config.h` con una clave privada de al menos 16 caracteres y usa
el mismo valor para `ECOCAN_DEVICE_KEY` en el `.env.local` de la aplicacion.
La clave del firmware se deja vacia en el repositorio para que la API rechace
las solicitudes hasta configurarla. No confirmes ni publiques claves reales.
