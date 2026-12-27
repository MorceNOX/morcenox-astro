# MorceNOX™ ASTRO

<p align="center">
    <img height="509" alt="MorceNOX-ASTRO-logo" src="MorceNOX-Astro.png" />
</p>

<p align="right">
  <a href="README.md"><img src="https://flagcdn.com/w40/gb.png" width="25" alt="English"></a>
  <a href="README-pt.md"><img src="https://flagcdn.com/w40/br.png" width="25" alt="Português"></a>
  <a href="README-es.md"><img src="https://flagcdn.com/w40/es.png" width="25" alt="Español"></a>
</p>

**Tu compañero astrológico avanzado y basado en la interfaz de línea de comandos.**

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)
[![Language: C](https://img.shields.io/badge/Language-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![Platform: Terminal](https://img.shields.io/badge/Platform-Terminal-lightgrey.svg)](https://en.wikipedia.org/wiki/Terminal)
[![GitHub Release](https://img.shields.io/github/v/release/MorceNOX/morcenox-astro?logo=github&label=Release)](https://github.com/MorceNOX/morcenox-astro/releases)
[![Build & Publish Universal Linux Packages](https://github.com/MorceNOX/morcenox-astro/actions/workflows/release.yml/badge.svg)](https://github.com/MorceNOX/morcenox-astro/actions/workflows/release.yml)
[![Build & Publish macOS & Windows Packages](https://github.com/MorceNOX/morcenox-astro/actions/workflows/portability.yml/badge.svg)](https://github.com/MorceNOX/morcenox-astro/actions/workflows/portability.yml)
[![Copr build status](https://copr.fedorainfracloud.org/coprs/morcenox/morcenox-astro/package/MorceNOX-Astro/status_image/last_build.png)](https://copr.fedorainfracloud.org/coprs/morcenox/morcenox-astro/package/MorceNOX-Astro/)
[![OBS build result](https://build.opensuse.org/projects/home:MorceNOX/packages/MorceNOX-Astro/badge.svg?type=default)](https://build.opensuse.org/package/show/home:MorceNOX/MorceNOX-Astro)


¡Una aplicación de astrología tradicional que funciona en tu terminal! Calcula tu carta natal o visualiza rápidamente la carta del momento actual. Consulta la tabla de horas planetarias para elegir el mejor momento para una actividad, explora el análisis de tu carácter y temperamento, navega por eventos pasados y futuros en una tabla de Direcciones Primarias, y mucho más.

**MorceNOX™ ASTRO** es un motor astrológico de alto rendimiento, visualmente impactante y preciso, diseñado para entornos de terminal. Construido en C utilizando la bibliotca *Swiss Ephemeris*, proporciona a los astrólogos una herramienta poderosa para calcular y visualizar cartas clásicas complejas —desde las cartas natales y de regreso solar hasta técnicas avanzadas como la Firdaria y las Direcciones Primarias—, junto con cálculos precisos para la Sizigia Prenatal, las Partes Árabes y las Estrellas Fijas.

Cuenta con una interfaz gráfica elaborada en formato ASCII-art, animaciones celestes que reproducen el movimiento real de los cuerpos celestes y una precisión incluso sin conexión a Internet.

<hr>

![01-chart-pres-es](https://github.com/user-attachments/assets/54168393-2b5c-4793-a6e1-3107aaa146c4)

<hr>


## 🌌 Características clave

### 🛠 Cartas y cálculos astronómicos avanzados
* **Soporte para múltiplas cartas:** Genera cartas natales (de radix), cartas de regreso solar (anuales) y cartas en tiempo real con animación.
* **Análisis del Temperamento** Un cálculo preciso del temperamento natural de una persona, que muestra un gráfico con los temperamentos predominantes y su interpretación.
* **Fuerza de los Planetas:** Calcule el **Almutén Figuris** y la **Fuerza de los Planetas**, de acuerdo con las *Dignidades Esenciales* y *Accidentales*.
* **Motor de Regreso Solar:** Un sofisticado sistema de “Confrontación de la Radix” que examina detenidamente la carta anual en comparación con la carta natal a través de siete puntos de control distintos (Almutén, Tránsitos de Casas, Coincidencia con el Señor del Tiempo, Ascendente, etc.). También verifica los tránsitos de los planetas en relación con las posiciones natales, incluidas las Partes Árabes y la **Activación de las Estrellas Fijas**, así como la posición y el estado de estas estrellas en la carta natal.
* **Técnicas del Señor del Tiempo:** Módulos integrados para la **Firdaria**, las  **Profecciones Anuales**y los **Crónocratas Vitales** (Hyleg y Alcocodén).
* **Direcciones Primarias:**  Cálculo preciso de las direcciones directas e conversas de los planetas, ángulos y partes árabes, utilizando varias claves temporales y tres métodos para ello: el *zodiacal con latitud* y el *mundano*. Incluye también las direcciones relativas a las partes árabes y la dirección de los significadores a las estrellas fijas.
* **Partes Árabes:** Crear, editar y gestionar una colección personalizada de Partes Árabes, con cálculo automático de aspectos.
* **Anareta y Amenazas Vitales:** Identificar los posibles riesgos físicos y amenazas vitales basándose en el regente de la 8ª casa y el planeta elegido cómo Anareta.
* **Estrellas Fijas**: Permite seleccionar, calcular y consultar sus **Aspectos**, **Parans**, **Fase Helíaca** y la **Activación** de las **Estrellas Fijas** en el Carta del Retorno Solar, además de la opción de incluirlas como elementos predictivos en las Direcciones Primarias.
* ¡Y mucho más!

### 📐 Precisión matemática
* **Profundidad Astrológica:** Incluye el análisis del Almutén Figuris y de los puntos hylegíacos, la calificación de la fuerza planetaria (dignidades esenciales y accidentales), así como el análisis del Temperamento y de la Mente.
* **Sistemas de Casas:** Soporta una amplia gama de sistemas, entre ellos los Signos completos, Campanus, Regiomontanus, Placidus, Koch y el Topocéntrico.
* **Horas Planetarias:** Cálculo completo de las horas planetarias tanto diurnas como nocturnas, sincronizadas con el amanecer y el atardecer.

### 🖥 Interfaz de Terminal Interactiva
* **Excelencia Visual:** Ruedas de cartas astrales en formato ASCII de alta resolución, con colores vibrantes y elementos codificados por color (Fuego, Tierra, Aire, Agua), así como tipos planetarios.
* **Interacción dinámica:** Acercar/muestrar el mapa en mayor o menor escala, desplazarlo y activar o desactivar elementos superpuestos como los decanatos, los términos y los límites de las casas.
* **Modo de animación:** Visualice y controle el movimiento pasado y futuro de los cuerpos celestes ajustando el ritmo de la animación.
* **Funcionalidad completamente sin conexión:** Operación 100% sin conexión. No se envían ni se recuperan datos de Internet.
* **Soporte para el ratón:** Haga doble clic en una opción de los menús para ejecutarla. Tanto la rueda astrológica como todas las ventanas son interactivas y clicables. Puede desplazar la rueda astrológica arrastrándola y soltándola. Hacer doble clic amplía o reduce el tamaño del carta. Cada botón, barra de desplazamiento y ventana también son interactivos.
* **Ayuda extensa:** Puede leer información sobre cualquier parte del programa en una ventana separada simplemente seleccionando el tema correspondiente.

### 🌎 Soporte multilingüe
* MorceNOX™ ASTRO está disponible íntegramente en **inglés**, **portugués brasileño**, y tambien en **español**, en la misma versión. Solo necesita seleccionar el idioma a través del menú de Configuraciones.

## 🛠 Paquete técnico

* **Esencia:** C.
* **Efemérides:** [Swiss Ephemeris](https://github.com/aloistr/swisseph) (para una precisión astronómica).
* **UI/UX:** `ncurses` (para la interfaz basada en terminal).
* **Base de datos:** [SQLite](https://github.com/sqlite/sqlite) (para almacenar cartas astrológicas, configuraciones y una enorme base de datos de ciudades).
* **Fuente de datos:** `countries-states-cities-database` mejorado (aproximadamente 181 mil ciudades).
* ** Internacionalización:** `libicu` (soporte para Unicode/ICU) y `ZoneDetect` (https://github.com/BertoldVdb/ZoneDetect).

## 🚀 Comienzos

Existen tres formas de instalar y ejecutar **MorceNOX™ ASTRO** en Linux, macOS y Windows.

### 🐧 Opción 1: Paquetes nativos de Linux (Recomendado)

#### Fedora / RHEL / CentOS: A través de Fedora COPR (actualizaciones automáticas)
Para los usuarios de **Fedora**, recomendamos que activen nuestro repositorio oficial [Fedora COPR](https://copr.fedorainfracloud.org/coprs/morcenox/morcenox-astro/) (`x86_64` y `aarch64`) e instalen el programa directamente a través de `dnf` para recibir actualizaciones automáticas:

```bash
sudo dnf copr enable morcenox/morcenox-astro
sudo dnf install MorceNOX-Astro
```

#### openSUSE (Tumbleweed, Slowroll, Factory ARM, Leap 16.1, Leap 16.0, Leap 15.6) — A través de openSUSE Build Service (Actualizaciones Automáticas)

Para usuarios de openSUSE, recomendamos añadir nuestro repositorio oficial en openSUSE Build Service (OBS) (`x86_64` y `aarch64`) para recibir actualizaciones automáticas mediante `zypper`:

* **openSUSE Tumbleweed:**
  ```bash
  sudo zypper addrepo https://download.opensuse.org/repositories/home:/MorceNOX/openSUSE_Tumbleweed/home:MorceNOX.repo
  sudo zypper refresh
  sudo zypper install MorceNOX-Astro
  ```

* **openSUSE Slowroll:**
  ```bash
  sudo zypper addrepo https://download.opensuse.org/repositories/home:/MorceNOX/openSUSE_Slowroll/home:MorceNOX.repo
  sudo zypper refresh
  sudo zypper install MorceNOX-Astro
  ```

* **openSUSE Factory ARM:**
  ```bash
  sudo zypper addrepo https://download.opensuse.org/repositories/home:/MorceNOX/openSUSE_Factory_ARM/home:MorceNOX.repo
  sudo zypper refresh
  sudo zypper install MorceNOX-Astro
  ```

* **openSUSE Leap 16.0:**
  ```bash
  sudo zypper addrepo https://download.opensuse.org/repositories/home:/MorceNOX/16.0/home:MorceNOX.repo
  sudo zypper refresh
  sudo zypper install MorceNOX-Astro
  ```

* **openSUSE Leap 16.1:**
  ```bash
  sudo zypper addrepo https://download.opensuse.org/repositories/home:/MorceNOX/16.1/home:MorceNOX.repo
  sudo zypper refresh
  sudo zypper install MorceNOX-Astro
  ```

* **openSUSE Leap 15.6:**
  ```bash
  sudo zypper addrepo https://download.opensuse.org/repositories/home:/MorceNOX/15.6/home:MorceNOX.repo
  sudo zypper refresh
  sudo zypper install MorceNOX-Astro
  ```

---

#### Instalación manual de paquetes (`.rpm`, `.deb`, `.pkg.tar.zst`, `.pkg.tar.xz`)
Alternativamente, existen paquetes preconstruidos disponibles para las principales familias de distribuciones Linux. Tanto **Swiss Ephemeris** como **SQLite3** (con soporte para ICU) están incrustados de forma estática en el archivo binario, y todas las bibliotecas necesarias para su ejecución (`ncurses` y `libicu`) se resuelven automáticamente por su gestor de paquetes.

1. Vaya a la página de [Versiones](https://github.com/MorceNOX/morcenox-astro/releases) y descargue el paquete correspondiente a su distribución.
2. Instálelo utilizando el administrador de paquetes de su sistema:

##### Fedora / RHEL / CentOS (`.rpm`)

```bash
sudo dnf install ./MorceNOX-Astro-X.Y.Z-1.fc*.x86_64.rpm
```
o

```bash
sudo dnf install ./MorceNOX-Astro-X.Y.Z-1.fc*.aarch64.rpm
```

##### openSUSE (`.rpm`)

```bash
sudo zypper install --allow-unsigned-rpm ./MorceNOX-Astro-X.Y.Z-1.suse.x86_64.rpm
```
o

```bash
sudo zypper install --allow-unsigned-rpm ./MorceNOX-Astro-X.Y.Z-1.suse.aarch64.rpm
```

##### Debian / Ubuntu / Linux Mint / Pop!_OS (`.deb`)

```bash
sudo apt update
sudo apt install ./morcenox-astro_X.Y.Z_amd64.deb
```
o

```bash
sudo apt update
sudo apt install ./morcenox-astro_X.Y.Z_arm64.deb
```

##### Arch Linux / Manjaro / EndeavourOS (`.pkg.tar.zst`)

```bash
sudo pacman -U ./morcenox-astro-X.Y.Z-1-x86_64.pkg.tar.zst
```
o

```bash
sudo pacman -U ./morcenox-astro-X.Y.Z-1-aarch64.pkg.tar.xz
```

3. Inicie la aplicación desde cualquier terminal:

```bash
astro
```

> **Nota:** En la primera ejecución, `astro` crea automáticamente `$HOME/.config/MorceNOX-Astro`, configura sus archivos de configuración e inicializa la base de datos de ciudades de SQLite.

---

### 🌟 Opción 2: Publicación portátil

#### Linux (`.tar.gz` — Sin instalación)

Úselo si prefiere ejecutar la aplicación desde una carpeta independiente sin necesidad de instalación a nivel del sistema (se requieren las bibliotecas de ejecución `ncurses` y `libicu` en el host).

1. Vaya a la página de [Lanzamientos](https://github.com/MorceNOX/morcenox-astro/releases).
2. Descargue la versión más reciente de `MorceNOX-Astro-vX.Y.Z-linux.tar.gz`.
3. Sáquelo a la carpeta que prefiera:

   ```bash
   tar -xzvf MorceNOX-Astro-vX.Y.Z-linux.tar.gz
   ```

4. Ejecute el lanzador:

   ```bash
   cd MorceNOX-Astro-vX.Y.Z-linux
   ./astro.sh
   ```

#### Windows (`.zip` — Sin instalación)

1. Descarga `MorceNOX-Astro-vX.Y.Z-windows-x86_64.zip` o `MorceNOX-Astro-vX.Y.Z-windows-arm64.zip` desde la página de [Lanzamientos](https://github.com/MorceNOX/morcenox-astro/releases).
2. Extrae el archivo a cualquier carpeta (p. ej. `C:\MorceNOX-Astro\`).
3. Haga doble clic en `astro.exe` o ejecuta el comando dentro de la **Terminal de Windows** (recomendado para una compatibilidad total con símbolos Unicode, colores RGB y el ratón).

#### macOS (`.tar.gz` — Apple Silicon & Intel)

1. Instala las bibliotecas de tiempo de ejecución mediante [Homebrew](https://brew.sh "Homebrew"):

   ```bash
   brew install ncurses icu4c gettext
   ```

2. Descarga `MorceNOX-Astro-vX.Y.Z-macos-arm64.tar.gz` de la página de [Lanzamientos](https://github.com/MorceNOX/morcenox-astro/releases), extrae el archivo e ejecuta:

   ```bash
   tar -xzvf MorceNOX-Astro-vX.Y.Z-macos-arm64.tar.gz
   cd MorceNOX-Astro-vX.Y.Z-macos-arm64
   ./astro.sh
   ```



---

### 🛠 Opción 3: Construir desde el código fuente

Úsela si desea personalizar el código o adaptarlo a una configuración Linux específica.

#### Requisitos previos para Linux
:
* **Fedora / RHEL:**

  ```bash
  sudo dnf install gcc make gettext ncurses-devel libicu-devel
  ```

* **openSUSE:**

  ```bash
  sudo zypper install gcc make gettext-tools ncurses-devel libicu-devel pkgconf-pkg-config
  ```

* **Ubuntu / Debian:**

  ```bash
  sudo apt-get install build-essential gettext libncurses-dev libicu-dev
  ```

* **Arch Linux:**

  ```bash
  sudo pacman -S base-devel gettext ncurses icu
  ```

#### Prerrequisitos para Compilar desde el Código Fuente (macOS y Windows)

* **macOS (Apple Silicon mediante Homebrew):**
  ```bash
  brew install ncurses icu4c gettext pkg-config
  ```
  *(Nota: Para Macs Intel antiguos, instale las dependencias equivalentes mediante [MacPorts](https://macports.org): `sudo port install ncurses icu gettext pkgconfig`)*

* **Windows (MSYS2 UCRT64):**
  ```bash
  pacman -S make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-ncurses mingw-w64-ucrt-x86_64-icu mingw-w64-ucrt-x86_64-gettext mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-imagemagick
  ```

* **Windows ARM64 (MSYS2 CLANGARM64):**
  ```bash
  pacman -S make mingw-w64-clang-aarch64-gcc mingw-w64-clang-aarch64-ncurses mingw-w64-clang-aarch64-icu mingw-w64-clang-aarch64-gettext mingw-w64-clang-aarch64-pkgconf mingw-w64-clang-aarch64-imagemagick
  ```

#### Pasos de Compilación e Instalación:

```bash
# Clonar el repositorio
git clone https://github.com/MorceNOX/morcenox-astro.git
cd morcenox-astro

# Compilar el motor y las traducciones
make -j $(nproc)

# Instalar en el sistema:
# Linux (por defecto PREFIX=/usr):
sudo make install

# macOS:
sudo make install PREFIX=/usr/local

# Windows (MSYS2 UCRT64 - sin sudo):
make install PREFIX=/ucrt64

# Windows ARM64 (MSYS2 CLANGARM64 - sin sudo):
make install PREFIX=/clangarm64
```

Luego ejecute la aplicación simplemente escribiendo: `astro`


---

### 🖥️ Integración con el Escritorio

Aunque **MorceNOX™ ASTRO** es una aplicación basada en terminal (`ncurses`), se integra perfectamente con su entorno de escritorio:

* **Paquetes del Sistema Linux (`.rpm`, `.deb`, Arch):** Instala automáticamente el acceso directo de la aplicación y el icono en `/usr/share/applications` y `/usr/share/icons`, haciendo que **MorceNOX Astro** sea buscable de inmediato desde el menú de aplicaciones de su entorno gráfico (GNOME, KDE, XFCE, etc.).

* **Versión Portátil Linux (`.tar.gz`):** En la primera ejecución de `./astro.sh`, el lanzador registra automáticamente un acceso directo e icono locales en `~/.local/share/applications` apuntando a su carpeta extraída, sin requerir privilegios de `root`.

* **macOS:** En la primera ejecución de `./astro.sh` (o mediante `make install`), crea automáticamente un paquete nativo `MorceNOX Astro.app` con un icono `.icns` personalizado dentro de `~/Applications` (o `/Applications`), permitiendo buscarlo desde **Spotlight**, **Finder** o fijarlo en el **Dock**.

* **Windows:** El ejecutable `astro.exe` incluye un icono integrado de alta resolución y, en su primera ejecución, crea automáticamente un acceso directo de **MorceNOX Astro** en el **Menú Inicio de Windows** (`%APPDATA%\Microsoft\Windows\Start Menu\Programs`), abriéndose en **Windows Terminal** (o Símbolo del sistema) con soporte completo para UTF-8 y ratón.



## ⌨️ Uso y navegación

MorceNOX™ Astro está diseñado para ser rápido, preciso en los cálculos y, al mismo tiempo, una aplicación astrológica hermosa y fácil de utilizar. La mayoría de las operaciones requieren solo uno o dos golpes de tecla, o un clic o doble clic.

* **Menú Principal:** Utilice `teclas de flecha` para navegar y `Enter` para seleccionar una opción, o `double click` para elegir otra opción.
* **Ventana de la carta:**
    * `[M]` – Abrir el menú de acciones.
    * `[A]` – Activar/desactivar la animación.
    * `[+]` / `[-]` – Acercar / Alejar la imagen.
    * `[D]` - Visualización de los decanatos.
    * `[B]` – Visualización de términos.
    * `[H]` – Mostrar los límites de las casas.
    * `[←↓↑→] or drag and drop` – Pan.
    * `[R]` – Restablecer el zoom y el desplazamiento horizontal/vertical.
* **Submódulos:** Se acceden a ellos mediante teclas numéricas y de función (por ejemplo, `F1` para Datos, `F3` para Aspectos, `F12` para la Firdaria, `3` para las Direcciones Primarias, y muchos más). Seleccione la opción `Ayuda` para leer información sobre cualquier parte de la aplicación.

## Capturas de pantalla

Aquí hay algunas capturas de pantalla de la aplicación. Así podrá hacerse una idea de lo que puede esperar de ella. ¡Y hay muchos más módulos que explorar!

### Menú Principal
<hr>

![00-main-menu-es](https://github.com/user-attachments/assets/82e67de0-4cfe-4f74-9a2d-e9def2b7f34a)

<hr>

### La Rueda Astrológica
<hr>

![Rueda astrológica 01a](https://github.com/user-attachments/assets/a753a1a0-d826-4388-8d79-fded5e9da53d)

![01a-carta-zoomado](https://github.com/user-attachments/assets/89207c05-28d6-4252-9778-6a7b14a0aba8)

![01a-carta-zoom-casa-div-en](https://github.com/user-attachments/assets/4bed74c7-2db0-4430-a3ad-a0fd25ad7c28)

<hr>

### Tablas de Aspectos
<hr>

![10-aspectos-en](https://github.com/user-attachments/assets/f57e087c-a478-49bb-ba23-9712ed9422c4)

![10-aspectos-paralelos-en](https://github.com/user-attachments/assets/1684cdbf-fce3-401c-91fb-995b1f44d8dd)

![Las casas y sus aspectos en](https://github.com/user-attachments/assets/29b042f0-d563-460f-812f-e9acafe751b8)

<hr>

### Direcciones Primarias
<hr>

![02-direcciones-en](https://github.com/user-attachments/assets/8873b918-6861-4b89-930f-bb95382b958e)

<hr>

### Firdaria
<hr>

![04-firdaria-en](https://github.com/user-attachments/assets/e91b3015-3f8d-494c-be7b-b3732c962cf1)

<hr>

### Gráfico de Perfil Energético
<hr>

![06-energía-en](https://github.com/user-attachments/assets/0e293615-7b0a-4ac0-97d5-32678fc7cb08)

<hr>

### Gráfico del temperamento
<hr>

![08-Temperamento-en](https://github.com/user-attachments/assets/f7a9f5ae-0aa0-435e-a06a-1a2a1ba53234)

<hr>

### Interpretación del Temperamento
<hr>

![08-Interpretación del temperamento-en](https://github.com/user-attachments/assets/cc22feec-5ebb-487d-b279-703bcf4a38e3)

<hr>

### Carta de la Sizigia prenatal
<hr>

![08-syzygy-chart-es](https://github.com/user-attachments/assets/e46a46e1-144b-4274-bacb-25d8ab5d05cb)

<hr>

### Carta del Retorno Solar
<hr>

![07-solar-return-chart-es](https://github.com/user-attachments/assets/a4f984ba-f7ce-4acb-b2b6-ca80cc6c5333)

<hr>

### Confrontación de la Rádix en el Retorno Solar
<hr>

![03-retorno-del-sole-confrontación-en](https://github.com/user-attachments/assets/9c43b115-d1f2-436b-a4ef-6fabf32106f7)

<hr>

### Proyección de tránsito del Retorno Solar
<hr>

![Tránsito de regreso solar en](https://github.com/user-attachments/assets/9259b159-2e0f-4b46-951d-e1fd6f6f4230)

<hr>

### Horas Planetarias
<hr>

![07-horas-planetares-en](https://github.com/user-attachments/assets/022414d3-15bd-4ed3-891d-56acb215c72e)

<hr>

## Licencias


### 📜 Licencias de bibliotecas y recursos de terceros

#### • Swiss Ephemeris

  https://github.com/aloistr/swisseph

  GNU Affero General Public License (AGPL)

  <https://www.gnu.org/licenses/agpl-3.0.ca.html>




#### • countries-states-cities-database

  https://github.com/dr5hn/countries-states-cities-database

  Licencia ODbL-1.0

  <https://opendatacommons.org/licenses/odbl/1.0/>




#### • SQLite

  httpshttps://sqlite.org/

  Dominio Público




#### • ncurses

  https://invisible-island.net/ncurses/

  Licencia NCURSES

  <https://invisible-island.net/ncurses/ncurses-license.html>




#### • Biblioteca ICU (libicu)

  https://icu.unicode.org/

  (https://github.com/unicode-org/icu/blob/main/LICENSE)




#### • ZoneDetect

  https://github.com/BertoldVdb/ZoneDetect

  <https://github.com/BertoldVdb/ZoneDetect#BSD-3-Clause-1-ov-file>

  Copyright (c) 2018-2019, Bertold Van den Bergh

  (vandenbergh@bertold.org) Todos los derechos reservados.

<hr>


### Licencia

Este programa es software libre. Puede ser redistribuido y/o modificado bajo los términos de la **Licencia Pública General de GNU (GPL)**, tal como fue publicada por la Fundación para el Software Libre.

> Todo esto se está haciendo con el objetivo de poner en práctica lo que he aprendido sobre astrología y los cálculos asociados a ella. Por lo tanto, es posible que alguien encuentre algún error o algo inusual. En ese caso, agradecería cualquier ayuda o sugerencia que ayudara a mejorar aún más esta aplicación.

## 👤 Autor

**Amilcar Antonio Mesquita Rizk** *Copyright © 2026*

---
*Aviso de responsabilidad: Este software se proporciona “tal como está”, sin ninguna clase de garantía. Se utiliza para investigaciones astrológicas y prácticas profesionales bajo su propia discreción.*

***

