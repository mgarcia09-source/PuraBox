const int PIN_RELE_UVC = 10;     // Lámpara UVC (Relé IN1)
const int PIN_RELE_VENT = 3;      // Cooler / Ventilación (Relé IN2)
const int PIN_FIN_CARRERA = 7;    // Sensor de la Tapa (Pata 1/C a D7, NO a GND)

// La mayoría de los módulos relé 5V de 2 canales son Active LOW (LOW = Encendido, HIGH = Apagado)
#define RELAY_ON  LOW
#define RELAY_OFF HIGH

// Límites Máximos en segundos
const int MAX_SEG_UVC = 180;   // Máximo 180 segundos (3 min) para Luz UVC
const int MAX_SEG_VENT = 20;    // Máximo 20 segundos para Ventilación

// Tiempos guardados en milisegundos
unsigned long tiempoUVC = 0;
unsigned long tiempoVent = 0;
unsigned long tiempoInicioFase = 0;
unsigned long ultimoEnvioEstado = 0;

// Máquina de estados (Primero Ventilación, luego Desinfección UVC)
enum EstadoProceso { IDLE, VENTILANDO, DESINFECTANDO };
EstadoProceso estadoActual = IDLE;

void setup() {
  pinMode(PIN_RELE_UVC, OUTPUT);
  digitalWrite(PIN_RELE_UVC, RELAY_OFF);

  pinMode(PIN_RELE_VENT, OUTPUT);
  digitalWrite(PIN_RELE_VENT, RELAY_OFF);

  pinMode(PIN_FIN_CARRERA, INPUT_PULLUP);

  Serial.begin(9600);
}

void loop() {
  // 1. Lectura de comandos Serie desde el ESP32
  if (Serial.available() > 0) {
    String comando = Serial.readStringUntil('\n');
    comando.trim();
    if (comando.length() > 0) {
      procesarComando(comando);
    }
  }

  // 2. Control del Proceso Exclusivo (1º Ventilación -> 2º Luz UVC)
  if (estadoActual != IDLE) {

    // Verificación de seguridad instantánea: si abren la tapa corta inmediatamente
    if (digitalRead(PIN_FIN_CARRERA) == HIGH) {
      abortarProceso("ERROR:TAPA_ABIERTA");
      return;
    }

    unsigned long tiempoTranscurrido = millis() - tiempoInicioFase;

    // FASE 1: VENTILANDO
    if (estadoActual == VENTILANDO) {
      if (tiempoTranscurrido >= tiempoVent) {
        // Terminó la ventilación -> Apaga Cooler
        digitalWrite(PIN_RELE_VENT, RELAY_OFF);

        // ¿Corresponde encender luz UVC ahora?
        if (tiempoUVC > 0) {
          estadoActual = DESINFECTANDO;
          tiempoInicioFase = millis(); // Reinicia el contador para UVC
          digitalWrite(PIN_RELE_UVC, RELAY_ON); // Prende Lámpara UVC
          Serial.println("STATUS:DESINFECTANDO");
        } else {
          finalizarProceso();
        }
      }
    }
    // FASE 2: DESINFECTANDO (LUZ UVC)
    else if (estadoActual == DESINFECTANDO) {
      if (tiempoTranscurrido >= tiempoUVC) {
        // Terminó la desinfección -> Apaga Lámpara UVC
        digitalWrite(PIN_RELE_UVC, RELAY_OFF);
        finalizarProceso();
      }
    }
  }

  // 3. Envío del estado de la tapa cada 100ms
  if (millis() - ultimoEnvioEstado >= 100) {
    ultimoEnvioEstado = millis();

    if (estadoActual == IDLE) {
      if (digitalRead(PIN_FIN_CARRERA) == LOW) {
        Serial.println("TAPA:CERRADA");
      } else {
        Serial.println("TAPA:ABIERTA");
      }
    } else {
      if (estadoActual == VENTILANDO) {
        Serial.println("STATUS:VENTILANDO");
      } else if (estadoActual == DESINFECTANDO) {
        Serial.println("STATUS:DESINFECTANDO");
      }
    }
  }
}

void procesarComando(String cmd) {
  if (cmd.startsWith("START")) {
    int p1 = cmd.indexOf(':');
    int p2 = cmd.indexOf(':', p1 + 1);

    if (p1 == -1 || p2 == -1) return;

    int segUVC = cmd.substring(p1 + 1, p2).toInt();
    int segVent = cmd.substring(p2 + 1).toInt();

    // Aplicar límites máximos si ingresaron un número superior
    if (segUVC > MAX_SEG_UVC) segUVC = MAX_SEG_UVC;
    if (segVent > MAX_SEG_VENT) segVent = MAX_SEG_VENT;

    // Bloqueo si la tapa está abierta
    if (digitalRead(PIN_FIN_CARRERA) == HIGH) {
      Serial.println("ERROR:CERRAR_TAPA");
      return;
    }

    tiempoUVC = (unsigned long)segUVC * 1000UL;
    tiempoVent = (unsigned long)segVent * 1000UL;

    // Aseguramos apagado previo
    digitalWrite(PIN_RELE_UVC, RELAY_OFF);
    digitalWrite(PIN_RELE_VENT, RELAY_OFF);

    // Arrancar primera fase (VENTILACIÓN PRIMERO)
    if (segVent > 0) {
      estadoActual = VENTILANDO;
      tiempoInicioFase = millis();
      digitalWrite(PIN_RELE_VENT, RELAY_ON); // Prende Cooler
      Serial.println("STATUS:VENTILANDO");
    } else if (segUVC > 0) {
      // Si mandaron 0 seg de ventilación pero sí UVC
      estadoActual = DESINFECTANDO;
      tiempoInicioFase = millis();
      digitalWrite(PIN_RELE_UVC, RELAY_ON); // Prende Lámpara UVC
      Serial.println("STATUS:DESINFECTANDO");
    } else {
      finalizarProceso();
    }
  }
  else if (cmd == "STOP") {
    abortarProceso("STATUS:DETENIDO");
  }
}

void abortarProceso(String msg) {
  estadoActual = IDLE;
  digitalWrite(PIN_RELE_UVC, RELAY_OFF);
  digitalWrite(PIN_RELE_VENT, RELAY_OFF);
  Serial.println(msg);
}

void finalizarProceso() {
  estadoActual = IDLE;
  digitalWrite(PIN_RELE_UVC, RELAY_OFF);
  digitalWrite(PIN_RELE_VENT, RELAY_OFF);
  Serial.println("STATUS:FINALIZADO");
}
