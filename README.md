# EcoCan

### Prototipo IoT para incentivar la recolección de envases y dosificar alimento

EcoCan es un prototipo educativo basado en ESP32. Detecta el paso de objetos, acumula detecciones para iniciar ciclos de dosificación y estima por distancia los niveles de dos depósitos. Su firmware modular ofrece una API HTTP para integrarse con un panel web.

<p align="center">
  <img src="docs/images/prototipo-estructura-aluminio.webp" alt="Prototipo EcoCan con estructura de aluminio" width="820">
</p>

La propuesta acerca la automatización y la programación embebida a problemas cotidianos de reciclaje y alimentación canina. Su objetivo social y ambiental es promover la recolección de envases y generar una experiencia educativa más participativa, sin presentar al prototipo como un sistema certificado de clasificación o medición.

**Tecnologías:** ESP32, Arduino/C++, sensores infrarrojo y ultrasónicos, servomotor, biblioteca ESP32Servo, API HTTP sobre Wi-Fi y almacenamiento local NVS (`Preferences`). El panel web complementario se desarrolla con Next.js y se integra mediante una API local.

- **Panel web:** [EcoCanWeb](https://github.com/miltondw/EcoCanWeb)
- **Galería fotográfica:** [Evidencias del prototipo](docs/EVIDENCIAS.md)

Este repositorio contiene el firmware de la **Fase 2**; no incluye el código del panel ni documentación que sustituya las pruebas del prototipo físico.

## Índice

- [Propósito](#propósito)
- [Prototipo y material gráfico](#prototipo-y-material-gráfico)
- [Funcionamiento general](#funcionamiento-general)
- [Componentes](#componentes)
- [Conexiones](#conexiones)
- [Sensores y dosificador](#sensores-y-dosificador)
- [Flujo de detección y dosificación](#flujo-de-detección-y-dosificación)
- [Arquitectura del firmware](#arquitectura-del-firmware)
- [Instalación y carga](#instalación-y-carga)
- [Configuración y calibración](#configuración-y-calibración)
- [Memoria persistente](#memoria-persistente)
- [Monitor Serie](#monitor-serie)
- [Wi-Fi y API HTTP](#wi-fi-y-api-http)
- [Integración con EcoCanWeb](#integración-con-ecocanweb)
- [Seguridad](#seguridad)
- [Pruebas, limitaciones y trabajo pendiente](#pruebas-limitaciones-y-trabajo-pendiente)
- [EcoCan en la Feria de Ingeniería de Sistemas de la UFPSO](#ecocan-en-la-feria-de-ingeniería-de-sistemas-de-la-ufpso)
- [Reconocimientos](#reconocimientos)
- [Enlaces relacionados](#enlaces-relacionados)

## Propósito

EcoCan integra electrónica, programación embebida y conectividad en una experiencia para exposición y aprendizaje:

- **Social:** promover la participación y la educación ambiental mediante una interacción accesible.
- **Ambiental:** incentivar la recolección de envases y la conversación sobre el manejo de residuos.
- **Tecnológico:** aplicar sensores, actuadores, persistencia local y una API conectada a una interfaz web.

El prototipo detecta **presencia**, no clasifica materiales. No debe presentarse como un identificador de PET ni como un sistema de pesaje.

## Prototipo y material gráfico

Las fotografías del gabinete de aluminio, el interior, la tolva y la paleta de acrílico están organizadas en la **[galería de evidencias del montaje](docs/EVIDENCIAS.md)**. Se incluye también una fotografía de la socialización de EcoCan en la UFPSO. Estas imágenes muestran la construcción y la presentación pública, pero no sustituyen ensayos funcionales ni un esquema eléctrico revisado contra el montaje real.

## Funcionamiento general

1. El sensor infrarrojo FC-51 señala una detección de presencia.
2. El ESP32 cuenta cada ocupación estable y suma una detección al ciclo.
3. Al completar tres detecciones, agrega una ración automática a una cola limitada.
4. El servo recibe una secuencia de posiciones para abrir y cerrar el mecanismo dosificador.
5. Dos sensores ultrasónicos miden distancias a los depósitos; el firmware suaviza las lecturas válidas y calcula niveles estimados a partir de calibraciones.
6. La API HTTP publica el estado y permite consultar, calibrar, iniciar ciclos y reiniciar estadísticas.

## Componentes

| Componente | Función en el prototipo |
|---|---|
| Placa ESP32 | Ejecuta el firmware, lee sensores y controla el servo. El modelo exacto de placa no está especificado en el código. |
| Servomotor HS-311 | Acciona el mecanismo de apertura/cierre desde GPIO18. |
| Sensor infrarrojo FC-51 | Detecta presencia en GPIO35; no identifica químicamente el material. |
| Dos sensores ultrasónicos | Miden distancia hacia los depósitos de comida y de botellas. El modelo exacto no está especificado. |
| Fuente externa apropiada para el servo | Alimenta el motor sin exigir que el regulador de la placa suministre su corriente. Seleccionar según la ficha técnica del servo y del montaje. |
| Cables, estructura y mecanismo dosificador | Soporte, conexiones y conducción del material; sus especificaciones no están descritas en este repositorio. |

## Conexiones

Los pines siguientes corresponden a `src/config/Config.h`.

| Señal | GPIO ESP32 | Dirección desde el ESP32 | Nota |
|---|---:|---|---|
| Señal del servo HS-311 | 18 | Salida | Alimentar el servo desde una fuente externa adecuada. |
| Salida digital del FC-51 | 35 | Entrada | Detección activa en nivel `LOW`; GPIO35 es solo entrada y no ofrece pull-up/pull-down interno. |
| TRIG ultrasónico de comida | 25 | Salida | Pulso de disparo. |
| ECHO ultrasónico de comida | 26 | Entrada | Proteger si el módulo entrega una señal de 5 V. |
| TRIG ultrasónico de botellas | 27 | Salida | Pulso de disparo. |
| ECHO ultrasónico de botellas | 14 | Entrada | Proteger si el módulo entrega una señal de 5 V. |
| GND de referencia | GND | — | Unir la referencia de la fuente del servo, sensores y ESP32. |

### Alimentación y niveles lógicos

- **No alimentes el servo desde un GPIO ni asumas que el pin 5 V de la placa puede suministrar su corriente**, especialmente durante el arranque o bajo carga. Usa una fuente externa regulada, con capacidad adecuada según la ficha técnica del HS-311 y el mecanismo.
- Une el **GND de la fuente externa con GND del ESP32** para que la señal de control tenga una referencia común. Evita conectar entre sí las salidas positivas de fuentes distintas.
- Los GPIO del ESP32 **no son tolerantes a 5 V**. Comprueba las tensiones de salida de cada módulo; usa divisor resistivo o conversor de nivel en cualquier señal que pueda superar el nivel lógico permitido, en particular las líneas ECHO de sensores alimentados a 5 V y la salida digital del FC-51 si corresponde.
- Verifica la alimentación y el pinout del modelo concreto de cada sensor antes de conectar. El firmware no puede detectar daños eléctricos.

## Sensores y dosificador

### Presencia: FC-51

El firmware configura GPIO35 como entrada, considera detectado el nivel `LOW` y exige que la señal permanezca estable durante 20 ms. Después de registrar una detección, espera 300 ms de señal libre antes de permitir otra. Así reduce el conteo repetido mientras un objeto permanece frente al sensor.

El FC-51 es un detector de presencia por infrarrojos: **no reconoce PET, no determina el tipo de residuo y no verifica que el objeto sea una botella**.

### Nivel de los depósitos: ultrasonido

El firmware dispara los sensores por turnos, con un intervalo de al menos 300 ms entre mediciones, y usa `pulseIn` con un timeout de 25 ms. Acepta distancias entre 2 y 400 cm y suaviza lecturas válidas con una media exponencial (65 % de la lectura anterior y 35 % de la nueva). Una lectura inválida no sustituye la última lectura válida; antes de la primera lectura válida el estado se informa como no disponible.

El nivel porcentual es una **estimación lineal basada en dos distancias calibradas** (depósito vacío y lleno). Los sensores miden distancia, no peso ni cantidad exacta de botellas o alimento.

### Mecanismo dosificador y servo

El HS-311 recibe órdenes de posición por GPIO18. Para un ciclo, el firmware avanza desde la posición cerrada a la abierta, espera el tiempo configurado y vuelve a cerrar. Las posiciones actuales son parámetros de calibración, no topes mecánicos certificados. El firmware no cuenta ni confirma físicamente cuánto alimento salió.

Estados de movimiento definidos: `QUIETO`, `ABRIENDO`, `ESPERANDO_ABIERTO` y `CERRANDO`. Los ciclos pueden ser automáticos, manuales o de prueba.

## Flujo de detección y dosificación

```mermaid
flowchart TD
    A[Leer sensor FC-51] --> B{Presencia LOW estable<br/>durante 20 ms?}
    B -- No --> A
    B -- Sí --> C[Registrar una detección<br/>y actualizar total]
    C --> D{¿Se acumularon<br/>3 detecciones?}
    D -- No --> E[Esperar señal libre<br/>durante 300 ms]
    E --> A
    D -- Sí --> F{¿Cola automática<br/>tiene menos de 5 raciones?}
    F -- No --> G[Registrar aviso de cola llena;<br/>no agregar la ración]
    F -- Sí --> H[Agregar ración pendiente]
    G --> E
    H --> I{Servo libre y pausa<br/>de seguridad cumplida?}
    I -- No --> J[Esperar]
    J --> I
    I -- Sí --> K[Abrir gradualmente]
    K --> L[Esperar tiempo configurado]
    L --> M[Cerrar gradualmente]
    M --> N[Actualizar contador de raciones<br/>y esperar 5 s]
    N --> E
```

La pausa de cinco segundos se aplica después de completar un ciclo y limita el inicio de la siguiente ración. Si la cola ya contiene cinco raciones, un nuevo grupo de tres detecciones no se añade a la cola.

## Arquitectura del firmware

El sketch de entrada es `EcoCan_Fase2_Modular.ino`. Los módulos se incluyen desde `src/`:

| Módulo | Responsabilidad |
|---|---|
| `src/config/Config.h` | Pines, valores iniciales, opciones de Wi-Fi y parámetros del sistema. |
| `src/core/Estado.h` y `Estado.cpp` | Estado compartido, contadores y estructura de ajustes. |
| `src/sensors/Sensores.h` y `Sensores.cpp` | Detección infrarroja, medición ultrasónica y conteo. |
| `src/actuators/ServoControl.h` y `ServoControl.cpp` | Movimiento gradual y ciclos del servo. |
| `src/storage/Almacenamiento.h` y `Almacenamiento.cpp` | Lectura y escritura de preferencias persistentes. |
| `src/network/RedApi.h` y `RedApi.cpp` | Wi-Fi y servidor HTTP en el puerto 80. |
| `src/console/Consola.h` y `Consola.cpp` | Comandos y mensajes del Monitor Serie. |

El `loop()` atiende clientes HTTP, actualiza detección y servo, actualiza ultrasonidos, revisa el puerto serie y realiza una espera breve.

## Instalación y carga

1. Instala [Arduino IDE](https://www.arduino.cc/en/software).
2. En el gestor de placas, instala **esp32 by Espressif Systems** y selecciona la placa ESP32 que corresponda al hardware real.
3. En el gestor de bibliotecas, instala **ESP32Servo** ([repositorio y documentación](https://github.com/madhephaestus/ESP32Servo)).
4. Abre `EcoCan_Fase2_Modular.ino` desde la carpeta del proyecto. Conserva la carpeta `src/` junto al sketch.
5. Selecciona la placa y el puerto serie correctos, compila y carga el firmware.
6. Abre el Monitor Serie a **115200 baudios**.

El firmware también requiere las bibliotecas del core ESP32 para `WiFi`, `WebServer` y `Preferences`; no son dependencias externas adicionales cuando se usa el core ESP32 de Espressif. No se incluye aquí una versión fijada del core ni una placa específica.

## Configuración y calibración

Los parámetros centrales están en [`src/config/Config.h`](src/config/Config.h). Allí se definen pines, polaridad de detección, umbrales de debounce, cantidad de objetos por ración, tiempos, Wi-Fi y valores iniciales del servo. Los parámetros de calibración del servo y depósitos se comparten mediante el estado del firmware.

### Posiciones del servo

Valores iniciales configurados:

| Parámetro | Valor inicial | Significado |
|---|---:|---|
| `SERVO_MIN_US` | 600 µs | Límite configurado al adjuntar la biblioteca; no garantiza el límite mecánico del servo. |
| `SERVO_MAX_US` | 2400 µs | Límite configurado al adjuntar la biblioteca; no garantiza el límite mecánico del servo. |
| `SERVO_CERRADO_US` | 1450 µs | Pulso que el proyecto usa como posición cerrada inicial. |
| `SERVO_ABIERTO_US` | 1650 µs | Pulso que el proyecto usa como posición abierta inicial. |
| `SERVO_PASO_US` | 10 µs | Incremento nominal por paso. |
| `SERVO_PAUSA_PASO_MS` | 20 ms | Intervalo nominal entre pasos. |
| `SERVO_ABIERTO_DURANTE_MS` | 700 ms | Tiempo de espera en la posición abierta. |
| `PAUSA_RACIONES_MS` | 5000 ms | Pausa después de completar un ciclo. |

**Calibra de forma gradual y segura:** retira la paleta/carga y el alimento, asegura el mecanismo, prueba primero sin acoplamiento mecánico si es posible y cambia los pulsos en incrementos pequeños. Observa ruidos, vibración, calentamiento y esfuerzo; detén la prueba si el mecanismo se fuerza. No explores los extremos del rango como si fueran topes seguros. Monta el brazo solo cuando hayas comprobado las posiciones sin carga y vuelve a verificar con precaución.

Al arrancar, `PRIORIZAR_POSICIONES_DEL_CODIGO` está en `true`: los cinco ajustes del movimiento del servo vuelven a los valores de `Config.h`, incluso si la API guardó otros. Las calibraciones de distancias no se reinician por esta opción.

### Calibración de depósitos

Los valores iniciales son 35 cm vacío y 8 cm lleno para comida, y 55 cm vacío y 12 cm lleno para botellas. Mide la distancia con cada depósito físicamente vacío y lleno, con el sensor montado en su posición final. La API valida rangos y exige una separación entre referencias. El comando `v` del Monitor Serie actualiza la referencia de vacío a la lectura válida actual.

La geometría, forma del contenido, superficies inclinadas y zonas muertas del sensor pueden alterar la estimación. Contrasta los porcentajes con mediciones manuales antes de usarlos para decisiones operativas.

## Memoria persistente

El módulo `Almacenamiento` usa `Preferences` (NVS del ESP32), bajo el espacio `ecocan`. Guarda los contadores de objetos y raciones y los ajustes del servo y de calibración de distancias. Las claves de NVS se crean durante la ejecución; no equivalen a archivos del repositorio.

Los contadores se guardan al registrar objetos y al completar ciclos no diagnósticos; los ajustes se guardan al cambiar la configuración mediante API o al calibrar vacío por serie. El firmware recupera valores predeterminados si encuentra pulsos fuera de rango o ajustes de movimiento inválidos. La cola de raciones pendientes y las lecturas actuales de distancia no se persisten, por lo que se pierden al reiniciar. La ruta `/reiniciar` borra estadísticas, **no reinicia la placa**.

## Monitor Serie

Configura el Monitor Serie a **115200 baudios** y envía un carácter:

| Comando | Acción |
|---|---|
| `t` | Inicia un ciclo completo de prueba de apertura y cierre. Está sujeto a servo libre y pausa de seguridad. |
| `a` | Ordena directamente la posición abierta. No inicia un ciclo ni cierre automático. |
| `c` | Ordena directamente la posición cerrada. |
| `p` | Imprime pin/posiciones/estado del servo y la dirección IP. |
| `v` | Actualiza la referencia de vacío de cada depósito cuya lectura actual sea válida y cumpla la separación requerida. |
| `h` | Muestra la ayuda de comandos. |

Los comandos `a` y `c` son movimientos directos de diagnóstico; se rechazan si el servo está ocupado o hay raciones automáticas pendientes. El comando `t` no representa una dispensación confirmada y no incrementa los contadores de raciones.

## Wi-Fi y API HTTP

La configuración actual selecciona modo **punto de acceso** (`MODO_SOLO_AP = true`): SSID `EcoCan`, dirección `192.168.4.1` y servidor HTTP en el puerto 80. Conecta el dispositivo de control a esa red para acceder a la API. Cambia las credenciales de fábrica/configuración antes de desplegar el prototipo en un entorno compartido.

Si `MODO_SOLO_AP` se cambia a `false`, el firmware intenta conectarse a la red de 2,4 GHz definida en `WIFI_SSID` y `WIFI_PASSWORD` durante hasta 15 segundos; si no conecta, intenta activar el punto de acceso EcoCan. Esas dos credenciales Wi-Fi aparecen como valores de ejemplo en el archivo actual y deben configurarse localmente.

Todas las rutas funcionales requieren la cabecera `X-EcoCan-Key` con el mismo valor configurado en `API_KEY`. La clave debe tener al menos 16 caracteres. **En la revisión actual `API_KEY` está vacía, por lo que las rutas protegidas responden con HTTP 401 hasta que se configure.** Las peticiones correctas y los errores se devuelven como JSON.

| Ruta | Método | Parámetros / efecto |
|---|---|---|
| `/status` | `GET` | Devuelve conexión, IP/modo Wi-Fi, detección, contadores, cola, distancias, niveles estimados, ajustes y último evento. Distancias y niveles no disponibles se representan como `null`. |
| `/config` | `POST` | Requiere `cerradoUs`, `abiertoUs`, `pasoUs`, `demoraPasoMs`, `mantenerAbiertoMs`, `comidaVacioCm`, `comidaLlenoCm`, `botellasVacioCm` y `botellasLlenoCm`. Valida los rangos, guarda ajustes y aplica la posición cerrada si el servo está libre. |
| `/dispensar` | `POST` | Inicia un ciclo manual si el servo está libre y terminó la pausa de seguridad. |
| `/prueba` | `POST` | Inicia un ciclo de prueba de apertura/cierre, sujeto a las mismas condiciones de disponibilidad. |
| `/reiniciar` | `POST` | Pone a cero estadísticas, detecciones parciales y raciones pendientes si el servo está libre; no reinicia el ESP32. |

Las rutas `/config`, `/dispensar`, `/prueba` y `/reiniciar` pueden responder `400` ante parámetros/configuración inválidos o `409` cuando el estado impide la operación. Una ruta desconocida devuelve `404`. Los límites de validación concretos están implementados en `src/network/RedApi.cpp`.

## Integración con EcoCanWeb

El firmware expone la API local descrita arriba para que [EcoCanWeb](https://github.com/miltondw/EcoCanWeb) pueda consultar el estado y solicitar operaciones. La integración necesita la dirección local alcanzable del ESP32, las rutas/métodos documentados y la cabecera `X-EcoCan-Key`.

El ejemplo de configuración del panel define `ECOCAN_DEVICE_URL` como la URL base del ESP32 y `ECOCAN_DEVICE_KEY` como la misma clave configurada en el firmware. En modo AP, la URL base actual es `http://192.168.4.1`; en modo estación, utiliza la IP que informa el Monitor Serie. Consulta [`EcoCanWeb/.env.local.example`](https://github.com/miltondw/EcoCanWeb/blob/main/.env.local.example) y crea un `.env.local` local, sin subirlo al repositorio.

Mantén la clave exclusivamente en el servidor de Next.js: no la publiques en el navegador ni uses un prefijo de variable que la exponga al cliente. La conectividad entre el navegador, Next.js y el punto de acceso depende del despliegue y debe probarse en la red real.

## Seguridad

- **Se detectó una credencial del punto de acceso codificada en `src/config/Config.h`, un archivo versionado.** No se reproduce aquí. Al estar en un repositorio público, debe considerarse expuesta y cambiarse antes de utilizar el dispositivo; cambiarla solo en una versión futura no elimina el valor de los commits anteriores.
- `API_KEY` está vacía actualmente; configura una clave aleatoria de al menos 16 caracteres antes de habilitar la API.
- Como mejora posterior, separar los valores secretos en un archivo local ignorado por Git (por ejemplo, `Config.local.h`) y hacer que la configuración pública los consuma con los mismos nombres y valores de desarrollo necesarios. Añadir también una plantilla sin secretos y reglas de exclusión en `.gitignore`. Esta refactorización **no se implementa en esta tarea**; se conserva el comportamiento del firmware.
- La API usa HTTP sin TLS y una clave estática en una cabecera; no debe exponerse directamente a redes no confiables. Limita el acceso a la red local y evita registrar o incluir la clave en capturas, URLs, historial o código cliente.
- Verifica también el historial del repositorio y rota cualquier secreto que haya sido publicado. Eliminarlo del archivo actual no invalida una credencial ya expuesta.

## Pruebas, limitaciones y trabajo pendiente

La documentación describe el código de esta revisión; no implica que se hayan validado todas las condiciones con el prototipo físico.

- Se dispone de una [galería de evidencias fotográficas del montaje](docs/EVIDENCIAS.md); todavía hacen falta un esquema eléctrico verificado, una lista de materiales con referencias exactas y documentación completa del modelo de placa y sensores.
- No se ha documentado una prueba reproducible de alimentación, niveles lógicos, alcance ultrasónico, conteo con objetos reales, rendimiento bajo carga ni dispensación repetida.
- El FC-51 detecta presencia: no identifica PET ni diferencia una botella de otros objetos.
- Los ultrasonidos estiman nivel a partir de distancia: no miden peso ni cantidad exacta.
- El firmware registra una orden/ciclo del servo, pero no tiene sensor que confirme movimiento, cierre o cantidad de alimento liberada.
- La detección requiere una ocupación y liberación observables; varios objetos pegados, vibración, alineación y luz/reflectividad pueden cambiar el resultado y requieren ensayo.
- La cola automática tiene capacidad máxima de cinco raciones y no se conserva tras reinicio. Si está llena, un nuevo grupo de tres detecciones no genera una ración pendiente.
- Los pulsos configurados no garantizan límites mecánicos seguros. La calibración y la alimentación del servo necesitan pruebas supervisadas con el mecanismo real.
- La seguridad eléctrica de señales depende del modelo y tensión de alimentación de los sensores; se deben medir/verificar antes de conectar al ESP32.
- La clave API está sin configurar en el código actual y una credencial de AP está expuesta en la configuración versionada; véase [Seguridad](#seguridad).

Para fortalecer la documentación de una exposición final, añadir un esquema eléctrico revisado, una tabla real de alimentación y un protocolo de pruebas con resultados y condiciones reproducibles.

## EcoCan en la Feria de Ingeniería de Sistemas de la UFPSO

EcoCan fue presentado durante la Feria de Ingeniería de Sistemas de la **Universidad Francisco de Paula Santander Ocaña**. En la actividad se socializó la propuesta de reciclaje y alimentación canina, junto con la automatización del prototipo y la integración entre electrónica y software.

<p align="center">
  <img src="docs/images/feria-ufpso-ecocan.webp" alt="Presentación editada de EcoCan en la Feria de Ingeniería de Sistemas de la UFPSO" width="820">
</p>

*Fotografía editada para documentación: se corrigió su orientación y presentación visual mediante ajustes de edición. La imagen registra una actividad de divulgación y no constituye una prueba del funcionamiento electrónico.*

Las etapas de construcción se muestran por separado en la [galería de evidencias del prototipo](docs/EVIDENCIAS.md).

## Reconocimientos

Se reconoce al **Instituto Técnico Industrial Lucio Pabón Núñez** por su contribución a la estructura de aluminio, y a **Tecnoparque Ocaña** por facilitar espacios, acompañamiento y herramientas para el desarrollo del proyecto.

## Enlaces relacionados

- [Firmware EcoCan ESP32](https://github.com/miltondw/EcoCan_Esp32)
- [Panel web EcoCanWeb](https://github.com/miltondw/EcoCanWeb)
- [Arduino IDE](https://www.arduino.cc/en/software)
- [Core Arduino para ESP32 de Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/)
- [Biblioteca ESP32Servo](https://github.com/madhephaestus/ESP32Servo)
- [API Preferences del core Arduino ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/preferences.html)
