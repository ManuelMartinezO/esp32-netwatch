# Arquitectura de `esp32-netwatch`

Este documento describe el diseño modular, las máquinas de estados, los principios de operación embebida y el plan de expansión de **`esp32-netwatch`**.

---

## 1. Principios de Diseño

1. **Separación estricta de responsabilidades:**
   - `esp32_netwatch.ino` actúa únicamente como punto de entrada y orquestación mínima (`setup()` y `loop()`).
   - Toda la lógica reside en módulos C/C++ bajo el namespace `netwatch::` dentro de `esp32_netwatch/src/`.
2. **Operación no bloqueante 24/7:**
   - Sin `delay()` largos en el bucle principal.
   - Planificación basada en temporizadores no bloqueantes (`millis()`) y preparada para tareas FreeRTOS en versiones futuras.
   - Reconexión automática ante pérdida de WiFi y **Task Watchdog Timer (TWDT)** activo (`30 s` por defecto) para recuperación ante bloqueos inesperados.
3. **Dependencias mínimas en `v0.1.0`:**
   - Uso exclusivo de librerías nativas del core ESP32 de Espressif (`WiFi`, `HTTPClient`, `WiFiClientSecure`, `time.h`, `esp_timer.h`, `esp_task_wdt.h`).
4. **Estabilidad de memoria:**
   - Estructuras estáticas en RAM para estado de targets y buffers de formateo de tamaño fijo, evitando fragmentación del heap en ejecución continua.
5. **Seguridad básica:**
   - Credenciales aisladas en `secrets.h` (ignorado en Git) y documentadas mediante `secrets.example.h`.

---

## 2. Módulos del Núcleo (`v0.1.0`)

```mermaid
flowchart LR
    MAIN["esp32_netwatch.ino"]

    subgraph CORE["src/core/"]
        LOG["logger.{h,cpp}<br/>INFO/WARN/ERROR + NTP"]
        SYS["system_metrics.{h,cpp}<br/>uptime, heap, RSSI"]
        WDT["watchdog.{h,cpp}<br/>TWDT wrapper"]
    end

    subgraph NET["src/network/"]
        WIFI["wifi_manager.{h,cpp}<br/>STA + backoff"]
        NTP["ntp_sync.{h,cpp}<br/>SNTP time sync"]
    end

    subgraph MON["src/monitor/"]
        ENG["monitor_engine.{h,cpp}<br/>FSM + estado RAM"]
        CHK["http_checker.{h,cpp}<br/>HTTP/HTTPS probes"]
        TYP["monitor_types.h<br/>TargetConfig & State"]
    end

    MAIN --> CORE
    MAIN --> NET
    MAIN --> MON
    NET --> LOG
    ENG --> LOG
    ENG --> CHK
    CHK --> WDT
    ENG --> TYP
    CHK --> TYP
```

### `src/core/`
- **`logger.{h,cpp}` (`netwatch::logger`):** Salida estructurada por Serial (`[timestamp] [LEVEL] [TAG] message`) con niveles `INFO`, `WARN` y `ERROR`. Usa fecha/hora sincronizada por NTP cuando `time() >= 1700000000` y recurre a `uptime` monotónico de 64 bits (`esp_timer_get_time()`) antes de sincronizar.
- **`system_metrics.{h,cpp}` (`netwatch::metrics`):** Recolección y reporte periódico de `uptime`, `heap_free`, `heap_min`, `heap_max_blk`, calidad de señal WiFi (`RSSI`) y causa del último reinicio (`esp_reset_reason()`).
- **`watchdog.{h,cpp}` (`netwatch::watchdog`):** Inicialización, reconfiguración compatible con ESP-IDF v4 y v5, suscripción de `loopTask` y alimentación segura (`feed()`).

### `src/network/`
- **`wifi_manager.{h,cpp}` (`netwatch::wifi`):** Máquina de estados (`Disabled`, `Connecting`, `Connected`, `Disconnected`) en modo `WIFI_STA` sin persistencia en flash ni sleep WiFi. Implementa timeout de intento (`15 s`) y *backoff* exponencial no bloqueante desde `WIFI_RECONNECT_INTERVAL_MS` (`10 s`) hasta `60 s`, reiniciando el backoff al reconectar.
- **`ntp_sync.{h,cpp}` (`netwatch::ntp`):** Inicia `configTime()` una vez establecida la conexión WiFi y monitorea la transición a hora válida sin bloquear el bucle principal.

### `src/monitor/`
- **`monitor_types.h`:** Define `TargetConfig`, `TargetStatus` (`Unknown`, `Up`, `Down`), `ProbeResult` y `TargetRuntimeState`.
- **`http_checker.{h,cpp}`:** Ejecuta sondas HTTP y HTTPS (`HTTPClient` + `WiFiClient` / `WiFiClientSecure`) con medición de latencia en `ms`, validación de código HTTP esperado, mapeo de errores de cliente y alimentación del Watchdog antes y después de cada sonda.
  - *Nota TLS en `v0.1.0`:* `WiFiClientSecure::setInsecure()` se utiliza deliberadamente para minimizar uso de Flash/RAM en esta primera versión; la verificación de certificados raíz (CA bundle) queda prevista para fases posteriores.
- **`monitor_engine.{h,cpp}` (`netwatch::monitor`):** Máquina de estados (`Disabled`, `WaitingForWifi`, `GraceWait`, `Checking`, `Idle`) que pausa sondeos ante pérdida de WiFi, aplica una ventana de estabilización (`2 s`) al reconectar, espacia sondas (`250 ms` entre targets), detecta transiciones (`UP`, `DOWN`, `STILL DOWN`, `RECOVERY`) y emite un resumen tabular al finalizar cada ciclo.

---

## 3. Gestión de Datos y Configuración

- **`config.h`:** Parámetros de operación versionables (`APP_VERSION`, `SERIAL_BAUD_RATE`, `WDT_TIMEOUT_SECONDS`, intervalos, timeouts, servidores/zona horaria NTP y arreglo `MONITOR_TARGETS`).
- **`secrets.h`:** Credenciales sensibles (`WIFI_SSID`, `WIFI_PASSWORD`, y futuros tokens de webhooks o API keys). Excluido de Git.
- **Estado en tiempo de ejecución (`v0.1.0`):** Arreglo estático `gStates[kMaxTargets]` (`kMaxTargets = 16`) en RAM sin asignaciones dinámicas.

---

## 4. Plan de Expansión (Módulos Enchufables)

La arquitectura desacopla el motor de monitoreo de los consumidores de eventos para añadir capacidades sin modificar el núcleo:

- **`src/storage/` (`v0.2.0`):** Persistencia en `LittleFS` para configuración editable y buffer circular de historial de eventos/caídas.
- **`src/notifier/` (`v0.2.0`):** Envío de alertas puntuales ante cambios de estado (`UP -> DOWN`, `DOWN -> UP`) vía Webhooks (Telegram / Discord).
- **`src/monitor/` (`v0.2.0`):** Extensión del motor para soportar sondas **ICMP Ping** además de HTTP/HTTPS y verificación TLS opcional por bundle CA.
- **`src/server/` + `data/` (`v1.0.0`, opcional):** API REST (`/api/v1/...`) protegida por API Key y dashboard web ligero servido desde flash.
