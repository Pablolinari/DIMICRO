#include "teclado.h"
#include "config.h"
// Configura el pin del teclado analógico (divisor resistivo en TECLADO_PIN)
void tecladoSetup() {
  pinMode(TECLADO_PIN, INPUT);   
}

int leerTecla() {
  static bool esperandoLibre = false;          
  static int cuenta = TECLADO_FILTRO_LIBRE;    
  if (esperandoLibre) {
    if (analogRead(TECLADO_PIN) >= TECLADO_LIBRE_MIN) {
      cuenta--;
      if (cuenta == 0) {
        esperandoLibre = false;
      }
    } else {
      cuenta = TECLADO_FILTRO_LIBRE;
    }
    return 0;
  }

  int valor;
  int filtro = TECLADO_FILTRO_PULSADA;
  int f1 = filtro, f2 = filtro, f3 = filtro, f4 = filtro, f5 = filtro;

  for (int i = 0; i < filtro; i++) {
    valor = analogRead(TECLADO_PIN);
    if (valor >= TECLADO_LIBRE_MIN) {
      return 0;                          // no hay tecla pulsada
    } else if (valor >= 0 && valor <= TECLA1_MAX) {
      f1--;
      f2 = filtro;
      f3 = filtro;
      f4 = filtro;
      f5 = filtro;
    } else if ((valor > TECLA1_MAX && valor <= TECLA2_MAX)) {
      f2--;
      f1 = filtro;
      f3 = filtro;
      f4 = filtro;
      f5 = filtro;
    } else if ((valor > TECLA2_MAX && valor <= TECLA3_MAX)) {
      f3--;
      f2 = filtro;
      f1 = filtro;
      f4 = filtro;
      f5 = filtro;
    } else if ((valor > TECLA3_MAX && valor <= TECLA4_MAX)) {
      f4--;
      f2 = filtro;
      f3 = filtro;
      f1 = filtro;
      f5 = filtro;
    } else if ((valor > TECLA4_MAX && valor <= TECLA5_MAX)) {
      f5--;
      f2 = filtro;
      f3 = filtro;
      f4 = filtro;
      f1 = filtro;
    }
    if (f1 == 0) {
      esperandoLibre = true;
      cuenta = TECLADO_FILTRO_LIBRE;
      return 1;
    }
    if (f2 == 0) {
      esperandoLibre = true;
      cuenta = TECLADO_FILTRO_LIBRE;
      return 2;
    }
    if (f3 == 0) {
      esperandoLibre = true;
      cuenta = TECLADO_FILTRO_LIBRE;
      return 3;
    }
    if (f4 == 0) {
      esperandoLibre = true;
      cuenta = TECLADO_FILTRO_LIBRE;
      return 4;
    }
    if (f5 == 0) {
      esperandoLibre = true;
      cuenta = TECLADO_FILTRO_LIBRE;
      return 5;
    }
  }
  return 0;                              
}
