# esp32-netwatch

Monitor de disponibilidad de red y servicios embebido diseñado para operar **24/7** en un **ESP32** sin componentes externos.

---

## Problema y Solución

Servicios locales o remotos (conexión a internet, router, NAS, APIs, sitios web) pueden caerse sin previo aviso hasta afectar una operación crítica.

**`esp32-netwatch`** ejecuta verificaciones periódicas de disponibilidad (health checks) de forma no bloqueante sobre un ESP32, registrando latencia, estado (`UP`/`DOWN`), conteo de fallos consecutivos y métricas internas del sistema (`uptime`, `heap` libre, `RSSI`).

Su arquitectura modular en C/C++ inicia en modo **headless por consola Serial (`v0.1.0`)** y está diseñada para incorporar alertas externas, persistencia local e interfaces web en versiones posteriores sin reescribir el núcleo.

---

## Arquitectura

```mermaid
flowchart TD
    INO["esp32_netwatch.ino (Orquestación mínima)"]
    CFG["config.h & secrets.h"]

    subgraph SRC["src/ (Módulos Core v0.1.0)"]
        CORE["core/<br/>Logger NTP · Métricas · Watchdog"]
        NET["network/<br/>WiFi · Reconexión · NTP"]
        MON["monitor/<br/>Health Checks HTTP/HTTPS · Estado en RAM"]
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

Para detalles completos de diseño y extensibilidad, consulta [docs/architecture.md](docs/architecture.md).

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
│   └── architecture.md          # Diseño modular y plan de expansión
├── esp32_netwatch/
│   ├── esp32_netwatch.ino       # Orquestación mínima (setup/loop)
│   ├── config.h                 # Targets iniciales, intervalos, timeouts
│   ├── secrets.example.h        # Plantilla sin credenciales
│   ├── secrets.h                # Credenciales reales (ignorado en Git)
│   └── src/
│       ├── core/                # Logger estructurado, métricas del sistema, watchdog
│       ├── network/             # Conexión WiFi, reconexión automática, NTP
│       └── monitor/             # Motor de health checks (HTTP/HTTPS)
├── .gitignore
├── CHANGELOG.md
├── LICENSE
└── README.md
```

---

## Configuración Inicial (Setup)

1. **Clonar el repositorio:**
   ```bash
   git clone https://github.com/<tu-usuario>/esp32-netwatch.git
   cd esp32-netwatch
   ```

2. **Configurar credenciales locales:**
   Copia la plantilla `esp32_netwatch/secrets.example.h` a `esp32_netwatch/secrets.h` y completa tus credenciales WiFi:
   ```bash
   cp esp32_netwatch/secrets.example.h esp32_netwatch/secrets.h
   ```
   > `secrets.h` está incluido en `.gitignore` y nunca debe subirse al repositorio.

3. **Ajustar parámetros de monitoreo:**
   Revisa `esp32_netwatch/config.h` para ajustar zona horaria NTP, intervalos de sondeo, timeouts y lista de targets.

4. **Compilar y flashear:**
   Abre `esp32_netwatch/esp32_netwatch.ino` en Arduino IDE, selecciona los ajustes de placa indicados arriba y sube el firmware. Abre el Monitor Serial a `115200 baud`.

---

## Roadmap

- **Fase 0 — Arranque:** Estructura base modular, documentación, licencia y flujo Git.
- **Fase 1 — `v0.1.0` (Core por Consola):** WiFi con reconexión automática, NTP, health checks HTTP/HTTPS, estado en RAM, logs estructurados, métricas de sistema y Watchdog.
- **Fase 2 — `v0.2.0` (Alertas y Persistencia):** Notificaciones por Webhook (Telegram/Discord), soporte ICMP Ping y persistencia circular en `LittleFS`.
- **Fase 3 — `v1.0.0` (Interfaces y CI):** API REST (`/api/v1/...`) con autenticación por API Key, dashboard ligero opcional y CI con `arduino-cli`.

---

## Licencia

Este proyecto está distribuido bajo la licencia [MIT](LICENSE).
