# Arquitectura de `esp32-netwatch`

Este documento describe el diseño modular, los principios de operación embebida y el plan de expansión de **`esp32-netwatch`**.

---

## 1. Principios de Diseño

1. **Separación estricta de responsabilidades:**
   - `esp32_netwatch.ino` actúa únicamente como punto de entrada y orquestación mínima (`setup()` y `loop()`).
   - Toda la lógica reside en módulos C/C++ dentro de `esp32_netwatch/src/`.
2. **Operación no bloqueante 24/7:**
   - Sin `delay()` largos en el bucle principal.
   - Planificación basada en temporizadores no bloqueantes (`millis()`) y preparada para tareas FreeRTOS cuando sea necesario.
   - Reconexión automática ante pérdida de WiFi y **Task Watchdog Timer (TWDT)** activo para recuperación ante bloqueos inesperados.
3. **Dependencias mínimas en `v0.1.0`:**
   - Uso exclusivo de librerías nativas del core ESP32 de Espressif (`WiFi`, `HTTPClient`, `WiFiClientSecure`, `time.h`, `esp_task_wdt.h`).
4. **Seguridad básica:**
   - Credenciales aisladas en `secrets.h` (ignorado en Git) y documentadas mediante `secrets.example.h`.

---

## 2. Módulos del Núcleo (`v0.1.0`)

```mermaid
flowchart LR
    MAIN["esp32_netwatch.ino"]

    subgraph CORE["src/core/"]
        LOG["Logger (INFO/WARN/ERROR + NTP)"]
        SYS["System Metrics (uptime, heap, RSSI)"]
        WDT["Watchdog Wrapper"]
    end

    subgraph NET["src/network/"]
        WIFI["WiFi Manager (auto-reconnect)"]
        NTP["NTP Time Sync"]
    end

    subgraph MON["src/monitor/"]
        CHK["HTTP/HTTPS Health Checker"]
        REG["Target State Store (RAM)"]
    end

    MAIN --> CORE
    MAIN --> NET
    MAIN --> MON
    NET --> LOG
    MON --> LOG
    MON --> WIFI
    CHK --> REG
```

### `src/core/`
- **Logger estructurado:** Salida consistente por Serial con timestamp sincronizado por NTP (con fallback a `uptime` si NTP aún no sincroniza) y niveles `INFO`, `WARN`, `ERROR`.
- **Métricas del sistema:** Recolección periódica de `uptime`, memoria `heap` libre y calidad de señal WiFi (`RSSI`).
- **Watchdog:** Inicialización y alimentación segura del Watchdog del ESP32.

### `src/network/`
- **Gestión WiFi:** Conexión inicial y máquina de estados para reconexión automática con backoff no bloqueante.
- **Sincronización NTP:** Configuración de servidores NTP y zona horaria para sellado temporal de eventos.

### `src/monitor/`
- **Motor de Health Checks:** Ejecución periódica de sondas HTTP/HTTPS con medición de latencia en milisegundos y validación de códigos de respuesta.
- **Estado en RAM:** Registro por target de estado actual (`UP`/`DOWN`), última latencia, código HTTP y conteo de fallos consecutivos, más resumen periódico por consola.

---

## 3. Gestión de Datos y Configuración

- **`config.h`:** Parámetros de operación versionables (intervalos de sondeo, timeouts, servidores NTP, lista inicial de targets).
- **`secrets.h`:** Credenciales sensibles (SSID, password WiFi, futuros tokens de webhooks o API keys). Excluido de Git.
- **Estado en tiempo de ejecución (`v0.1.0`):** Estructuras estáticas en RAM para evitar fragmentación del heap.

---

## 4. Plan de Expansión (Módulos Enchufables)

La arquitectura desacopla el motor de monitoreo de los consumidores de eventos para añadir capacidades sin modificar el núcleo:

- **`src/storage/` (`v0.2.0`):** Persistencia en `LittleFS` para configuración editable y buffer circular de historial de eventos/caídas.
- **`src/notifier/` (`v0.2.0`):** Envío de alertas asíncronas/puntuales ante cambios de estado (`UP -> DOWN`, `DOWN -> UP`) vía Webhooks (Telegram / Discord).
- **`src/monitor/` (`v0.2.0`):** Extensión del motor para soportar sondas **ICMP Ping** además de HTTP/HTTPS.
- **`src/server/` + `data/` (`v1.0.0`, opcional):** API REST (`/api/v1/...`) protegida por API Key y dashboard web ligero servido desde flash.
