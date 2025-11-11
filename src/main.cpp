// Bare-metal AVR (Arduino Nano ATmega328P) timer setup
// - Timer0: Fast PWM 8-bit (modo 3, WGM02:0=0b011, TOP=0xFF), prescaler N=1,
//           interrupciÃ³n por desborde habilitada (TOIE0) y PWM simultÃ¡neo en
//           OC0A (PD6) y OC0B (PD5). Tick = 0.0625 us, overflow = 16 us.
// - Timer1: Fast PWM 8-bit (modo 5, WGM13:0=0b0101, TOP=0xFF), N=1
//           PWM simultÃ¡neo en OC1A (PB1) y OC1B (PB2)
// - Timer2: Fast PWM 8-bit (modo 3, WGM22:0=0b011, TOP=0xFF), N=1
//           PWM simultÃ¡neo en OC2A (PB3) y OC2B (PD3).
// All three timers are kept at the same frequency by sharing TOP where applicable.

#include <Arduino.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

// Prototipos de setters de PWM (0..255) por canal
static inline void pwm0_setA(uint8_t duty);
static inline void pwm0_setB(uint8_t duty);
static inline void pwm1_setA(uint8_t duty);
static inline void pwm1_setB(uint8_t duty);
static inline void pwm2_setA(uint8_t duty);
static inline void pwm2_setB(uint8_t duty);

// Definiciones inline
static inline void pwm0_setA(uint8_t duty) { OCR0A = duty; }
static inline void pwm0_setB(uint8_t duty) { OCR0B = duty; }
static inline void pwm1_setA(uint8_t duty) { OCR1A = (uint16_t)duty; }
static inline void pwm1_setB(uint8_t duty) { OCR1B = (uint16_t)duty; }
static inline void pwm2_setA(uint8_t duty) { OCR2A = duty; }
static inline void pwm2_setB(uint8_t duty) { OCR2B = duty; }

 

// Configura Timer1 (16-bit) en Fast PWM 8-bit (modo 5, WGM13:0=0b0101, TOP=0x00FF), N=1
static void timer1_init_fast_pwm_8bit(void) {
  // Apaga el reloj mientras configuramos
  TCCR1B = 0;

  // Modo 5: WGM13:0 = 0101 -> Fast PWM 8-bit, TOP=0x00FF
  // WGM11:WGM10 en TCCR1A, WGM13:WGM12 en TCCR1B
  TCCR1A = (1 << WGM10);      // WGM10=1, WGM11=0
  TCCR1B = (1 << WGM12);      // WGM12=1, WGM13=0

  // No-inversor en OC1A/OC1B
  TCCR1A |= (1 << COM1A1) | (1 << COM1B1);

  // Prescaler N = 1
  TCCR1B |= (1 << CS10);

  // Valor inicial 25% expresado en 0..255 -> 63
  pwm1_setA(63);
  pwm1_setB(63);
}

// Configura Timer2 (8-bit) en Fast PWM 8-bit (TOP=0xFF), N=1
static void timer2_init_fixed_top(void) {
  // Apaga el reloj mientras configuramos
  TCCR2B = 0;

  // WGM22:0 = 011 -> Fast PWM con TOP=0xFF
  TCCR2A = (1 << WGM21) | (1 << WGM20);
  TCCR2B = 0; // WGM22=0

  // No-inversor simultÃ¡neo en OC2A (PB3) y OC2B (PD3)
  TCCR2A |= (1 << COM2A1) | (1 << COM2B1);

  // Prescaler N = 1
  TCCR2B |= (1 << CS20);

  // Valor inicial 25% expresado en 0..255 -> 63
  pwm2_setA(63);
  pwm2_setB(63);
}

// Configura Timer0 (8-bit) en Fast PWM 8-bit (TOP=0xFF), N=1
static void timer0_init_fixed_top(void) {
  // Apaga el reloj mientras configuramos
  TCCR0B = 0;

  // WGM02:0 = 011 -> Fast PWM con TOP=0xFF
  TCCR0A = (1 << WGM01) | (1 << WGM00);
  TCCR0B = 0; // WGM02=0

  // No-inversor simultÃ¡neo en OC0A (PD6) y OC0B (PD5)
  TCCR0A |= (1 << COM0A1) | (1 << COM0B1);

  // Prescaler N = 1 (CS02:0 = 0b001) -> ~62.5 kHz de PWM
  TCCR0B |= (1 << CS00);

  // Habilita interrupciÃ³n por desborde
  TIMSK0 |= (1 << TOIE0);

  // Valor inicial 25% expresado en 0..255 -> 63
  pwm0_setA(63);
  pwm0_setB(63);
}

static void gpio_setup_outputs(void) {
  // Timer0: OC0A -> PD6, OC0B -> PD5
  DDRD |= (1 << DDD6) | (1 << DDD5);
  // Timer1: OC1A -> PB1, OC1B -> PB2
  DDRB |= (1 << DDB1) | (1 << DDB2);
  // Timer2: OC2A -> PB3, OC2B -> PD3
  DDRB |= (1 << DDB3);
  DDRD |= (1 << DDD3);
  // LED integrado Arduino Nano -> PB5 (D13)
  DDRB |= (1 << DDB5);
}

// Inicializa los tres timers a la misma frecuencia (TOP=255 en 0/2; ICR1=255 en 1)
static void timers_init_same_frequency_fixed(void) {
  timer0_init_fixed_top();
  timer1_init_fast_pwm_8bit();
  timer2_init_fixed_top();
}

// -----------------------------------------------------------------------------
// Tiempo basado en Timer0 (N=1, tick = 0.0625 us, overflow = 16 us)
// Usamos el contador de overflows del core Arduino para evitar duplicar ISR.
// FÃ³rmula: micros = ((ovf<<8) + TCNT0) / 16
// Manejo de carrera: si TOV0 estÃ¡ pendiente y TCNT0<255, contamos un overflow mÃ¡s.

extern volatile unsigned long timer0_overflow_count; // definido por el core Arduino

static inline unsigned long bm_micros(void) {
  uint8_t sreg = SREG;
  cli();
  unsigned long ovf = timer0_overflow_count;
  uint8_t t = TCNT0;
  if ((TIFR0 & (1 << TOV0)) && (t < 255)) {
    ovf++;
  }
  SREG = sreg;
  unsigned long ticks = (ovf << 8) + t; // 256 ticks por overflow
  return ticks / 16UL; // 0.0625 us por tick -> divide por 16 para microsegundos
}

static inline unsigned long bm_millis(void) {
  return bm_micros() / 1000UL;
}

static void bm_delay(unsigned long ms) {
  unsigned long start = bm_micros();
  while ((bm_micros() - start) < (ms * 1000UL)) {
    // espera activa sin afectar PWM
  }
}

// Arduino entry points (usamos sÃ³lo para arrancar el bare-metal)
void setup() {
  gpio_setup_outputs();

  // Inicializa PWM: Timer0 (N=64) y Timer1/2 (N=1). Timer0 genera ~976.56 Hz;
  // Timer1 y Timer2 quedan a ~62.5 kHz con TOP=255.
  timers_init_same_frequency_fixed();
  sei(); // Asegura interrupciones habilitadas para Timer0 OVF
}

void loop() {
  // Blink con nuestro temporizado: LED D13 (PB5) 2s ON / 2s OFF
  PORTB |= (1 << PORTB5);
  bm_delay(5000);
  PORTB &= ~(1 << PORTB5);
  bm_delay(5000);
}

