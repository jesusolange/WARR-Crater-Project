#include <Arduino.h>
#include <HX711.h>        // Lib HX711 (bogde)
#include <Preferences.h>  // NVS from esp32

// =================== PINES ===================
// HX711 -> ESP32
//   VCC -> 3.3V
//   GND -> GND
//   DT  -> PIN_DT
//   SCK -> PIN_SCK
const int PIN_DT  = 21;   // DT
const int PIN_SCK = 22;   // SCK


HX711       scale;
Preferences prefs;

// Calibration: gramms = (raw - offset) / factor
//offset: what the sensor reads without any weight
//factor:from raw data to gramms
//AVG_SAMPLES: number of average lecturesd (+=+ stablill)
long  offset = 0;       
float factor = 1.0f;    


const int AVG_SAMPLES = 10;

String cmd;

//tare: taking out the weight of the plate itself to just get the 
//value of the main thing weight 

// ---------- Utilidades ----------
void printHelp() {
  Serial.println(F("\nCommands:"));
  Serial.println(F("  t           -> tare"));
  Serial.println(F("  cal NNNN    -> calibrate with NNNN grams (ex: cal 1000)"));
  Serial.println(F("  raw         -> show average raw reading"));
  Serial.println(F("  save        -> store offset and scale factor in memory (NVS)"));
  Serial.println(F("  load        -> load offset and scale factor from memory (NVS)"));
  Serial.println(F("  resetcal    -> erase saved calibration"));
  Serial.println(F("  help        -> this help message\n"));
}

//dotare= put the weight in null
void doTare() {
  scale.tare();                    // internal zero se (lib)
  offset = scale.get_offset();     // store the offset for our calculations
  Serial.print(F("Tara OK. offset = ")); Serial.println(offset);
}

// to not to do the tare each time that the esp32 is reiniciated
void doSave() {
  prefs.begin("hx711", false);
  prefs.putLong("offset", offset);
  prefs.putFloat("factor", factor);
  prefs.end();
  Serial.println(F("Calibration saved in NVS."));
}

void doCalibrate(long refGrams) {
  if (refGrams <= 0) { Serial.println(F("Invalid Value. Use: cal 1000")); return; }
  long raw = scale.read_average(15);         // read raw data in average (to reduce noise)
  long net = raw - offset;                   // take out the tare
  if (net == 0) { Serial.println(F("There is no weight added.")); return; }
  factor = (float)net / (float)refGrams;     // raw data into gramms
  Serial.print(F("Calibrated factor = ")); Serial.println(factor, 6);
  doSave();
}

// to save the calibration data
void doLoad() {
  prefs.begin("hx711", true);
  bool hasOffset = prefs.isKey("offset");
  bool hasFactor = prefs.isKey("factor");
  if (hasOffset && hasFactor) {
    offset = prefs.getLong("offset", 0);
    factor = prefs.getFloat("factor", 1.0f);
    Serial.print(F("Charged. offset=")); Serial.print(offset);
    Serial.print(F(" factor=")); Serial.println(factor, 6);
  } else {
    Serial.println(F("There is not calibration saved"));
  }
  prefs.end();
}

void doResetCal() {
  prefs.begin("hx711", false);
  prefs.remove("offset");
  prefs.remove("factor");
  prefs.end();
  offset = 0; factor = 1.0f;
  Serial.println(F("Calibration erased. offset=0, factor=1."));
}

void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (cmd.length() == 0) return;

      if (cmd == "t")                doTare();
      else if (cmd == "raw")        { long r = scale.read_average(AVG_SAMPLES); Serial.print(F("raw=")); Serial.println(r); }
      else if (cmd.startsWith("cal ")) { long g = cmd.substring(4).toInt(); doCalibrate(g); }
      else if (cmd == "save")       doSave();
      else if (cmd == "load")       doLoad();
      else if (cmd == "resetcal")   doResetCal();
      else if (cmd == "help")       printHelp();
      else                          Serial.println(F("Comand not recognized. Write 'help'."));
      cmd = "";
    } else {
      cmd += c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  // Serial.println(F("\nESP32 + HX711 (PW6D 10kg)"));

  // Init HX711 (Chanel A, gain 128 by default)
  scale.begin(PIN_DT, PIN_SCK);
  delay(300);

  // try to charge previous calibration
  doLoad();

   // printHelp();
  // Serial.println(F("Step 1) Type 't' with the scale empty (TARE)"));
  // Serial.println(F("Step 2) Place a known weight and type 'cal 1000' (or the value you have)"));
  // Serial.println(F("Optional) Type 'save' to store calibration\n"));

}

bool listo = false;   // calib ready

void loop() {
  handleSerial();   // serial 

  if (!listo) {
    // if calibrated: done
    if (factor != 1.0f) {
      listo = true;
      Serial.println(F("Calibration done. Start messurement...\n"));
    }
    delay(200);
    return;   // still not printing yet
  }

  long raw = scale.read_average(AVG_SAMPLES);
  float gramos = (raw - offset) / factor;
  if (fabs(gramos) < 5.0) gramos = 0.0;  // death zone ±5g
  float kg = gramos / 1000.0f;

  // Serial.print(F("g: ")); 
  Serial.println(gramos, 2);
  // Serial.print(F(" | kg: ")); Serial.print(kg, 4);
  // Serial.print(F(" | raw: ")); Serial.println(raw);

  delay(1000); // print each sec
}
