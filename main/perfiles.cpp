/**
 * @file perfiles.cpp
 * @brief Implementación de usuarios en EEPROM, validación y hora con millis().
 */
#include "perfiles.h"
#include <EEPROM.h>

// ---------------- Distribución de la EEPROM ----------------
#define DIR_MARCA     0       ///< Dirección de la marca de inicialización
#define VALOR_MARCA   0xC0F2  ///< Si cambia la estructura, cambiar este valor para reescribir
#define DIR_USUARIOS  16      ///< Dirección del primer usuario
#define TAM_USUARIO   64      ///< Espacio reservado por usuario

static Usuario usuarios[NUM_USUARIOS];

// Desfase en minutos que se suma a millis() para obtener la hora del día.
static int32_t desfaseMin = (int32_t)HORA_INICIAL * 60;

// Usuarios por defecto (Tabla 1 del informe). UIDs leídos con DumpInfo.
static const Usuario POR_DEFECTO[NUM_USUARIOS] = {
  // uid                        nombre         clave    anterior usos inicio  fin    met   clo
  { {0xA1, 0x9C, 0x54, 0x66}, "Gerente",     "1234",  "",      0,   0,      1439,  1.0f, 1.0f },
  { {0x00, 0x48, 0x27, 0x53}, "Coordin.",   "5678",  "",      0,   7 * 60, 19 * 60, 1.2f, 0.7f },
  { {0x3C, 0xBA, 0x76, 0xDC}, "Operario",    "2468",  "",      0,   6 * 60, 14 * 60, 1.6f, 0.5f },
};

static int direccion(int8_t idx) {
  return DIR_USUARIOS + idx * TAM_USUARIO;
}

static void guardar(int8_t idx) {
  // put() solo escribe los bytes que cambiaron: cuida la vida útil de la EEPROM.
  EEPROM.put(direccion(idx), usuarios[idx]);
}

void restaurarUsuarios() {
  for (int8_t i = 0; i < NUM_USUARIOS; i++) {
    usuarios[i] = POR_DEFECTO[i];
    guardar(i);
  }
  EEPROM.put(DIR_MARCA, (uint16_t)VALOR_MARCA);
}

void iniciarPerfiles() {
  uint16_t marca;
  EEPROM.get(DIR_MARCA, marca);
  if (marca != VALOR_MARCA) {
    restaurarUsuarios();           // Primer encendido
  } else {
    for (int8_t i = 0; i < NUM_USUARIOS; i++) {
      EEPROM.get(direccion(i), usuarios[i]);
    }
  }
}

int8_t buscarUsuario(const byte uid[4]) {
  for (int8_t i = 0; i < NUM_USUARIOS; i++) {
    if (memcmp(uid, usuarios[i].uid, 4) == 0) return i;
  }
  return -1;
}

bool enHorario(int8_t idx) {
  uint16_t ahora = minutosDelDia();
  return ahora >= usuarios[idx].horaInicio && ahora <= usuarios[idx].horaFin;
}

bool claveCorrecta(int8_t idx, const char *clave) {
  return strcmp(clave, usuarios[idx].clave) == 0;
}

bool claveNuevaValida(int8_t idx, const char *nueva) {
  size_t n = strlen(nueva);
  if (n < CLAVE_MIN || n > CLAVE_MAX) return false;
  for (size_t i = 0; i < n; i++) {
    if (nueva[i] < '0' || nueva[i] > '9') return false;
  }
  if (strcmp(nueva, usuarios[idx].clave) == 0) return false;
  if (strcmp(nueva, usuarios[idx].claveAnterior) == 0) return false;
  return true;
}

void cambiarClave(int8_t idx, const char *nueva) {
  strcpy(usuarios[idx].claveAnterior, usuarios[idx].clave);
  strncpy(usuarios[idx].clave, nueva, CLAVE_MAX);
  usuarios[idx].clave[CLAVE_MAX] = '\0';
  usuarios[idx].usos = 1;          // Este ingreso cuenta como el primer uso
  guardar(idx);
}

bool debeCambiarClave(int8_t idx) {
  return usuarios[idx].usos >= MAX_USOS_CLAVE;
}

void registrarUso(int8_t idx) {
  if (usuarios[idx].usos < 255) usuarios[idx].usos++;
  guardar(idx);
}

const Usuario &usuario(int8_t idx) {
  return usuarios[idx];
}

// ---------------- Hora ----------------

static uint32_t minutosTotales() {
  return (uint32_t)(desfaseMin + (int32_t)(millis() / 60000UL));
}

uint16_t minutosDelDia() {
  return minutosTotales() % 1440UL;
}

uint16_t diaActual() {
  return minutosTotales() / 1440UL;
}

void ajustarHora(uint8_t hora, uint8_t minuto) {
  // Se busca un desfase tal que desfase + minutos_transcurridos = dia*1440 + hora_deseada.
  // Se conserva el día actual para no reiniciar el contador de ingresos.
  int32_t transcurrido = (int32_t)(millis() / 60000UL);
  int32_t dia = (int32_t)diaActual();
  desfaseMin = dia * 1440L + (int32_t)hora * 60 + minuto - transcurrido;
}

void imprimirUsuarios() {
  uint16_t m = minutosDelDia();
  Serial.print(F("Hora del sistema: "));
  if (m / 60 < 10) Serial.print('0');
  Serial.print(m / 60); Serial.print(':');
  if (m % 60 < 10) Serial.print('0');
  Serial.println(m % 60);
  for (int8_t i = 0; i < NUM_USUARIOS; i++) {
    const Usuario &u = usuarios[i];
    Serial.print(i); Serial.print(F(") ")); Serial.print(u.nombre);
    Serial.print(F("  UID "));
    for (uint8_t k = 0; k < 4; k++) {
      if (u.uid[k] < 0x10) Serial.print('0');
      Serial.print(u.uid[k], HEX); Serial.print(' ');
    }
    Serial.print(F(" usos=")); Serial.print(u.usos);
    Serial.print(F(" horario=")); Serial.print(u.horaInicio / 60); Serial.print(F("h-"));
    Serial.print(u.horaFin / 60); Serial.print(F("h"));
    Serial.print(F(" en horario=")); Serial.println(enHorario(i) ? F("si") : F("no"));
  }
}
