# esp32-netwatch

Monitor de disponibilidad de red y servicios embebido diseñado para operar **24/7** en un **ESP32** sin componentes externos.

Ejecuta verificaciones periódicas (*health checks*) HTTP y HTTPS de forma no bloqueante, registra latencia, estado (`UP`/`DOWN`), fallos consecutivos y métricas internas del sistema (`uptime`, `heap`, `RSSI`) por consola Serial con fecha/hora sincronizada por NTP.

> **Versión actual:** `v0.1.0` (modo *headless* por consola Serial, cero dependencias externas).  
> **Licencia:** [MIT](LICENSE)

---

## Tabla de Contenidos

1. [Características (`v0.1.0`)](#características-v010)
2. [Requisitos Previos](#requisitos-previos)
3. [Instalación y Primer Arranque (Paso a Paso)](#instalación-y-primer-arranque-paso-a-paso)
4. [Cómo Agregar tus Dispositivos y Servicios](#cómo-agregar-tus-dispositivos-y-servicios)
5. [Personalización (`config.h`)](#personalización-configh)
6. [Cómo Interpretar la Salida Serial](#cómo-interpretar-la-salida-serial)
7. [Solución de Problemas (Troubleshooting)](#solución-de-problemas-troubleshooting)
8. [Arquitectura y Estructura del Proyecto](#arquitectura-y-estructura-del-proyecto)
9. [Roadmap](#roadmap)
10. [Licencia](#licencia)

---

## Características (`v0.1.0`)

- **Operación no bloqueante 24/7:** Temporizadores basados en `millis()`, sin `delay()` largos, y **Task Watchdog Timer (TWDT)** activo.
- **WiFi resiliente:** Reconexión automática con *backoff* exponencial (de `10 s` hasta `60 s`).
- **Logs estructurados con NTP:** Niveles `INFO`, `WARN` y `ERROR` con fecha/hora sincronizada por SNTP (y fallback automático a `uptime` mientras sincroniza).
- **Health checks HTTP/HTTPS:** Sondeo secuencial por ciclo con medición de latencia en `ms`, validación del código HTTP esperado y detección de transiciones (`UP`, `DOWN`, `STILL DOWN`, `RECOVERY`).
- **Observabilidad del sistema:** Reporte periódico de `uptime`, `heap_free`, `heap_min`, `heap_max_blk`, señal WiFi (`RSSI`) y causa del último reinicio al arrancar.
- **Cero dependencias externas:** Solo utiliza librerías nativas del core `esp32` de Espressif.

---

## Requisitos Previos

### Hardware
- **Placa:** ESP32 (probado en `ESP32-D0WD-V3`, Dual Core 240 MHz, 4 MB Flash).
- **Cable USB de datos** (no uses cables que sean solo de carga).
- **Red WiFi de 2.4 GHz** (el ESP32 estándar **no soporta redes WiFi de 5 GHz**).
- **Componentes externos:** Ninguno.

### Software
1. **[Arduino IDE 2.x](https://www.arduino.cc/en/software)** instalado.
2. **Core `esp32` de Espressif** instalado en Arduino IDE:
   - Abre Arduino IDE → **File > Preferences** (*Archivo > Preferencias*).
   - En **Additional Boards Manager URLs**, agrega:
     ```text
     https://espressif.github.io/arduino-esp32/package_esp32_index.json
     ```
   - Ve a **Tools > Board > Boards Manager** (*Herramientas > Placa > Gestor de tarjetas*), busca `esp32` e instala **esp32 by Espressif Systems**.
3. **Driver USB-Serial** (solo si tu sistema no detecta el puerto COM al conectar la placa):
   - La mayoría de placas ESP32 usan chip **CP2102** (Silicon Labs) o **CH340**.

---

## Instalación y Primer Arranque (Paso a Paso)

### Paso 1: Clonar el repositorio

```bash
git clone https://github.com/ManuelMartinezO/esp32-netwatch.git
cd esp32-netwatch
```

### Paso 2: Crear el archivo de credenciales (`secrets.h`)

El proyecto incluye una plantilla en `esp32_netwatch/secrets.example.h`. Debes copiarla como `esp32_netwatch/secrets.h`:

- **Windows (PowerShell):**
  ```powershell
  Copy-Item esp32_netwatch\secrets.example.h esp32_netwatch\secrets.h
  ```
- **Linux / macOS:**
  ```bash
  cp esp32_netwatch/secrets.example.h esp32_netwatch/secrets.h
  ```

Abre `esp32_netwatch/secrets.h` y reemplaza los valores por los de tu red WiFi **2.4 GHz**:

```cpp
#pragma once

constexpr const char* WIFI_SSID = "NombreDeTuRedWiFi";
constexpr const char* WIFI_PASSWORD = "TuPasswordWiFi";
```

> **Seguridad:** `esp32_netwatch/secrets.h` está incluido en `.gitignore` para evitar que tus credenciales se suban por accidente a Git.

### Paso 3: Abrir el proyecto en Arduino IDE

Abre el archivo principal del sketch:

```text
esp32_netwatch/esp32_netwatch.ino
```

> **Importante:** En Arduino IDE, la carpeta contenedora debe llamarse exactamente `esp32_netwatch` (igual que el archivo `.ino`). No saques `esp32_netwatch.ino` de su carpeta ni muevas `src/`.

### Paso 4: Configurar la placa y el puerto

Conecta el ESP32 por USB y selecciona estos valores en el menú **Tools** (*Herramientas*):

| Parámetro | Valor |
| :--- | :--- |
| **Board** | `ESP32 Dev Module` |
| **Port** | Tu puerto serie (ej. `COM3` en Windows, `/dev/ttyUSB0` en Linux, `/dev/cu.usbserial-*` en macOS) |
| **CPU Frequency** | `240MHz (WiFi/BT)` |
| **Flash Size** | `4MB (32Mb)` |

### Paso 5: Compilar y subir el firmware

1. Haz clic en **Verify** (✓) para comprobar que todo compila sin errores.
2. Haz clic en **Upload** (→) para flashear el ESP32.
   - *Nota:* Si la consola de Arduino se queda en `Connecting........_____`, mantén presionado el botón **`BOOT`** del ESP32 durante 1-2 segundos hasta que empiece la escritura.

### Paso 6: Verificar el funcionamiento en el Monitor Serial

1. Abre **Tools > Serial Monitor** (*Ctrl + Shift + M*).
2. Configura la velocidad en **`115200 baud`**.
3. Presiona el botón **`EN` / `RST`** del ESP32 si quieres ver los logs desde el arranque.

En unos segundos deberías ver la conexión al WiFi, la sincronización horaria NTP y el primer ciclo de monitoreo sobre los 3 targets de prueba incluidos por defecto (`Google`, `Cloudflare`, `Example`).

---

## Cómo Agregar tus Dispositivos y Servicios

En `v0.1.0`, los servicios y dispositivos que quieres monitorear se definen en el arreglo `MONITOR_TARGETS` dentro de [`esp32_netwatch/config.h`](esp32_netwatch/config.h).

> **Recomendado para pruebas locales (`config.local.h`):** Si quieres agregar dispositivos de tu red local o acortar intervalos sin modificar archivos versionados en Git, copia `esp32_netwatch/config.local.example.h` a `esp32_netwatch/config.local.h`. Si ese archivo existe, `config.h` lo carga automáticamente y al arrancar verás `(config=local)` en el Monitor Serial. `config.local.h` está ignorado en `.gitignore`.

### Formato de cada entrada

Cada target tiene 3 campos:

```cpp
{ "Nombre", "URL_completa", codigo_HTTP_esperado }
```

| Campo | Tipo | Descripción |
| :--- | :--- | :--- |
| **Nombre** | `const char*` | Etiqueta corta que aparecerá en los logs (ej. `"Router"`, `"NAS"`, `"API Prod"`). |
| **URL** | `const char*` | Dirección completa con esquema **`http://`** o **`https://`** (puede ser dominio, IP local y/o puerto). |
| **Código HTTP esperado** | `uint16_t` | Código HTTP que consideras saludable (normalmente `200`). Si responde otro código, se marca como `DOWN`. |

### Ejemplo práctico de `MONITOR_TARGETS`

Edita `esp32_netwatch/config.h` y reemplaza o amplía la lista con tus propios servicios:

```cpp
constexpr MonitorTargetConfig MONITOR_TARGETS[] = {
  // Servicios externos (verifican salida a Internet y APIs)
  {"Google",        "https://www.google.com",              200},
  {"GitHub API",    "https://api.github.com",              200},

  // Dispositivos y servicios de tu red local (LAN)
  {"Router",        "http://192.168.1.1",                  200},
  {"HomeAssistant", "http://192.168.1.50:8123",            200},
  {"NAS",           "http://192.168.1.100:5000",           200},
  {"Servidor Web",  "http://192.168.1.20:8080/health",     200},

  // Descomenta esta línea si quieres probar la detección de caídas (IP no ruteable RFC 5737):
  // {"TestDown",   "http://192.0.2.1",                    200},
};
```

Después de guardar `config.h`, vuelve a hacer **Upload** desde Arduino IDE para aplicar los cambios en el ESP32.

### Consejos y límites actuales (`v0.1.0`)

- **Máximo de targets:** Hasta **16 targets** simultáneos en RAM (definido por `kMaxTargets` en `monitor_engine.h`).
- **Solo HTTP y HTTPS en `v0.1.0`:** Cualquier dispositivo o servicio que exponga una interfaz web, panel de administración o endpoint REST puede monitorearse hoy. Dispositivos que **no** tienen puerto HTTP/HTTPS (como impresoras o sensores que solo responden a ping) tendrán soporte vía **ICMP Ping en `v0.2.0`**.
- **¿Qué código HTTP poner si mi router o app redirige?**  
  El cliente HTTP sigue redirecciones estrictas automáticamente. Si un dispositivo local devuelve `401` (requiere login) o `403` en su ruta raíz, puedes ver el código exacto en el log (`code=401, reason=unexpected_status`) y colocar `401` como `expectedStatus` si solo te interesa confirmar que el servicio está vivo.
- **Certificados HTTPS:** En `v0.1.0`, las sondas HTTPS usan `WiFiClientSecure::setInsecure()` para mantener bajo el consumo de Flash/RAM y permitir dispositivos locales con certificados autofirmados.

---

## Personalización (`config.h`)

Además de los targets, en [`esp32_netwatch/config.h`](esp32_netwatch/config.h) puedes ajustar los tiempos y la zona horaria:

| Parámetro | Valor por defecto | Descripción |
| :--- | :--- | :--- |
| `SERIAL_BAUD_RATE` | `115200` | Velocidad de la consola Serial. |
| `WDT_TIMEOUT_SECONDS` | `30` | Tiempo límite del Watchdog (en segundos) antes de reiniciar automáticamente si el sistema se congela. |
| `CHECK_INTERVAL_MS` | `30000` (`30 s`) | Intervalo entre ciclos completos de monitoreo. |
| `HTTP_TIMEOUT_MS` | `5000` (`5 s`) | Tiempo máximo de espera por cada petición HTTP/HTTPS. |
| `METRICS_INTERVAL_MS` | `60000` (`60 s`) | Frecuencia del reporte de métricas internas del ESP32. |
| `WIFI_RECONNECT_INTERVAL_MS` | `10000` (`10 s`) | Tiempo base de espera antes de reintentar conexión WiFi (escala con *backoff* hasta `60 s`). |
| `NTP_SERVER_PRIMARY` | `"pool.ntp.org"` | Servidor NTP primario. |
| `NTP_SERVER_SECONDARY` | `"time.nist.gov"` | Servidor NTP secundario. |
| `NTP_GMT_OFFSET_SEC` | `0` | Desfase horario respecto a UTC en segundos. |
| `NTP_DAYLIGHT_OFFSET_SEC` | `0` | Ajuste de horario de verano en segundos (`3600` si aplica). |

### Ejemplos de zona horaria (`NTP_GMT_OFFSET_SEC`)

```cpp
constexpr long NTP_GMT_OFFSET_SEC = -4 * 3600; // UTC-4 (Rep. Dominicana, Venezuela, Bolivia, Chile invierno)
// constexpr long NTP_GMT_OFFSET_SEC = -5 * 3600; // UTC-5 (Colombia, Perú, Ecuador, México Este, EST)
// constexpr long NTP_GMT_OFFSET_SEC = -6 * 3600; // UTC-6 (México Centro, Centroamérica)
// constexpr long NTP_GMT_OFFSET_SEC = -3 * 3600; // UTC-3 (Argentina, Uruguay, Brasil Este)
// constexpr long NTP_GMT_OFFSET_SEC =  1 * 3600; // UTC+1 (España peninsular invierno)
```

---

## Cómo Interpretar la Salida Serial

### Ejemplo de log completo (arranque, ciclo normal, caída y recuperación)

```text
[UP 00:00:00.215] [INFO] [APP] Booting esp32-netwatch v0.1.0
[UP 00:00:00.218] [INFO] [APP] Reset reason: POWERON | CPU: 240 MHz | Flash: 4 MB
[UP 00:00:00.221] [INFO] [WDT] Task Watchdog active (timeout=30s)
[UP 00:00:00.224] [INFO] [WIFI] Connecting to SSID 'MiRed' (attempt #1)
[UP 00:00:00.229] [INFO] [MON] Monitor initialized: 3 target(s), interval=30s, timeout=5000ms
[UP 00:00:02.410] [INFO] [WIFI] Connected to 'MiRed' | IP=192.168.1.50 | GW=192.168.1.1 | RSSI=-54dBm | reconnects=0
[UP 00:00:02.415] [INFO] [NTP] SNTP started (primary=pool.ntp.org, secondary=time.nist.gov, gmt_offset=-14400s, dst=0s)
[2026-11-30 21:00:04] [INFO] [NTP] Time synchronized (epoch=1796072404)
[2026-11-30 21:00:05] [INFO] [MON] Google -> UP (HTTP 200, 412ms)
[2026-11-30 21:00:06] [INFO] [MON] Cloudflare -> UP (HTTP 200, 295ms)
[2026-11-30 21:00:06] [INFO] [MON] Router -> UP (HTTP 200, 18ms)
[2026-11-30 21:00:06] [INFO] [MON] --- Cycle #1 summary (3/3 UP) ---
[2026-11-30 21:00:06] [INFO] [MON]   Google       | UP      | code= 200 | latency= 412ms | fails=0
[2026-11-30 21:00:06] [INFO] [MON]   Cloudflare   | UP      | code= 200 | latency= 295ms | fails=0
[2026-11-30 21:00:06] [INFO] [MON]   Router       | UP      | code= 200 | latency=  18ms | fails=0
[2026-11-30 21:00:36] [ERROR] [MON] DOWN: Router (code=-1, reason=connection_refused, 24ms, fails=1)
[2026-11-30 21:01:00] [INFO] [SYS] uptime=0d 00:01:00 heap_free=221480B heap_min=185320B heap_max_blk=110580B rssi=-54dBm
[2026-11-30 21:01:06] [WARN] [MON] STILL DOWN: Router (code=-1, reason=connection_refused, 21ms, fails=2)
[2026-11-30 21:01:36] [INFO] [MON] RECOVERY: Router is UP (HTTP 200, 19ms, after 2 fails)
```

### Guía rápida de eventos y métricas

| Elemento | Significado |
| :--- | :--- |
| `[UP 00:00:02.410]` | Tiempo desde el encendido (se usa automáticamente antes de sincronizar la hora por NTP). |
| `[2026-11-30 21:00:04]` | Fecha y hora real sincronizada por NTP. |
| `Target -> UP` | Primera verificación exitosa del target tras el arranque. |
| `DOWN:` (`ERROR`) | El target acaba de caerse (falló la conexión, venció el timeout o devolvió un código HTTP distinto al esperado). |
| `STILL DOWN:` (`WARN`) | El target sigue caído en ciclos consecutivos; incrementa `fails`. |
| `RECOVERY:` (`INFO`) | El target volvió a responder correctamente después de una caída. |
| `heap_free` / `heap_min` | Memoria RAM libre actual y mínimo histórico alcanzado (útil para detectar fugas de memoria en operación 24/7). |
| `heap_max_blk` | Bloque contiguo más grande disponible en RAM (mide fragmentación del heap). |
| `rssi` | Intensidad de señal WiFi en `dBm` (ej. `-50 dBm` excelente, `-70 dBm` aceptable, `< -80 dBm` señal débil). |

---

## Solución de Problemas (Troubleshooting)

| Problema | Causa probable | Solución |
| :--- | :--- | :--- |
| `fatal error: secrets.h: No such file or directory` | No creaste `secrets.h` a partir de la plantilla. | Copia `esp32_netwatch/secrets.example.h` a `esp32_netwatch/secrets.h` y completa tus credenciales WiFi. |
| El ESP32 no logra conectarse al WiFi | Red de 5 GHz o credenciales incorrectas. | Verifica que el SSID sea de **2.4 GHz** y revisa mayúsculas/minúsculas en `WIFI_SSID` y `WIFI_PASSWORD`. |
| Aparecen caracteres ilegibles en el Monitor Serial | Velocidad incorrecta en la consola. | Cambia el selector del Monitor Serial a **`115200 baud`**. |
| Un dispositivo marca `DOWN` con `reason=unexpected_status` | El servicio respondió, pero con un código HTTP distinto a `expectedStatus` (ej. `301`, `401` o `403`). | Revisa el campo `code=` en el log. Si ese código es normal para tu servicio, actualiza el tercer valor en `MONITOR_TARGETS`. |
| Un dispositivo marca `DOWN` con `reason=read_timeout` o `connection_refused` | El servicio tardó más de `HTTP_TIMEOUT_MS`, la IP/puerto es incorrecto o el firewall bloquea peticiones desde la LAN. | Confirma la URL desde un navegador en la misma red WiFi o aumenta `HTTP_TIMEOUT_MS` en `config.h`. |
| Arduino IDE no muestra el puerto COM | Cable USB solo de carga o falta driver USB-Serial. | Prueba otro cable USB de datos e instala el driver **CP2102** o **CH340** según tu placa ESP32. |
| Error `Failed to connect to ESP32` al subir | La placa no entró en modo bootloader. | Mantén presionado el botón **`BOOT`** mientras aparece `Connecting...` en Arduino IDE y suéltalo al iniciar la carga. |

---

## Arquitectura y Estructura del Proyecto

```mermaid
flowchart TD
    INO["esp32_netwatch.ino (Orquestación mínima)"]
    CFG["config.h & secrets.h"]

    subgraph SRC["src/ (Módulos Core v0.1.0)"]
        CORE["core/<br/>Logger NTP · Métricas · Watchdog"]
        NET["network/<br/>WiFi Manager · NTP Sync"]
        MON["monitor/<br/>HTTP/HTTPS Checker · Monitor Engine"]
    end

    subgraph FUTURE["Extensiones Planificadas (v0.2.0 / v1.0.0)"]
        STO["storage/<br/>LittleFS"]
        NOT["notifier/<br/>Telegram / Discord"]
        SRV["server/<br/>API REST / Dashboard"]
    end

    CFG --> INO
    INO --> CORE
    INO --> NET
    INO --> MON
    MON --> NET
    MON --> CORE
    MON -.-> STO
    MON -.-> NOT
    STO -.-> SRV
```

```text
esp32-netwatch/
├── docs/
│   └── architecture.md              # Diseño modular, máquinas de estados y plan de expansión
├── esp32_netwatch/
│   ├── esp32_netwatch.ino           # Orquestación mínima (setup/loop)
│   ├── config.h                     # Targets, intervalos, timeouts y configuración NTP
│   ├── config.local.example.h       # Plantilla opcional para pruebas/dispositivos locales
│   ├── config.local.h               # Overrides locales opcionales (ignorado en Git)
│   ├── secrets.example.h            # Plantilla sin credenciales
│   ├── secrets.h                    # Credenciales reales (ignorado en Git)
│   └── src/
│       ├── core/
│       │   ├── logger.h / .cpp          # Logger estructurado con timestamp NTP
│       │   ├── system_metrics.h / .cpp  # Uptime, heap libre/mínimo y RSSI
│       │   └── watchdog.h / .cpp        # Wrapper de Task Watchdog Timer (TWDT)
│       ├── network/
│       │   ├── wifi_manager.h / .cpp    # Conexión WiFi y reconexión con backoff
│       │   └── ntp_sync.h / .cpp        # Sincronización horaria SNTP/NTP
│       └── monitor/
│           ├── monitor_types.h          # Estructuras de targets y estado en RAM
│           ├── http_checker.h / .cpp    # Sondas HTTP/HTTPS con medición de latencia
│           └── monitor_engine.h / .cpp  # Motor de ciclos, transiciones y resumen
├── .gitignore
├── CHANGELOG.md
├── LICENSE
└── README.md
```

Para detalles completos de diseño, máquinas de estados y plan de expansión, consulta [docs/architecture.md](docs/architecture.md).

---

## Roadmap

- [x] **Fase 0 — Arranque:** Estructura base modular, documentación, licencia y flujo Git.
- [x] **Fase 1 — `v0.1.0` (Core por Consola):** WiFi con reconexión automática, NTP, health checks HTTP/HTTPS, estado en RAM, logs estructurados, métricas de sistema y Watchdog.
- [ ] **Fase 2 — `v0.2.0` (Alertas y Persistencia):** Notificaciones por Webhook (Telegram/Discord), soporte ICMP Ping y persistencia circular en `LittleFS`.
- [ ] **Fase 3 — `v1.0.0` (Interfaces y CI):** API REST (`/api/v1/...`) con autenticación por API Key, dashboard ligero opcional y CI con `arduino-cli`.

---

## Licencia

Este proyecto está distribuido bajo la licencia [MIT](LICENSE).
