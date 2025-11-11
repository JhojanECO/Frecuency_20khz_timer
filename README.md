# Frecuency_20khz_timer

Este proyecto usa PlatformIO para compilar y subir firmware al ATmega328P (Arduino Nano, `nanoatmega328new`).

## Requisitos
- PlatformIO Core (CLI) instalado y disponible como `pio`.
  - Verifica con: `pio --version`
  - Instalación: https://platformio.org/install

## Compilar desde la terminal
1. Abre una terminal en la carpeta del proyecto (donde está `platformio.ini`).
2. Ejecuta:
   - Compilar: `pio run -e nanoatmega328new`
   - Limpiar compilación: `pio run -e nanoatmega328new -t clean`

## Subir al Arduino Nano
- Subida automática (detección de puerto):
  - `pio run -e nanoatmega328new -t upload`
- Especificar puerto manualmente (ejemplo `COM5` en Windows o `/dev/ttyUSB0` en Linux):
  - `pio run -e nanoatmega328new -t upload --upload-port COM5`

Notas:
- El entorno seleccionado en `platformio.ini` es `[env:nanoatmega328new]` (Nano con bootloader nuevo). Si tu placa usa el bootloader antiguo, cambia a `nanoatmega328` o crea otro entorno.

## Monitor Serial (opcional)
- Listar puertos disponibles: `pio device list`
- Abrir monitor (ejemplo a 115200 baudios en `COM5`):
  - `pio device monitor -p COM5 -b 115200`

## Comandos útiles
- Mostrar entornos y tareas: `pio run -t help`
- Forzar recompilación completa: `pio run -e nanoatmega328new -t clean && pio run -e nanoatmega328new`

## Estructura relevante
- `platformio.ini`: configuración del proyecto y placa.
- `src/main.cpp`: código bare-metal para PWM en Timers 0/1/2.
