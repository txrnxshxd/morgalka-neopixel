#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

bool ledState = false;
uint8_t brightness = 50;

ESP8266WebServer server(80);

#define LED_IN 12

#ifdef __AVR__
#include <avr/power.h> // Required for 16 MHz Adafruit Trinket
#endif
#define LED_COUNT 16
Adafruit_NeoPixel strip(LED_COUNT, LED_IN, NEO_GRB + NEO_KHZ800);

void colorWipe(uint32_t color, int wait) {
  for(int i=0; i<strip.numPixels(); i++) { // For each pixel in strip...
    strip.setPixelColor(i, color);         //  Set pixel's color (in RAM)
    strip.setPixelColor((strip.numPixels() - 1) - i, color);
    strip.show();                          //  Update strip to match
    delay(wait);                           //  Pause for a moment
  }
}

void ledSwitch() {
  if (ledState) {
    colorWipe(strip.Color(0,0,0), 30);
    ledState = false;
  }
  else {
    colorWipe(strip.Color(255,255,255), 30);
    ledState = true;
  } 
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/html", String(ledState));
}

void getLedState() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/html", String(ledState));
}

void setBrightness() {
  if (server.method() == HTTP_POST) {
    // Получаем значение из запроса
    String sliderValue = server.arg("sliderValue");
    brightness = sliderValue.toInt();

    if (brightness < 1) return;

    // Применяем яркость (например, к светодиодной ленте)
    strip.setBrightness(brightness);
    strip.show();

    // Отправляем ответ клиенту
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", "{\"status\":\"ok\",\"brightness\":" + String(brightness) + "}");
} else {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid request method\"}");
}
}

void getBrightness() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/html", String(brightness));
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_IN, OUTPUT);
    
    #if defined(__AVR_ATtiny85__) && (F_CPU == 16000000)
      clock_prescale_set(clock_div_1);
	#endif

  server.enableCORS(false);

  WiFi.begin("DIR-615-7315", "HomeNet@");

  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  server.on("/led_switch", ledSwitch);
  server.on("/led_state", getLedState);
  server.on("/set_brightness", HTTP_POST, setBrightness);
  server.on("/led_brightness", getBrightness);

  server.begin();

  strip.begin();           // INITIALIZE NeoPixel strip object (REQUIRED)
  strip.show();            // Turn OFF all pixels ASAP
  strip.setBrightness(brightness); // Set BRIGHTNESS to about 1/5 (max = 255)

}

void loop() {
  server.handleClient();
}
