#include <Keypad.h>

// näppäimistön alustaminen
// ks. https://lastminuteengineers.com/arduino-keypad-tutorial/
const byte ROWS = 4; 
const byte COLS = 4; 

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// yhdistä näppäimistön näppäimet arduinon pinneihin
byte rowPins[ROWS] = {12,11,10,9}; // rivit
byte colPins[COLS] = {8,7,6,5};    // sarakkeet

// Luo Keypad-olio
Keypad keypad = Keypad( 
  makeKeymap(keys), 
  rowPins, colPins, 
  ROWS, 
  COLS 
);

// järjestelmän salasana
const char* salasana = "519";
// salasanan syötteen indeksi
int salasanaIndeksi;
// käyttäjän syötteen indeksi
int syoteIndeksi;
// validiKayttaja on tosi jos salasana syötetään oikein
bool validiKayttaja;
// näppäimistöltä painettu näppäin
char key;

// määritä vakiot pinneille
const int PIN_BUZZER = A1;
const int PIN_RGB_RED = A3;
const int PIN_RGB_GREEN = A2;
const int PIN_RGB_BLUE = A4;
const int PIN_PIR = 13;
const int PIN_BUTTON = 2;
const int PIN_POTENTIOMETER = A0;

// määritä tila-muuttuja ja tilavakiot
int tila;
const int TILA_ALUSTA_VALVONTA = 0;
const int TILA_VALVONTA = 1;
const int TILA_HALYTYS = 2;
const int TILA_VALVONTA_POIS_PAALTA = 4;

// byte-tyyppi, koska rgb-arvo on välillä [0,255]
byte greenValue;
byte redValue;

// ledien vilkutus-viive
int VIIVE_LED = 300;
// odota 5 sekuntia ennenkuin siirrytään valvonta-tilaan
int VIIVE_TILASIIRTYMA = 5000;
float prevTimeLed;
float prevTimeTila;

// funktio rgb-ledin värin asettamiseen
void asetaRgb(int red, int green, int blue) {
  analogWrite(PIN_RGB_RED, red);
  analogWrite(PIN_RGB_GREEN, green);
  analogWrite(PIN_RGB_BLUE, blue);
}

// aseta valvonta pois tai päälle
void asetaValvonnanTila()
{
  // vain salasanan oikein syöttänyt käyttäjä voi muuttaa valvonnan tilaa
  if (validiKayttaja) {
    // kytke valvonta pois päältä
    if (tila == TILA_VALVONTA ||
        tila == TILA_ALUSTA_VALVONTA) {
      tila = TILA_VALVONTA_POIS_PAALTA;
      prevTimeTila = millis();
    }
    // kytke valvonta takaisin päälle ja kirjaa käyttäjä ulos
    else if (tila == TILA_VALVONTA_POIS_PAALTA) {
      tila = TILA_ALUSTA_VALVONTA;
      prevTimeTila = millis();
      validiKayttaja = false;
    }
  }
}

void setup()
{
  // alusta pinnit INPUT/OUTPUT-modeen
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BUTTON, INPUT);
  pinMode(PIN_POTENTIOMETER, INPUT);
  
  // kiinnitä nollaaHalytys-keskeytyskäsittelijä painonappiin 1
  attachInterrupt(
    digitalPinToInterrupt(PIN_BUTTON), 
    asetaValvonnanTila,
    FALLING
  );
  
  // käyttäjän syötteen indeksiä kasvatetaan kun käyttäjä painaa näppäimistön painiketta
  syoteIndeksi = 0;
  // salasananIndeksi:ä kasvatetaan kun syötetään oikea merkki salasanasta
  salasanaIndeksi = 0;
  
  // vihreää ja punaista lediä vilkutetaan,
  // joten tila-funktiot muokkaavat näiden muuttujien arvoja
  greenValue = 255;
  redValue = 255;
  
  validiKayttaja = false;
  
  prevTimeLed = millis();
  prevTimeTila = millis();
  
  // alusta oletustila
  tila = TILA_ALUSTA_VALVONTA;
  
  // avaa yhteys sarjaporttiin
  Serial.begin(9600);
}

void tila_alusta_valvonta()
{
  // sammuta piezo-kaiutin
  noTone(PIN_BUZZER);
  
  // nollaa salasanan syöttöön liittyvät tiedot
  salasanaIndeksi = 0;
  syoteIndeksi = 0;
  
  if (millis() - prevTimeLed >= VIIVE_LED) {
    prevTimeLed = millis();
  	// vilkuta vihreää valoa ledissä
  	asetaRgb(0, greenValue, 0);
    greenValue = ~greenValue;
  }
  
  // siirry TILA_ALUSTA_VALVONTA -> TILA_VALVONTA
  if (millis() - prevTimeTila >= VIIVE_TILASIIRTYMA) {
    prevTimeTila = millis();
  	tila = TILA_VALVONTA;
  }
}

void tila_valvonta()
{ 
  // aseta ledin valoksi vihreä
  asetaRgb(0, 255, 0);
  
  int pirValue = digitalRead(PIN_PIR);
  
  // jos PIR-sensori havaitsee liikettä niin aseta hälytys päälle
  if (pirValue == HIGH) {
    tila = TILA_HALYTYS;
  } 
}

void tila_halytys()
{
  int potValue = analogRead(PIN_POTENTIOMETER);
  
  // aseta piezo-kaiutin päälle
  // aseta taajuudeksi potentiometrin arvo
  tone(PIN_BUZZER, potValue); 
  
  if (millis() - prevTimeLed >= VIIVE_LED) {
    prevTimeLed = millis();
  	// väläytä rgb lediä punaisena
    asetaRgb(redValue, 0, 0);
  	analogWrite(PIN_RGB_RED, redValue);
  	redValue = ~redValue;
  }
  
  // lue näppämistön syöte
  key = keypad.getKey();
  // jos syöte annettu
  if (key) {
    // C-näppäin tyhjentää syötön, jotta salasanan syöttöä
    // voi yrittää uudestaan
    if (key == 'C') {
      syoteIndeksi = 0;
      salasanaIndeksi = 0;
    } else {
      // kasvata syoteIndeksi:ä
      syoteIndeksi++; 

      // jos syötetty merkki on oikein
      if (key == salasana[salasanaIndeksi]) {
        // kasvat salasasanaIndeksi:ä
        salasanaIndeksi++; 
      }
    }
  }
  
  // jos salasana on syötetty oikein
  if (salasanaIndeksi == strlen(salasana) &&
      syoteIndeksi == strlen(salasana)) {
    // kirjaa käyttäjä sisään
    validiKayttaja = true;
    // siirry tilaan TILA_ALUSTA_VALVONTA
    tila = TILA_ALUSTA_VALVONTA;
    prevTimeTila = millis();
  } 
}

void tila_valvonta_pois_paalta()
{
  // sammuta piezo-kaiutin
  noTone(PIN_BUZZER);
  // laita ledin väriksi sininen
  asetaRgb(0, 0, 255);
}


void loop()
{  
  switch (tila) {
    case TILA_ALUSTA_VALVONTA:
      tila_alusta_valvonta();
      break;
    case TILA_VALVONTA:
      tila_valvonta();
      break; 
    case TILA_HALYTYS:
      tila_halytys();
      break;
    case TILA_VALVONTA_POIS_PAALTA:
      tila_valvonta_pois_paalta();
      break;
    default:
      Serial.print("Virheellinen tila: "); Serial.println(tila);
      break;
  }
}