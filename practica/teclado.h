#ifndef TECLADO_H
#define TECLADO_H
#include "config.h"

void tecladoSetup();   // llamar en setup()
int LeerTeclado();
void TecladoLibre();
int LeerTeclado_filtroespera();
int RepetirTecla(int tecla, int espera);
int leerTecla();   // no bloqueante: 1..5 una vez por pulsación, 0 si no hay

#endif // TECLADO_H
