/*
El código implementa un semáforo con tres LEDs (verde, amarillo y rojo) y un botón para iniciar la secuencia.
El LED verde se mantiene encendido por defecto (VERDE_NORMAL). 
Al presionar el botón, se activa una interrupción que cambia el estado a PARPADEO_AMARILLO, 
haciendo que el LED amarillo realice un parpadeo suave mediante PWM, mientras el verde y rojo se apagan.
Después de 3 segundos, el estado cambia a ROJO_FIJO, encendiendo el LED rojo de manera constante durante 2 segundos. 
Finalmente, vuelve al estado verde normal. Todo el control de temporización y el parpadeo se realiza sin bloquear el loop(),
usando millis() para medir los intervalos, y el PWM del amarillo se maneja con ledcWrite para lograr un efecto de fade in/fade out.

*/

// --- Pines de LEDs ---
#define LED_VERDE     4
#define LED_AMARILLO  5
#define LED_ROJO      6

#define BOTON 10  // Pin del botón

// --- Estados ---
enum Estado { VERDE_NORMAL, PARPADEO_AMARILLO, ROJO_FIJO };
volatile bool eventoBoton = false;
Estado estadoActual = VERDE_NORMAL;

// --- Temporizadores y PWM ---
unsigned long tiempoInicio = 0;
#define DUR_PARPADEO 3000   // 3s amarillo
#define DUR_ROJO     2000   // 2s rojo
#define INTERVALO_PWM 30    // 30 ms para PWM suave

const int freq = 5000;      // Frecuencia PWM
const int resolution = 8;   // 8 bits (0-255)
int pwmValue = 0;
int pwmStep = 5;
unsigned long ultimoCambio = 0;

// --- ISR del botón ---
void IRAM_ATTR botonISR() { eventoBoton = true; }

void setup() {
  Serial.begin(115200);

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(BOTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOTON), botonISR, FALLING);

  // Configurar PWM LED amarillo
  ledcAttach(LED_AMARILLO, freq, resolution);

  // Estado inicial
  digitalWrite(LED_VERDE, HIGH);
  digitalWrite(LED_ROJO, LOW);
  ledcWrite(LED_AMARILLO, 0);
}

void loop() {
  unsigned long ahora = millis();

  // --- Evento del botón ---
  if (eventoBoton) {
    eventoBoton = false;
    estadoActual = PARPADEO_AMARILLO;
    tiempoInicio = ahora;
    pwmValue = 0;
    pwmStep = 5;
  }

  switch (estadoActual) {

    case VERDE_NORMAL:
      digitalWrite(LED_VERDE, HIGH);
      digitalWrite(LED_ROJO, LOW);
      ledcWrite(LED_AMARILLO, 0);
      break;

    case PARPADEO_AMARILLO:
      digitalWrite(LED_VERDE, LOW);
      digitalWrite(LED_ROJO, LOW);

      // PWM suave amarillo
      if (ahora - ultimoCambio >= INTERVALO_PWM) {
        ultimoCambio = ahora;
        pwmValue += pwmStep;
        if (pwmValue <= 0 || pwmValue >= 255) pwmStep = -pwmStep;
        ledcWrite(LED_AMARILLO, pwmValue);
      }

      // Cuando termina → rojo fijo
      if (ahora - tiempoInicio >= DUR_PARPADEO) {
        estadoActual = ROJO_FIJO;
        tiempoInicio = ahora;
        ledcWrite(LED_AMARILLO, 0);
        digitalWrite(LED_ROJO, HIGH);
      }
      break;

    case ROJO_FIJO:
      digitalWrite(LED_VERDE, LOW);
      ledcWrite(LED_AMARILLO, 0);
      digitalWrite(LED_ROJO, HIGH);

      // Volver a verde después del tiempo
      if (ahora - tiempoInicio >= DUR_ROJO) {
        estadoActual = VERDE_NORMAL;
        digitalWrite(LED_ROJO, LOW);
        digitalWrite(LED_VERDE, HIGH);
      }
      break;
  }
}
