/**
 * @file interfaz.cpp
 * @brief Implementación de la pantalla LCD I2C, el LED RGB y el buzzer.
 */
#include "interfaz.h"
#include "config.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Objeto de la pantalla. Es "static": solo existe dentro de este archivo.
static LiquidCrystal_I2C lcd(LCD_DIR, LCD_COLUMNAS, LCD_FILAS);

// Última línea escrita en cada fila. Sirve para no reescribir lo mismo:
// por I2C cada carácter tarda, y reescribir sin cambios hace parpadear la pantalla.
static char ultimaLinea[LCD_FILAS][LCD_COLUMNAS + 1];

// Estado interno del parpadeo y la sirena.
static bool rojoEncendido = false;
static bool tonoAlto = false;

// ---------------------------------------------------------------------------
// Función interna: escribe una fila completa, rellenando con espacios.
// Rellenar evita que queden restos del texto anterior sin usar clear().
// ---------------------------------------------------------------------------
static void escribirLinea(uint8_t fila, const char *texto) {
  char buf[LCD_COLUMNAS + 1];
  uint8_t i = 0;
  while (i < LCD_COLUMNAS && texto[i] != '\0') {
    buf[i] = texto[i];
    i++;
  }
  while (i < LCD_COLUMNAS) {
    buf[i++] = ' ';
  }
  buf[LCD_COLUMNAS] = '\0';

  if (strcmp(buf, ultimaLinea[fila]) == 0) return;  // Nada cambió
  strcpy(ultimaLinea[fila], buf);

  lcd.setCursor(0, fila);
  lcd.print(buf);
}

// ======================= Inicio =======================

void iniciarInterfaz() {
  lcd.init();
  lcd.backlight();
  limpiarPantalla();

  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  ledApagar();
  buzzerApagar();
}

// ======================= Pantalla =======================

void mostrarEstado(const char *cod, const char *detalle) {
  char buf[LCD_COLUMNAS + 1];
  snprintf(buf, sizeof(buf), "%s %s", cod, detalle);
  escribirLinea(0, buf);
}

void mostrarAmbiente(const char *cod, float t, float hr) {
  // En Arduino, snprintf NO soporta %f: los decimales se convierten con dtostrf.
  char sT[6];
  dtostrf(t, 4, 1, sT);  // ancho 4, 1 decimal -> "24.6"
  char buf[LCD_COLUMNAS + 1];
  snprintf(buf, sizeof(buf), "%s %sC %d%%", cod, sT, (int)(hr + 0.5));
  escribirLinea(0, buf);
}

void mostrarMensaje(const char *msg) {
  escribirLinea(1, msg);
}

void mostrarCuenta(const char *msg, uint8_t seg) {
  char buf[LCD_COLUMNAS + 1];
  snprintf(buf, sizeof(buf), "%s %us", msg, seg);
  escribirLinea(1, buf);
}

void mostrarClave(const char *prefijo, uint8_t n) {
  char buf[LCD_COLUMNAS + 1];
  int i = snprintf(buf, sizeof(buf), "%s ", prefijo);
  if (i > LCD_COLUMNAS) i = LCD_COLUMNAS;
  for (uint8_t k = 0; k < n && i < LCD_COLUMNAS; k++) {
    buf[i++] = '*';
  }
  buf[i] = '\0';
  escribirLinea(1, buf);
}

void mostrarConfort(float pmv, float ppd) {
  char sP[6];
  dtostrf(pmv, 4, 1, sP);
  // dtostrf no pone el "+" en positivos; lo agregamos para que se lea "PMV+0.3".
  char buf[LCD_COLUMNAS + 1];
  snprintf(buf, sizeof(buf), "PMV%s%s PPD %d%%", (pmv >= 0 ? "+" : ""), sP + (sP[0] == ' ' ? 1 : 0), (int)(ppd + 0.5f));
  escribirLinea(1, buf);
}

void limpiarPantalla() {
  lcd.clear();
  for (uint8_t f = 0; f < LCD_FILAS; f++) {
    ultimaLinea[f][0] = '\0';  // Olvidar el contenido, para que la próxima escritura sí se haga
  }
}

// ======================= LED RGB =======================

void ledRGB(byte r, byte g, byte b) {
  analogWrite(PIN_LED_R, r);
  analogWrite(PIN_LED_G, g);
  analogWrite(PIN_LED_B, b);  // Pin 48 sin PWM: 0 apaga, >=128 enciende
}

void ledApagar() {
  ledRGB(0, 0, 0);
  rojoEncendido = false;
}

void parpadeoRojo() {
  rojoEncendido = !rojoEncendido;
  ledRGB(rojoEncendido ? 255 : 0, 0, 0);
}

// ======================= Buzzer =======================
// tone(pin, frecuencia, duración) NO bloquea: el buzzer suena mientras
// el programa sigue corriendo, y se apaga solo al acabar la duración.

void tonoOK() {
  tone(PIN_BUZZER, 1500, 200);
}

void tonoError() {
  tone(PIN_BUZZER, 300, 400);
}

void clicTecla() {
  tone(PIN_BUZZER, 2000, 20);
}

void sirena() {
  tonoAlto = !tonoAlto;
  tone(PIN_BUZZER, tonoAlto ? 1300 : 800);  // Sin duración: suena hasta el próximo cambio
}

void pitido() {
  tone(PIN_BUZZER, 1000, 100);
}

void buzzerApagar() {
  noTone(PIN_BUZZER);
  tonoAlto = false;
}
