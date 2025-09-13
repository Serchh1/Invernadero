#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <sensor_temp.h>
#include <motorVibrador.h>

#define PINLDR 32
#define PINVENT 13
#define PINHEATER 12
#define PINDHT11 25
#define PINPUMP 14
#define PINSENSORHUM 33

const char *ssid = "Autoria";
const char *password = "Brayan123";

WebServer server(80);
SensorDHT11 mySensor(PINDHT11);
motorVibrador vent(PINVENT), pump(PINPUMP);

float temperature = 0;
float humidity = 0;
int lightIntensity = 0;
int ground = 0;
float desiredTemperature = 25.0; // Temperatura por defecto
bool inSettingsPage = false; // Indica la página activa

float readDHTTemperature();
float readDHTHumidity();
float readLight();
bool readGround();

void handleRoot();
void handleSetTemperature();
void handleSwitchPage();

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PINHEATER, OUTPUT);
  pinMode(PINSENSORHUM, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("Conectando al WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado exitosamente!");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("invernaderoUTL")) {
    Serial.println("Ingresa a: http://invernaderoUTL.local");
  } else {
    Serial.println("Error al iniciar mDNS.");
  }

  // Rutas del servidor
  server.on("/", handleRoot);
  server.on("/setTemp", handleSetTemperature);
  server.on("/switchPage", handleSwitchPage);

  server.begin();
  Serial.println("Servidor listo");
}

void loop() {
  mySensor.readData();
  server.handleClient();
  delay(2); // Permite al CPU manejar otras tareas
}

void handleRoot() 
{
  char msg[2000]; // Aumentar el tamaño del buffer para incluir el botón

  snprintf(msg, 2000,
           "<html>\
  <head>\
    <meta http-equiv='refresh' content='1'/>\
    <meta name='viewport' content='width=device-width, initial-scale=1'>\
    <link rel='stylesheet' href='https://use.fontawesome.com/releases/v5.7.2/css/all.css' integrity='sha384-fnmOCqbTlWIlj8LyTjo7mOUStjsKC4pOpQbqyi7RrhN7udi9RwhKkMHpvLbHG9Sr' crossorigin='anonymous'>\
    <title>Proyecto Invernadero</title>\
    <style>\
    html { font-family: Arial; display: inline-block; margin: 0px auto; text-align: center; }\
    h2 { font-size: 3.0rem; }\
    p { font-size: 3.0rem; }\
    .units { font-size: 1.2rem; }\
    .dht-labels { font-size: 1.5rem; vertical-align: middle; padding-bottom: 15px; }\
    .button { background-color: #4CAF50; color: white; border: none; padding: 10px 20px; text-align: center; text-decoration: none; display: inline-block; font-size: 1.5rem; margin: 10px auto; cursor: pointer; border-radius: 5px; }\
    </style>\
  </head>\
  <body>\
      <h2>Invernadero WiFi</h2>\
      <p>\
        <i class='fas fa-thermometer-half' style='color:#ca3517;'></i>\
        <span class='dht-labels'>Temperatura</span>\
        <span>%.2f</span>\
        <sup class='units'>&deg;C</sup>\
      </p>\
      <p>\
        <i class='fas fa-tint' style='color:#00add6;'></i>\
        <span class='dht-labels'>Humedad</span>\
        <span>%.2f</span>\
        <sup class='units'>&percnt;</sup>\
      </p>\
      <p>\
        <i class='fas fa-lightbulb' style='color:#ffd700;'></i>\
        <span class='dht-labels'>Ilumi+++++++++++++++++++++++++++++++++++++++nacion</span>\
        <span>%.2f</span>\
        <sup class='units'>&percnt;</sup>\
      </p>\
      <p>\
        <i class='fas fa-leaf' style='color:#27ae60;'></i>\
        <span class='dht-labels'>Tierra</span>\
        <span>%s</span>\
      </p>\
      <form action='/setTemp' method='get'>\
        <button class='button' type='submit'>Configurar Temperatura</button>\
      </form>\
  </body>\
</html>",
           readDHTTemperature(), readDHTHumidity(), readLight(), readGround() ? "Humeda" : "Seca");
  server.send(200, "text/html", msg);
}

void handleSetTemperature() {
  // Verifica si el parámetro "temp" está en la solicitud
  if (server.hasArg("temp")) {
    float newTemp = server.arg("temp").toFloat();
    if (newTemp >= 10 && newTemp <= 100) { // Rango válido de temperatura
      desiredTemperature = newTemp;
    }
  }

  char msg[1500];
  snprintf(msg, 1500,
           "<html>\
  <head>\
    <meta name='viewport' content='width=device-width, initial-scale=1'>\
    <title>ESP32 Configuracion</title>\
    <style>\
    html { font-family: Arial; display: inline-block; margin: 0px auto; text-align: center; }\
    h2 { font-size: 3.0rem; }\
    p { font-size: 2.0rem; }\
    .button { background-color: #4CAF50; color: white; border: none; padding: 10px 20px; text-align: center; text-decoration: none; display: inline-block; font-size: 1.5rem; margin: 4px 2px; cursor: pointer; }\
    </style>\
  </head>\
  <body>\
      <h2>Configurar Temperatura</h2>\
      <p>Temperatura actual: %.2f &deg;C</p>\
      <p>Temperatura deseada: %.2f &deg;C</p>\
      <form action='/setTemp' method='get'>\
        <label for='temp'>Establecer temperatura deseada:</label>\
        <input type='number' id='temp' name='temp' min='10' max='100' step='1'>\
        <button class='button' type='submit'>Establecer</button>\
      </form>\
      <form action='/switchPage' method='get'>\
        <button class='button' type='submit'>Volver</button>\
      </form>\
  </body>\
</html>",
           readDHTTemperature(), desiredTemperature);
  server.send(200, "text/html", msg);
}

void handleSwitchPage() 
{
  inSettingsPage = !inSettingsPage;
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

float readDHTTemperature() 
{
  float t = mySensor.getTemperature();
  if (isnan(t)) return -1;
  if (t > desiredTemperature) {
    digitalWrite(PINHEATER, LOW);
    vent.controlmotor(ON);
  } else if (t < desiredTemperature) {
    digitalWrite(PINHEATER, HIGH);
    vent.controlmotor(OFF);
  } else {
    digitalWrite(PINHEATER, LOW);
    vent.controlmotor(OFF);
  }
  return t;
}

float readDHTHumidity() {
  float h = mySensor.getHumidity();
  return isnan(h) ? -1 : h;
}

float readLight() {
  int lightIntensity = analogRead(PINLDR);
  return map(lightIntensity, 0, 4095, 0, 100);
}

bool readGround() 
{ bool g = !digitalRead(PINSENSORHUM);
  if (g == 1)
  {
    pump.controlmotor(OFF);
  }
  else
  {
    pump.controlmotor(ON);
  }
  return g; 
}