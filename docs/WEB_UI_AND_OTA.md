# Interface Web, API HTTP, Sync UDP & Flash OTA

Le firmware embarque une **interface web autonome** (sans internet requis, icônes SVG inline) accessible directement depuis ton téléphone ou ton PC sur le réseau local.

![Aperçu de l'interface web embarquée](assets/webui_preview.png)

---

## 1. Accéder à l'interface web

Une fois connecté à ton Wi-Fi (configuré dans `code/wifi_config.h`) :
- Ouvre **`http://vumeter.local/`** (ou l'adresse IP affichée dans le moniteur série à `115200 bauds`).
- Pour le module compagnon ESP32 WS2815 : **`http://vumeter-line.local/`**.

### Commandes disponibles dans l'interface

- **3 onglets de profil** : **Son** (16 effets audio), **Déco** (16 ambiances), **Démo** (playlist curatée de 12 effets avec durée réglable).
- **Luminosité** (`0–255`), **Défilement auto** (`autoCycle` + intervalle en secondes).
- **Réglages audio en direct** :
  - **Plafond d'entrée** (`inputCeiling`) : adapte la dynamique au volume de ta pièce.
  - **Sensibilité beat** (`beatThreshold`) : règle le déclenchement des flashs/impulsions sur les basses.
  - **Calibrer micro** : mesure le bruit ambiant pendant ~1 s et règle automatiquement les seuils.
- **Sync UDP** : active/désactive la synchronisation avec d'autres modules sur le réseau local.
- **Sauvegarde EEPROM** : tes réglages sont mémorisés automatiquement après quelques secondes et restaurés au redémarrage.

---

## 2. API HTTP (domotique / Home Assistant / scripts)

Tu peux piloter le vu-mètre depuis n'importe quel script `curl`, raccourci iOS/Android ou intégration Home Assistant :

- **Lire l'état complet (JSON)** :
  ```bash
  curl http://vumeter.local/api/status
  ```
- **Modifier un paramètre** via `/api/set` (exemples) :
  ```bash
  # Passer en profil Son, effet #2 (VU 4 colonnes), luminosité 140
  curl "http://vumeter.local/api/set?profile=sound&mode=2&brightness=140"

  # Passer en profil Déco, effet #1 (Cheminée)
  curl "http://vumeter.local/api/set?profile=normal&ambientMode=1"

  # Lancer le mode Démo (changement toutes les 5 s)
  curl "http://vumeter.local/api/set?profile=demo&demoSec=5"

  # Activer le défilement automatique toutes les 45 s
  curl "http://vumeter.local/api/set?autoCycle=1&autoCycleSec=45"
  ```

---

## 3. Synchronisation multi-modules (UDP)

Le protocole léger `VUMSYNC` (`code/sync_udp.cpp` et `code_esp32_ws2815/sync_udp.cpp`) diffuse l'état en broadcast UDP sur le réseau local :
- Chaque module garde son propre micro local (zéro latence audio).
- Dès que tu changes de profil, d'effet, de luminosité ou que tu actives la Démo sur un module, tous les autres suivent instantanément.

---

## 4. Flash USB & Mises à jour sans fil (OTA)

### Premier flash (USB)

1. Copie le fichier exemple Wi-Fi :
   ```bash
   cp code/wifi_config.example.h code/wifi_config.h
   ```
2. Renseigne `WIFI_SSID`, `WIFI_PASS` et `OTA_PASSWORD`.
3. Flashe par USB via Arduino IDE ou `arduino-cli` :
   - **NodeMCU (ESP8266)** : `esp8266:esp8266:nodemcuv2`
   - **ESP32** : `esp32:esp32:esp32` avec **Partition Scheme = `min_spiffs`** (indispensable pour avoir 2 partitions APP pour l'OTA).

### Mises à jour suivantes par Wi-Fi (OTA)

- **NodeMCU (ESP8266)** :
  ```bash
  ./code/upload_ota.sh vumeter.local
  ```
- **ESP32 (`code/`)** :
  ```bash
  ./code/upload_ota_esp32.sh vumeter.local
  ```
- **ESP32 compagnon (`code_esp32_ws2815/`)** :
  ```bash
  ./code_esp32_ws2815/upload_ota.sh vumeter-line.local
  ```

> **Note pare-feu Linux (UFW)** : pendant un flash OTA, la carte se reconnecte à ton PC sur le port TCP `32320` (défini dans les scripts `upload_ota*.sh`). Si le transfert reste bloqué à `Waiting for device`, autorise ce port sur ton réseau local :
> ```bash
> sudo ufw allow 32320/tcp
> ```
