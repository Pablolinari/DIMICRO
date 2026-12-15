
#include <PID_v1.h>
#define sbi(port, bit) (port) |= (1 << (bit));   // setbit
#define cbi(port, bit) (port) &= ~(1 << (bit));  //clearbit

// Pines del motor (los mismos que en practica/config.h)
#define PIN_IN1      A2
#define PIN_IN2      A3
#define PIN_ENABLE   9       // PWM (Timer1)
#define PIN_ENC_A    2
#define PIN_ENC_B    3

int ultimoEstadoA;
int ultimoEstadoB;
int direccion = 1;  //derecha
const double PPR = 374;  // cambios (subida+bajada) del canal A por vuelta del eje (medido)

// --- VARIABLES DEL SISTEMA ---
double Setpoint, Input, Output;

// --- PARÁMETROS INICIALES DEL PID ---
// Empezamos con un PID perezoso para que los alumnos lo arreglen
double Kp = 1.0;
double Ki = 0.0;
double Kd = 0.0;

// Creamos el objeto PID
// Input: Lo que medimos (Temperatura simulada)
// Output: Lo que calculamos (Potencia del calentador simulado)
// Setpoint: Lo que queremos conseguir (Temperatura objetivo)
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);


void setup() {
  // Iniciamos comunicación serie
  Serial.begin(115200);  // ¡Ojo! Poner el Monitor Serie a 115200 baudios

  // Inicializamos variables

  Setpoint = 50.0;           // Queremos llegar a 50 rpm
  pinMode(PIN_ENC_B, INPUT_PULLUP);  //encoder b
  pinMode(PIN_ENC_A, INPUT_PULLUP);  //encoder a
  pinMode(PIN_IN1, OUTPUT);          //IN1
  pinMode(PIN_IN2, OUTPUT);          //IN2
  pinMode(PIN_ENABLE, OUTPUT);       // enable
  ultimoEstadoA = digitalRead(PIN_ENC_A);
  ultimoEstadoB = digitalRead(PIN_ENC_B);
  digitalWrite(PIN_IN1, direccion);
  digitalWrite(PIN_IN2, !direccion);
  analogWrite(PIN_ENABLE, 100);

  // Configuramos el PID
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(0, 255);  // Salida tipo PWM (0 a 255): analogWrite no admite mas
  myPID.SetSampleTime(100);       // Calcular cada 100ms
}
long contadorA = 0;
long contadorB = 0;
unsigned long tiempoAnterior = 0;

void controlarmotor() {
  analogWrite(PIN_ENABLE, Output);

  unsigned long antes = millis();
  unsigned int pulsovuelta =0;

  while (millis() - antes < 100) {
    int estadoA = digitalRead(PIN_ENC_A);
    if (estadoA != ultimoEstadoA) {
      pulsovuelta++;
      ultimoEstadoA = estadoA;
    }
  }

  Input = (600.0 * pulsovuelta) / (2*PPR);
 
}

void loop() {
  // 1. LEER COMANDOS SERIE (Para sintonizar en vivo)
  delay(50);
  leerComandosSerie();

  // 2. EJECUTAR EL PID (El Cerebro)
  myPID.Compute();

  // 3. SIMULAR LA PLANTA (El Mundo Físico)
  // Esto sustituye a los sensores y actuadores reales
  controlarmotor();

  // 4. VISUALIZACIÓN (Para el Serial Plotter)
  // Imprimimos los datos para ver las gráficas
  Serial.print("Setpoint:");
  Serial.print(Setpoint);
  Serial.print(",");
  Serial.print("Input:");
  Serial.print(Input);
  Serial.print(",");
  Serial.print("Output:");
  Serial.print(Output);
  Serial.print(",");
  Serial.print("Max:");
  Serial.print(255);
  Serial.print(",");
  Serial.print("Min:");
  Serial.println(0);
  
}

// --- FUNCIÓN PARA CAMBIAR Kp, Ki, Kd EN VIVO ---
// Formato de comandos: "P2.5", "I0.1", "D10", "S60" (para setpoint)
void leerComandosSerie() {
  if (Serial.available()) {
    char letra = Serial.read();
    // ignoro saltos de linea y espacios: si no, parseFloat se queda
    // esperando 1 segundo y el PID deja de ejecutarse mientras tanto
    if (letra == '\n' || letra == '\r' || letra == ' ') {
      return;
    }
    double valor = Serial.parseFloat();

    switch (letra) {
      case 'P':
        Kp = valor;
        myPID.SetTunings(Kp, Ki, Kd);
        break;
      case 'I':
        Ki = valor;
        myPID.SetTunings(Kp, Ki, Kd);
        break;
      case 'D':
        Kd = valor;
        myPID.SetTunings(Kp, Ki, Kd);
        break;
      case 'S': Setpoint = valor; break;  // Cambiar el objetivo
    }

    // Confirmación visual momentánea
    // Serial.print("--- Parametros actualizados: P="); Serial.print(Kp);
    // Serial.print(" I="); Serial.print(Ki);
    // Serial.print(" D="); Serial.println(Kd);
  }
}