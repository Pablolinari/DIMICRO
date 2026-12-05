#include <PID_v1.h>
#include "motor.h"
#include "config.h"


int direccion = MOTOR_SENTIDO_INICIAL;   // 1 = derecha, 0 = izquierda
const double PPR = ENCODER_PPR;

// Pulsos del encoder: los cuenta la interrupción del canal A.
// (con digitalRead en el loop se perderían pulsos mientras se escribe el LCD)
volatile unsigned int pulsovuelta = 0;

//variables pid

double Setpoint, Input, Output;
double Kp = PID_KP;
double Ki = PID_KI;
double Kd = PID_KD;

PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, PID_DIRECCION);

// --- RAMPA ---
double rampa = 0;          // velocidad objetivo del momento (rpm, con signo)
double velocidad = 0;      // velocidad medida (rpm, con signo)
int    rpmPot = 0;         // lo que pide el potenciómetro (rpm, con signo)

unsigned long tiempoAnterior = 0;

void contarPulso() {
  pulsovuelta++;
}

void ponerDireccion(int dir) {
  direccion = dir;
  digitalWrite(MOTOR_PIN_IN1, direccion);
  digitalWrite(MOTOR_PIN_IN2, !direccion);
}

void motorSetup() {
  pinMode(ENCODER_PIN_B, INPUT_PULLUP);  // encoder b
  pinMode(ENCODER_PIN_A, INPUT_PULLUP);  // encoder a
  pinMode(MOTOR_PIN_IN1, OUTPUT);        // IN1
  pinMode(MOTOR_PIN_IN2, OUTPUT);        // IN2
  pinMode(MOTOR_PIN_EN, OUTPUT);         // enable (PWM)
  pinMode(POT_PIN, INPUT);

  ponerDireccion(MOTOR_SENTIDO_INICIAL);
  analogWrite(MOTOR_PIN_EN, 0);          // arranca parado
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), contarPulso, CHANGE);

  // configuración del PID

  Setpoint = 0;
  Input = 0;
  Output = 0;

  myPID.SetMode(AUTOMATIC);                 // se pone en AUTOMATIC al arrancar
  myPID.SetOutputLimits(PID_OUT_MIN, PID_OUT_MAX); //ver esto
	myPID.SetSampleTime(PID_SAMPLE_TIME_MS);

  tiempoAnterior = millis();
}

void medirVelocidad(unsigned long intervalo) {
  noInterrupts();                          
	unsigned int pulsos = pulsovuelta;     
	pulsovuelta = 0;
  interrupts();

  double pulsomin = (60000.0 / intervalo) * pulsos;
  Input = pulsomin / PPR;

  if (direccion) {
    velocidad = Input;
  } else {
    velocidad = -Input;
  }
}

void leerPotenciometro() {
  int valor = analogRead(POT_PIN) - 512; // -512 .. 511

  if (valor > -POT_ZONA_MUERTA && valor < POT_ZONA_MUERTA) {
    rpmPot = 0;
  } else if (valor > 0) {
    rpmPot = map(valor, POT_ZONA_MUERTA, 511, RPM_MIN, RPM_MAX);
  } else {
    rpmPot = -map(-valor, POT_ZONA_MUERTA, 512, RPM_MIN, RPM_MAX);
  }
}

// =============================================================================
//  3. RAMPA: acerca "rampa" al objetivo según la aceleración (1..10)
//     aceleracion = 10 -> de 0 a RPM_MAX en 1 s
//     aceleracion = 1  -> de 0 a RPM_MAX en 10 s
//     Si cambia el sentido, la rampa pasa por 0 (decelera y luego acelera).
// =============================================================================
void actualizarRampa() {
  double objetivo = 0;                   // Parada -> decelera hasta 0

  if (motorEnMarcha) {
    if (usarPotenciometro) {
      objetivo = rpmPot;
    } else {
      // con el teclado solo se fija la velocidad; gira en el sentido inicial
      if (MOTOR_SENTIDO_INICIAL) {
        objetivo = consignaRpm;
      } else {
        objetivo = -consignaRpm;
      }
    }
  }

  int acel = aceleracion;
  if (acel < 1) acel = 1;
  if (acel > 10) acel = 10;

  double paso = (double)RPM_MAX * acel / 10.0 * VELOCIDAD_PERIODO_MS / 1000.0;

  if (rampa < objetivo) {
    rampa += paso;
    if (rampa > objetivo) rampa = objetivo;
  } else if (rampa > objetivo) {
    rampa -= paso;
    if (rampa < objetivo) rampa = objetivo;
  }
}

void controlarmotor() {
  // Constantes cambiadas desde el menú (Parámetros o Reset)
  if (Kp != kp || Ki != ki || Kd != kd) {
    Kp = kp;
    Ki = ki;
    Kd = kd;
    myPID.SetTunings(Kp, Ki, Kd);
  }

  // Parado del todo: PID en manual y PWM a 0 (evita que la integral se dispare)
  if (rampa == 0) {
    if (myPID.GetMode() == AUTOMATIC) myPID.SetMode(MANUAL);
    Output = 0;
    Setpoint = 0;
    analogWrite(MOTOR_PIN_EN, 0);
  }else{

		// Sentido de giro según el signo de la rampa
		int nuevaDir;
		if (rampa > 0) {
			nuevaDir = 1;
		} else {
			nuevaDir = 0;
		}
		if (nuevaDir != direccion) ponerDireccion(nuevaDir);

		if (myPID.GetMode() == MANUAL) myPID.SetMode(AUTOMATIC);

		if (rampa > 0) {
			Setpoint = rampa;
		} else {
			Setpoint = -rampa;
		}
		myPID.Compute();
		analogWrite(MOTOR_PIN_EN, (int)Output);
	}
}
// junta todas las funciones para actualizar el motor 

void motorActualizar() {
  unsigned long ahora = millis();
  unsigned long intervalo = ahora - tiempoAnterior;
  if (intervalo < VELOCIDAD_PERIODO_MS) return;
  tiempoAnterior = ahora;

  medirVelocidad(intervalo);
  leerPotenciometro();
  actualizarRampa();
  controlarmotor();

}
//funciones para leer los datos 
double motorRpmReal()       { return velocidad; }
double motorRpmObjetivo()   { return rampa; }
int    motorPwm()           { return (int)Output; }
int    motorPotenciometro() { return rpmPot; }
int    motorDireccion()     { return direccion; }
