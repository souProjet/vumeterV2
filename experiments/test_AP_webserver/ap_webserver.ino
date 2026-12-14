#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char *ssid = "😎 VUMETER 😎";  // SSID du point d'accès
IPAddress local_IP(192,168,4,22);    // Adresse IP locale du point d'accès
IPAddress gateway(192,168,4,9);      // Adresse IP de la passerelle
IPAddress subnet(255,255,255,0);     // Masque de sous-réseau

ESP8266WebServer server(80);

String getHTMLContent() {
  String htmlContent = "";
  File file = SPIFFS.open("/webpage.html", "r");
  
  if (file) {
    while (file.available()) {
      htmlContent += (char)file.read();
    }
    file.close();
  }
  
  return htmlContent;
}

void handleRoot() {
  String htmlContent = getHTMLContent();
  server.send(200, "text/html", htmlContent);
}

void setup() {
  Serial.begin(115200);

  // Mettre le NodeMCU en mode AP
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_IP, gateway, subnet);
  WiFi.softAP(ssid);

  // Initialiser le système de fichiers SPIFFS
  if (!SPIFFS.begin()) {
    Serial.println("Erreur lors de l'initialisation du système de fichiers SPIFFS");
    return;
  }

  // Configuration du serveur web
  server.on("/", HTTP_GET, handleRoot);

  // Démarrer le serveur
  server.begin();

  Serial.println("NodeMCU en mode point d'accès (AP)");
  Serial.print("Adresse IP : ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  // Gérer les requêtes du serveur
  server.handleClient();
}
