#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pantalla LCD 16x2 I2C (prueba 0x3F si 0x27 no muestra nada)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pines de humedad del suelo y módulo relé
const int PIN_SENSOR = A0;
const int PIN_RELE   = 9;

// Calibración del sensor de humedad (0% seco a 100% húmedo)
const int VALOR_SECO   = 850;
const int VALOR_HUMEDO = 350;

// Rango promedio recomendado de humedad para lentejas (%)
const int HUMEDAD_MINIMA = 60; // Enciende el motor si baja de 60%
const int HUMEDAD_MAXIMA = 75; // Deja de regar al alcanzar 75%

// Tiempos de riego y absorción (en milisegundos)
const unsigned long TIEMPO_PULSO_RIEGO = 1000; // 1 segundo de bomba activa por ciclo
const unsigned long TIEMPO_ABSORCION   = 2000; // 2 segundos apagado para absorber

// Cantidad de lecturas para sacar el promedio de humedad
const int NUM_MUESTRAS = 10;

// Cambia a false si tu módulo relé activa con HIGH
const bool RELE_ACTIVO_EN_BAJO = true;

// Nombre en pantalla
char planta[] = "lentejas";

bool estadoRiegoActivo = false; // Indica si el sistema está en ciclo de riego

void encenderBomba(bool encender) {
  if (RELE_ACTIVO_EN_BAJO) {
    digitalWrite(PIN_RELE, encender ? LOW : HIGH);
  } else {
    digitalWrite(PIN_RELE, encender ? HIGH : LOW);
  }
}

int leerPromedioHumedad() {
  long sumaPorcentaje = 0;

  for (int i = 0; i < NUM_MUESTRAS; i++) {
    int lecturaCruda = analogRead(PIN_SENSOR);
    int porcentaje = map(lecturaCruda, VALOR_SECO, VALOR_HUMEDO, 0, 100);
    porcentaje = constrain(porcentaje, 0, 100);
    sumaPorcentaje += porcentaje;
    delay(20);
  }

  return (int)(sumaPorcentaje / NUM_MUESTRAS);
}

void actualizarPantalla(int promedioHumedad, bool bombaEncendida) {
  // Línea 0: lentejas = XX%
  lcd.setCursor(0, 0);
  lcd.print(planta);
  lcd.print(" = ");
  lcd.print(promedioHumedad);
  lcd.print("%      ");

  // Línea 1: estado del motor de agua
  lcd.setCursor(0, 1);
  lcd.print("Motor: ");
  lcd.print(bombaEncendida ? "ENCENDIDO " : "APAGADO   ");
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_RELE, OUTPUT);
  encenderBomba(false);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Cultivo: ");
  lcd.print(planta);
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(1500);
  lcd.clear();
}

void loop() {
  int promedioHumedad = leerPromedioHumedad();

  if (promedioHumedad < HUMEDAD_MINIMA) {
    estadoRiegoActivo = true;
  } else if (promedioHumedad >= HUMEDAD_MAXIMA) {
    estadoRiegoActivo = false;
  }

  bool bombaEncendida = false;

  if (estadoRiegoActivo) {
    // 1. Enciende el motor un pulso corto
    bombaEncendida = true;
    encenderBomba(true);
    actualizarPantalla(promedioHumedad, bombaEncendida);

    Serial.print(planta);
    Serial.print(" prom = ");
    Serial.print(promedioHumedad);
    Serial.println("% | Relé: ON (regando)");

    delay(TIEMPO_PULSO_RIEGO);

    // 2. Apaga el motor 2 segundos para que el sustrato absorba
    bombaEncendida = false;
    encenderBomba(false);
    actualizarPantalla(promedioHumedad, bombaEncendida);

    Serial.print(planta);
    Serial.print(" prom = ");
    Serial.print(promedioHumedad);
    Serial.println("% | Relé: OFF (absorbiendo 2s)");

    delay(TIEMPO_ABSORCION);
  } else {
    bombaEncendida = false;
    encenderBomba(false);
    actualizarPantalla(promedioHumedad, bombaEncendida);

    Serial.print(planta);
    Serial.print(" prom = ");
    Serial.print(promedioHumedad);
    Serial.println("% | Relé: OFF");

    delay(1000);
  }
}
