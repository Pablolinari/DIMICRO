#ifndef RELOJ_H
#define RELOJ_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include "config.h"

volatile uint32_t g_millis = 0;

void clock_init() {
  //Desactivar las interrupciones globales
  cli();
  //tccr3a ,tccr3b y c  a 0 todos
  TCCR3A = 0;
  TCCR3B = 0;
  TCCR3C = 0;

  //configurar timer3 en modo ctc icr3 como top

  sbi(TCCR3B, WGM33);
  sbi(TCCR3B, WGM32);
  cbi(TCCR3A, WGM31);
  cbi(TCCR3A, WGM30);

  // prescaler a 8
  cbi(TCCR3B, CS32);
  sbi(TCCR3B, CS31);
  cbi(TCCR3B, CS30);

  //valor de tope icr3 para 1khz
  ICR3 = 1999;
  //habilitar interrupcion por compare match con icr3
  sbi(TIMSK3, ICIE3);

  //deshabilitar comunicaciones con el pin
  cbi(TCCR3A, COM3A1);
  cbi(TCCR3A, COM3A0);
  //habilita interrupciones globales
  sei();
}
ISR(TIMER3_CAPT_vect) {
  // rutina de interrupciones cada 1ms
  g_millis++;
}

uint32_t clock_ms() {
  uint32_t ms;
  cli();
  ms = g_millis;
  sei();
  return ms;
}


uint32_t clock_us() {
  uint32_t ms;
  uint32_t us;
  uint16_t tcnt;

  cli();
  ms = g_millis;
  tcnt = TCNT3;
  if((TIFR3 & (1<<ICF3))&& (tcnt < (ICR3/2))){
    ms++;
  }
  sei();
  us = ms * 1000 + tcnt/2;
  return us;
  
}


void delay_ms(uint32_t ms){
  uint32_t inicio = clock_ms();
  while(clock_ms() - inicio < ms);
}

void delay_until_ms(uint32_t end_ms){
  while((int32_t)(end_ms - clock_ms()) > 0);
}

void delay_us(uint32_t us){
  uint32_t inicio = clock_us();
  while(clock_us()-inicio < us);
}

void delay_until_us(uint32_t end_us){
  while((int32_t)(end_us - clock_us()) > 0);
}

#endif
