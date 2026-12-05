# FileExplorer ESP8266

Un administrador de archivos ligero para dispositivos ESP8266, desarrollado con **C++**, **LittleFS** y **Preact**.

FileExplorer proporciona una interfaz web para administrar los archivos almacenados en el sistema de archivos LittleFS del ESP8266. Además, permite utilizar el dispositivo como un servidor web ligero para alojar aplicaciones web personalizadas, sin necesidad de un servidor externo.

## Vista previa

![Interfaz principal de FileExplorer](docs/images/fe.png)

### Capturas de la interfaz

| Interfaz principal | Archivos cargados |
|:---:|:---:|
| ![Interfaz principal](docs/images/main-index.png) | ![Archivos cargados](docs/images/files%20uploaded.png) |

## Características

- Explorar archivos y directorios almacenados en LittleFS.
- Navegar por la estructura de directorios.
- Subir archivos al ESP8266.
- Descargar archivos desde el dispositivo.
- Eliminar archivos y directorios.
- Crear nuevos directorios.
- Consultar el espacio utilizado y disponible del sistema de archivos.
- Acceder a la interfaz mediante el punto de acceso Wi-Fi del ESP8266.
- Alojar aplicaciones web personalizadas directamente en el ESP8266.
- Proteger los recursos internos de FileExplorer contra modificaciones y eliminaciones desde el administrador de archivos.

## Tecnologías utilizadas

### Firmware

- C++
- Arduino Framework
- ESP8266 Arduino Core
- LittleFS
- ESPAsyncWebServer
- ESPAsyncTCP

### Interfaz web

- Preact
- TypeScript
- Vite

## Hardware

- Placa de desarrollo ESP8266.
- Memoria Flash compatible con la partición LittleFS seleccionada.
- Conectividad Wi-Fi.

## Dependencias

Las siguientes versiones corresponden al entorno de desarrollo utilizado:

| Dependencia | Versión |
|---|---:|
| ESP8266 Arduino Core | 3.1.2 |
| ESP Async WebServer | 3.13.0 |
| ESPAsyncTCP | 1.2.4 |
| LittleFS | Incluido en ESP8266 Arduino Core |

> Las versiones indicadas corresponden a las librerías y plataformas instaladas en el entorno de desarrollo.

## Instalación

### 1. Clonar el repositorio

```bash
git clone https://github.com/JAOM96/FileExplorer-ESP8266.git
cd FileExplorer-ESP8266
```

### 2. Configurar Arduino IDE

Instala el paquete **ESP8266 Arduino Core 3.1.2**.

Selecciona la placa ESP8266 correspondiente y configura los parámetros de memoria Flash.

Asegúrate de utilizar una distribución de memoria que reserve espacio suficiente tanto para el firmware como para el sistema de archivos LittleFS.

### 3. Instalar las librerías necesarias

Instala las siguientes librerías desde el Gestor de Librerías de Arduino IDE:

- ESP Async WebServer
- ESPAsyncTCP

LittleFS ya está incluido en el paquete ESP8266 Arduino Core.

### 4. Configurar el tamaño de memoria Flash

Selecciona una configuración de memoria compatible con tu placa y con el espacio requerido por LittleFS.

![Configuración del tamaño de Flash](docs/images/Set%20Flash%20size.png)

### 5. Cargar el firmware

Conecta el ESP8266 al ordenador y carga el sketch de Arduino.

![Carga del firmware](docs/images/Upload%20Code.png)


### 6. Cargar la interfaz de usuario con LittleFS

La interfaz de FileExplorer deberar estar almacenada en la memoria Flash del ESP8266.

Para cargar los archivos, utiliza una herramienta de carga de LittleFS compatible con Arduino IDE 2 y ESP8266.

Puedes consultar esta guía para instalar la herramienta:

[Instalar LittleFS en Arduino IDE 2](https://randomnerdtutorials.com/arduino-ide-2-install-esp8266-littlefs/)

Una vez instalada, abre la paleta de comandos con Ctrl + Shift + P, busca la herramienta de carga de LittleFS y ejecútala. Después, selecciona la carpeta data y sube su contenido al ESP8266.

![Carga del sistema de archivos LittleFS](docs/images/upload-litefs.png)

### 7. Acceder a FileExplorer

Una vez iniciado el ESP8266, conéctate a su punto de acceso Wi-Fi.

El nombre de la red se genera automáticamente siguiendo este formato:

```text
ESP-XXXXXXXX
```

Abre la siguiente dirección en tu navegador:

```text
http://192.168.4.1
```

La interfaz de FileExplorer estará disponible.

## Organización del sistema de archivos

FileExplorer reserva el directorio `/fe` para almacenar sus recursos internos.

Este directorio está protegido y es de solo lectura desde las operaciones de administración de archivos. Su contenido no debe modificarse, eliminarse ni utilizarse para alojar aplicaciones externas.

### Directorio `/fe`

Contiene los recursos necesarios para la interfaz de administración de FileExplorer.

- Directorio protegido.
- Solo lectura desde FileExplorer.
- Reservado para los recursos internos del sistema.

## Aplicaciones web personalizadas

FileExplorer también permite utilizar el ESP8266 como un servidor web ligero para alojar tus propias **Web Apps** directamente desde LittleFS.

Puedes subir tu propio archivo `index.html` a la raíz del sistema de archivos:

```text
/index.html
```

Esto permite desarrollar y alojar aplicaciones web personalizadas sin modificar los recursos internos de FileExplorer.

Algunos ejemplos de aplicaciones que puedes desarrollar:

- Controladores de iluminación LED.
- Paneles de control para dispositivos electrónicos.
- Interfaces de domótica.
- Paneles de monitorización IoT.
- Interfaces de configuración.
- Herramientas personalizadas para dispositivos embebidos.

Tu aplicación puede incluir sus propios archivos HTML, CSS, JavaScript, imágenes y otros recursos estáticos.

### Organización de archivos

```text
/
├── index.html          # Aplicación web personalizada
├── app.js
├── app.css
├── assets/
│   ├── logo.svg
│   └── icon.svg
│
└── fe/                 # Recursos internos de FileExplorer
    ├── index.html
    ├── app.js
    ├── app.css
    └── ...
```

**Importante:**

El directorio `/fe` está reservado para los recursos internos de FileExplorer y se encuentra protegido contra modificaciones y eliminaciones mediante el administrador de archivos.

Las aplicaciones web personalizadas deben alojarse en la raíz de LittleFS (`/`), manteniendo sus archivos separados de los recursos protegidos de FileExplorer.

## Estructura del proyecto

```text
FileExplorer-ESP8266/
│
├── data/
│   └── fe/
│       ├── app.css
│       ├── app.js
│       ├── arrow_left.svg
│       ├── arrow_right.svg
│       ├── arrow_up.svg
│       ├── chevron_right.svg
│       ├── file.svg
│       ├── folder.svg
│       ├── home.svg
│       ├── index.html
│       ├── refresh.svg
│       ├── settings.svg
│       ├── visibility_off.svg
│       ├── visibility.svg
│       └── wifi.svg
│
├── docs/
│   └── images/
│       ├── fe.png
│       ├── files uploaded.png
│       ├── main-index.png
│       ├── Set Flash size.png
│       ├── Update main index.png
│       ├── Upload Code.png
│       ├── Upload index html.png
│       └── upload-litefs.png
│
├── FileExplorer.ino
├── FileManager.cpp
├── FileManager.h
├── ServerModule.cpp
├── ServerModule.h
└── WifiManager.cpp
```

## API HTTP

El firmware proporciona los siguientes endpoints HTTP para realizar operaciones sobre el sistema de archivos:

| Endpoint | Descripción |
|---|---|
| `/fs/list` | Obtener la lista de archivos y directorios. |
| `/fs/download` | Descargar un archivo. |
| `/fs/delete` | Eliminar un archivo o directorio. |
| `/fs/mkdir` | Crear un directorio. |
| `/fs/usage` | Consultar el espacio utilizado y disponible. |

Las operaciones de administración deben respetar la protección del directorio `/fe`.

## Desarrollo

La interfaz web de FileExplorer está desarrollada utilizando Preact, TypeScript y Vite.

Para modificar el frontend:

1. Instala Node.js y las dependencias del proyecto.
2. Realiza los cambios necesarios en el código fuente.
3. Genera la versión de producción mediante Vite.
4. Copia los archivos generados en el directorio correspondiente de LittleFS.
5. Actualiza el sistema de archivos del ESP8266.

Los recursos internos de FileExplorer se almacenan en `data/fe/` y se sirven desde el directorio `/fe` del dispositivo.

Las aplicaciones web personalizadas pueden alojarse en la raíz de LittleFS, utilizando `/index.html` como punto de entrada.



## Autoría y licencia

Desarrollado por **JAOM96**.

Este proyecto está distribuido bajo la licencia **MIT**.

Puedes utilizar, copiar, modificar y distribuir este software, incluso con fines comerciales, siempre que conserves el aviso de copyright y el texto de la licencia.

Consulta el texto completo en:

https://opensource.org/license/mit
