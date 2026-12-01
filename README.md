# esp32-netwatch

Monitor de disponibilidad de red y servicios embebido diseñado para operar **24/7** en un **ESP32** sin componentes externos.

---

## Problema y Solución

Servicios locales o remotos (conexión a internet, router, NAS, APIs, sitios web) pueden caerse sin previo aviso hasta afectar una operación crítica.

**`esp32-netwatch`** ejecuta verificaciones periódicas de disponibilidad (health checks) de forma no bloqueante sobre un ESP32, registrando latencia, estado (`UP`/`DOWN`), conteo de fallos consecutivos y métricas internas del sistema (`uptime`, `heap` libre, `RSSI`).

Su arquitectura modular en C/C++ opera en **modo headless por consola Serial en `v0.1.0`** y está diseñada para incorporar alertas externas, persistencia local e interfaces web en versiones posteriores sin reescribir el núcleo.

---

## Características (`v0.1.0`)

- **Operación no bloqueante 24/7:** Temporizadores basados en `millis()`, sin `delay()` largos, y **Task Watchdog Timer (TWDT)** activo.
- **Gestión WiFi resiliente:** Máquina de estados con reconexión automática y *backoff* exponencial (de `10 s` hasta `60 s`).
- **Logs estructurados con NTP:** Niveles `INFO`, `WARN` y `ERROR` con fecha/hora sincronizada por SNTP (y fallback automático a `uptime` mientras sincroniza).
- **Health checks HTTP/HTTPS:** Sondeo secuencial por ciclo con medición de latencia en `ms`, validación de código HTTP esperado, detección de transiciones (`UP`, `DOWN`, `STILL DOWN`, `RECOVERY`) y resumen periódico por consola.
- **Observabilidad del sistema:** Reporte periódico de `uptime`, `heap_free`, `heap_min`, `heap_max_blk`, señal WiFi (`RSSI`) y causa del último reinicio al arrancar.
- **Cero dependencias externas:** Utiliza exclusivamente librerías nativas del core `esp32` de Espressif.

---

## Arquitectura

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

Para detalles completos de diseño, máquinas de estados y plan de expansión, consulta [docs/architecture.md](docs/architecture.md).

---

## Hardware y Entorno

- **MCU:** `ESP32-D0WD-V3` (Dual Core, 240 MHz, 4 MB Flash, WiFi/BLE)
- **Componentes externos:** Ninguno (solo placa ESP32 + alimentación USB)
- **IDE / Toolchain:** Arduino IDE (core `esp32` de Espressif)

### Ajustes de placa en Arduino IDE

| Parámetro | Valor |
| :--- | :--- |
| **Board** | `ESP32 Dev Module` |
| **CPU Frequency** | `240MHz (WiFi/BT)` |
| **Flash Size** | `4MB (32Mb)` |
| **Monitor Serial** | `115200 baud` |

---

## Estructura del Proyecto

```text
esp32-netwatch/
├── docs/
│   └── architecture.md              # Diseño modular, máquinas de estados y plan de expansión
├── esp32_netwatch/
│   ├── esp32_netwatch.ino           # Orquestación mínima (setup/loop)
│   ├── config.h                     # Targets iniciales, intervalos, timeouts y NTP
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

---

## Configuración Inicial (Setup)

1. **Clonar el repositorio:**
   ```bash
   git clone https://github.com/ManuelMartinezO/esp32-netwatch.git
   cd esp32-netwatch
   ```

2. **Configurar credenciales locales:**
   Copia la plantilla `esp32_netwatch/secrets.example.h` a `esp32_netwatch/secrets.h` y completa tus credenciales WiFi:
   ```bash
   cp esp32_netwatch/secrets.example.h esp32_netwatch/secrets.h
   ```
   > `secrets.h` está incluido en `.gitignore` y nunca debe subirse al repositorio.

3. **Ajustar parámetros de monitoreo:**
   Edita `esp32_netwatch/config.h` para definir tu zona horaria NTP (`NTP_GMT_OFFSET_SEC`), intervalos de sondeo, timeouts y la lista `MONITOR_TARGETS`.

4. **Compilar y flashear:**
   Abre `esp32_netwatch/esp32_netwatch.ino` en Arduino IDE, selecciona los ajustes de placa indicados arriba y sube el firmware. Abre el Monitor Serial a `115200 baud`.

---

## Ejemplo de Salida por Consola Serial

```text
[UP 00:00:00.215] [INFO] [APP] Booting esp32-netwatch v0.1.0
[UP 00:00:00.218] [INFO] [APP] Reset reason: POWERON | CPU: 240 MHz | Flash: 4 MB
[UP 00:00:00.221] [INFO] [WDT] Task Watchdog active (timeout=30s)
[UP 00:00:00.224] [INFO] [WIFI] Connecting to SSID 'MiRed' (attempt #1)
[UP 00:00:00.229] [INFO] [MON] Monitor initialized: 3 target(s), interval=30s, timeout=5000ms
[UP 00:00:02.410] [INFO] [WIFI] Connected to 'MiRed' | IP=192.168.1.50 | GW=192.168.1.1 | RSSI=-54dBm | reconnects=0
[UP 00:00:02.415] [INFO] [NTP] SNTP started (primary=pool.ntp.org, secondary=time.nist.gov, gmt_offset=0s, dst=0s)
[2026-11-30 21:00:04] [INFO] [NTP] Time synchronized (epoch=1796072404)
[2026-11-30 21:00:05] [INFO] [MON] Google -> UP (HTTP 200, 412ms)
[2026-11-30 21:00:06] [INFO] [MON] Cloudflare -> UP (HTTP 200, 295ms)
[2026-11-30 21:00:06] [INFO] [MON] Example -> UP (HTTP 200, 184ms)
[2026-11-30 21:00:06] [INFO] [MON] --- Cycle #1 summary (3/3 UP) ---
[2026-11-30 21:00:06] [INFO] [MON]   Google       | UP      | code= 200 | latency= 412ms | fails=0
[2026-11-30 21:00:06] [INFO] [MON]   Cloudflare   | UP      | code= 200 | latency= 295ms | fails=0
[2026-11-30 21:00:06] [INFO] [MON]   Example      | UP      | code= 200 | latency= 184ms | fails=0
[2026-11-30 21:01:00] [INFO] [SYS] uptime=0d 00:01:00 heap_free=221480B heap_min=185320B heap_max_blk=110580B rssi=-54dBm
```

---

## Roadmap

- [x] **Fase 0 — Arranque:** Estructura base modular, documentación, licencia y flujo Git.
- [x] **Fase 1 — `v0.1.0` (Core por Consola):** WiFi con reconexión automática, NTP, health checks HTTP/HTTPS, estado en RAM, logs estructurados, métricas de sistema y Watchdog.
- [ ] **Fase 2 — `v0.2.0` (Alertas y Persistencia):** Notificaciones por Webhook (Telegram/Discord), soporte ICMP Ping y persistencia circular en `LittleFS`.
- [ ] **Fase 3 — `v1.0.0` (Interfaces y CI):** API REST (`/api/v1/...`) con autenticación por API Key, dashboard ligero opcional y CI con `arduino-cli`.

---

## Licencia

Este proyecto está distribuido bajo la licencia [MIT](LICENSE).
