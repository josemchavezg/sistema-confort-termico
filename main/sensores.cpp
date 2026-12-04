/**
 * @file sensores.cpp
 * @brief Implementación de la lectura de sensores y del lector RFID.
 */
#include "sensores.h"
#include "config.h"
#include <SPI.h>
#include <MFRC522.h>
#include <DHT.h>
#include <Average.h>

static DHT dht(PIN_DHT, DHT11);
static MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);

// Últimas lecturas de cada sensor (tamaños de la Tabla 3 del informe).
static Average<float> temps(10);
static Average<float> hums(10);
static Average<int>   luz(20);
static Average<int>   ruido(40);

static uint8_t fallasSeguidas = 0;
static bool    abierta = false;

void iniciarSensores() {
  dht.begin();
  SPI.begin();
  rfid.PCD_Init();
  pinMode(PIN_LUZ, INPUT);
  pinMode(PIN_MIC, INPUT);
  pinMode(PIN_HALL, INPUT);
  leerPuerta();
}

// ---------------- DHT11 ----------------

bool leerDHT() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    if (fallasSeguidas < 255) fallasSeguidas++;
    return false;
  }
  fallasSeguidas = 0;
  temps.push(t);
  hums.push(h);
  return true;
}

bool hayDatosDHT()        { return temps.getCount() > 0; }
bool fallaDHT()           { return fallasSeguidas >= FALLAS_DHT; }
float temperaturaMedia()  { return hayDatosDHT() ? temps.mean() : NAN; }
float humedadMedia()      { return hayDatosDHT() ? hums.mean()  : NAN; }

// ---------------- Luz ----------------

void leerLuz() {
  int v = analogRead(PIN_LUZ);
#if LUZ_INVERTIDA
  v = 1023 - v;   // El módulo entrega LOW con luz: se invierte para que más luz = número mayor
#endif
  luz.push(v);
}

const char *nivelLuz() {
  if (luz.getCount() == 0) return "--";
  float m = luz.mean();
  if (m < LUZ_POCA)  return "Poca";
  if (m < LUZ_TENUE) return "Tenue";
  if (m <= LUZ_ALTA) return "Normal";
  return "Alta";
}

// ---------------- Micrófono ----------------

static int micMin = 1023;
static int micMax = 0;
static int picoRuido = 0;     // Mayor amplitud desde la última consulta de estadísticas

void muestrearMicrofono() {
  int v = analogRead(PIN_MIC);
  if (v < micMin) micMin = v;
  if (v > micMax) micMax = v;
}

int leerMicrofono() {
  int amplitud = (micMax >= micMin) ? micMax - micMin : 0;
  micMin = 1023;
  micMax = 0;
  if (amplitud > picoRuido) picoRuido = amplitud;
  if (amplitud >= UMBRAL_GOLPE / 2) {          // Registro de sonidos fuertes, para calibrar
    Serial.print(F("Sonido fuerte: amplitud="));
    Serial.println(amplitud);
  }
  return amplitud;
}

bool esGolpe(int amplitud) {
  // Primero se compara contra el ruido de fondo SIN incluir esta lectura,
  // y después se guarda; así un golpe no "sube" su propio umbral.
  bool golpe = false;
  if (amplitud >= UMBRAL_GOLPE) {
    if (ruido.getCount() < 5) {
      golpe = true;
    } else {
      float limite = ruido.mean() + K_GOLPE * ruido.stddev();
      golpe = amplitud > limite;
    }
  }
  ruido.push(amplitud);
  return golpe;
}

// ---------------- Puerta ----------------

void leerPuerta() {
  int v = analogRead(PIN_HALL);
  int desvio = abs(v - HALL_REPOSO);
  // Histéresis: para cambiar de estado hay que pasar el margen con holgura,
  // así una lectura justo en el límite no hace que "abra y cierre" sola.
  if (abierta && desvio > HALL_MARGEN + 10) abierta = false;
  else if (!abierta && desvio < HALL_MARGEN - 10) abierta = true;
}

bool puertaAbierta() {
#if USAR_HALL
  return abierta;
#else
  return false;  // Sin imán: se ignora el sensor para poder probar lo demás
#endif
}

// ---------------- RFID ----------------

bool leerTarjeta(byte uid[4]) {
  if (!rfid.PICC_IsNewCardPresent()) return false;
  if (!rfid.PICC_ReadCardSerial()) return false;
  for (uint8_t i = 0; i < 4; i++) {
    uid[i] = (i < rfid.uid.size) ? rfid.uid.uidByte[i] : 0;
  }
  rfid.PICC_HaltA();       // Detiene la tarjeta para no leerla dos veces
  rfid.PCD_StopCrypto1();
  return true;
}

// ---------------- Estadísticas ----------------

void imprimirEstadisticas() {
  Serial.println(F("---- Estadisticas (Average) ----"));
  if (hayDatosDHT()) {
    Serial.print(F("Temp  n=")); Serial.print(temps.getCount());
    Serial.print(F(" media=")); Serial.print(temps.mean(), 2);
    Serial.print(F(" moda="));  Serial.print(temps.mode(), 1);
    Serial.print(F(" min="));   Serial.print(temps.minimum(), 1);
    Serial.print(F(" max="));   Serial.print(temps.maximum(), 1);
    Serial.print(F(" desv="));  Serial.println(temps.stddev(), 2);

    Serial.print(F("Humed n=")); Serial.print(hums.getCount());
    Serial.print(F(" media=")); Serial.print(hums.mean(), 2);
    Serial.print(F(" min="));   Serial.print(hums.minimum(), 1);
    Serial.print(F(" max="));   Serial.print(hums.maximum(), 1);
    Serial.print(F(" desv="));  Serial.println(hums.stddev(), 2);

    // Histograma: cuántas lecturas de temperatura caen en cada grado.
    int tMin = (int)floor(temps.minimum());
    int tMax = (int)floor(temps.maximum());
    Serial.println(F("Histograma de temperatura:"));
    for (int g = tMin; g <= tMax; g++) {
      uint8_t cuenta = 0;
      for (int i = 0; i < temps.getCount(); i++) {
        if ((int)floor(temps.get(i)) == g) cuenta++;
      }
      Serial.print(F("  ")); Serial.print(g); Serial.print(F("C: "));
      for (uint8_t k = 0; k < cuenta; k++) Serial.print('#');
      Serial.print(' '); Serial.println(cuenta);
    }
  } else {
    Serial.println(F("Sin datos del DHT11"));
  }

  if (luz.getCount() > 0) {
    Serial.print(F("Luz   media=")); Serial.print(luz.mean(), 1);
    Serial.print(F(" min=")); Serial.print(luz.minimum());
    Serial.print(F(" max=")); Serial.print(luz.maximum());
    Serial.print(F(" nivel=")); Serial.println(nivelLuz());
  }
  if (ruido.getCount() > 0) {
    Serial.print(F("Ruido media=")); Serial.print(ruido.mean(), 1);
    Serial.print(F(" desv=")); Serial.print(ruido.stddev(), 1);
    Serial.print(F(" max=")); Serial.print(ruido.maximum());
  }
  Serial.print(F(" | pico desde la ultima consulta=")); Serial.println(picoRuido);
  picoRuido = 0;
  Serial.print(F("Hall  lectura=")); Serial.print(analogRead(PIN_HALL));
  Serial.print(F(" puerta=")); Serial.println(abierta ? F("ABIERTA") : F("cerrada"));
}
