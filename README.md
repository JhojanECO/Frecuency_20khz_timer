# Frecuency_20khz_timer

Proyecto PlatformIO para configurar PWM de alta frecuencia en el ATmega328P (Arduino Nano).

## Resumen
- Timers configurados en Fast PWM 8‑bit (TOP=255) con prescaler 1 para Timer1/2 y 1 para Timer0 según código.
- API simple para fijar el duty directamente en rango 0–255 por canal A/B de cada timer.

## API de PWM (0–255)
En `src/main.cpp` se exponen funciones inline para ajustar el ciclo de trabajo por canal:
- Timer0: `pwm0_setA(uint8_t duty)`, `pwm0_setB(uint8_t duty)`
- Timer1: `pwm1_setA(uint8_t duty)`, `pwm1_setB(uint8_t duty)`
- Timer2: `pwm2_setA(uint8_t duty)`, `pwm2_setB(uint8_t duty)`

Notas:
- El rango 0–255 corresponde a 0–100% aproximadamente: 0 → 0%, 255 → ~100%.
- 25% ≈ 63, 50% ≈ 127/128, 75% ≈ 191.
- Cada canal A/B se puede controlar de forma independiente.

## Mapeo de Pines (Arduino Nano / ATmega328P)
- Timer0:
  - OC0A → `PD6` → Arduino `D6`
  - OC0B → `PD5` → Arduino `D5`
- Timer1:
  - OC1A → `PB1` → Arduino `D9`
  - OC1B → `PB2` → Arduino `D10`
- Timer2:
  - OC2A → `PB3` → Arduino `D11`
  - OC2B → `PD3` → Arduino `D3`

Nota: estos pines corresponden al Arduino Nano clásico basado en ATmega328P.

## Ejemplo rápido
```cpp
// 50% en OC0A (PD6) y 25% en OC0B (PD5)
pwm0_setA(128);
pwm0_setB(63);

// 75% en OC1A (PB1) y 0% en OC1B (PB2)
pwm1_setA(191);
pwm1_setB(0);

// 100% en OC2A (PB3) y 10% en OC2B (PD3)
pwm2_setA(255);
pwm2_setB(26);
```

## Construir y subir
Requisitos: PlatformIO Core (CLI) instalado (`pio`). Verifica con `pio --version`.

- Compilar: `pio run -e nanoatmega328new`
- Limpiar: `pio run -e nanoatmega328new -t clean`
- Subir (auto): `pio run -e nanoatmega328new -t upload`
- Subir (puerto específico): `pio run -e nanoatmega328new -t upload --upload-port COM5`

Entorno: `platformio.ini` usa `[env:nanoatmega328new]`. Si tu Nano usa bootloader antiguo, cambia a `nanoatmega328` o añade otro entorno.

## Monitor serie (opcional)
- Listar puertos: `pio device list`
- Abrir a 115200 baudios: `pio device monitor -p COM5 -b 115200`

## Estructura
- `platformio.ini`: configuración del proyecto y placa.
- `src/main.cpp`: inicialización de timers y API de PWM (0–255).

## Notas y limitaciones por pin
- SPI (compartido con Timer1/2/LED):
  - `D11` (PB3, OC2A) es MOSI. Usar PWM en `D11` entra en conflicto con SPI MOSI.
  - `D10` (PB2, OC1B) es SS (chip select) por hardware. Si usas SPI en modo master, mantén `D10` como salida estable; si generas PWM aquí, evita cambios que bajen SS inesperadamente.
  - `D13` (PB5) es SCK y además LED onboard. El ejemplo hace blink en `D13`; si usas SPI, evita tocar `D13` para no interferir con el reloj SPI.
- Timer0 vs funciones Arduino:
  - El código configura Timer0 en Fast PWM a N=1 y habilita su interrupción de overflow para temporización propia (`bm_micros/bm_delay`). Esto invalida los supuestos del core de Arduino sobre `millis()`/`delay()` y `analogWrite()` en D5/D6. Usa las utilidades del proyecto y los setters de PWM.
- AnalogWrite estándar:
  - Este proyecto no usa `analogWrite()`. Controla el duty con `pwm{0,1,2}_set{A,B}(0..255)`.
- Corriente y carga:
  - Respeta las limitaciones de corriente por pin y por puerto del ATmega328P y añade drivers si manejas cargas externas.

## Diagrama rápido (PWM y SPI)
```
Timer0:  OC0A → PD6 → D6   (PWM)   |  OC0B → PD5 → D5   (PWM)
Timer1:  OC1A → PB1 → D9   (PWM)   |  OC1B → PB2 → D10  (PWM / SS)
Timer2:  OC2A → PB3 → D11  (PWM / MOSI) |  OC2B → PD3 → D3 (PWM)
SPI:     SCK  → PB5 → D13 (LED), MOSI → PB3 → D11, MISO → PB4 → D12, SS → PB2 → D10
```
