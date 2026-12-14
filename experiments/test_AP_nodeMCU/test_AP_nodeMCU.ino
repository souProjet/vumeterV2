#include <ESP8266WiFi.h>

const char *ssid = "😎 VUMETER 😎";

IPAddress local_IP(192,168,4,22);
IPAddress gateway(192,168,4,9);
IPAddress subnet(255,255,255,0);

void setup()
{
 	Serial.begin(115200);
 	Serial.println();

 	Serial.print("Configuration du point d'accès ... ");
 	Serial.println(WiFi.softAPConfig(local_IP, gateway, subnet) ? "Prêt" : "Échec");

 	Serial.print("Démarrage du point d'accès ... ");
 	Serial.println(WiFi.softAP(ssid) ? "Prêt" : "Échec");
 	
 	Serial.print("Adresse IP du point d'accès: ");
 	Serial.println(WiFi.softAPIP());
}

void loop() {

}

