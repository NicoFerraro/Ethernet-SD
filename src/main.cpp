#include <Arduino.h>
#include <EthernetENC.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include "network_config.h"

namespace {

byte g_macAddress[6];
bool g_ethernetReady = false;
bool g_sdReady = false;
unsigned long g_lastConnectAttemptMs = 0;
unsigned long g_lastInternetTestMs = 0;

void deselectSpiDevices() {
  digitalWrite(netconfig::kEthCsPin, HIGH);
  digitalWrite(netconfig::kSdCsPin, HIGH);
}

void printMacAddress(const byte macAddress[6]) {
  for (int i = 0; i < 6; ++i) {
    if (macAddress[i] < 16) {
      Serial.print('0');
    }
    Serial.print(macAddress[i], HEX);
    if (i < 5) {
      Serial.print(':');
    }
  }
  Serial.println();
}

void printIpAddress(const __FlashStringHelper* label, const IPAddress& ipAddress) {
  Serial.print(label);
  Serial.print(ipAddress[0]);
  Serial.print('.');
  Serial.print(ipAddress[1]);
  Serial.print('.');
  Serial.print(ipAddress[2]);
  Serial.print('.');
  Serial.println(ipAddress[3]);
}

void buildMacAddress(byte macAddress[6]) {
  const uint64_t chipMac = ESP.getEfuseMac();

  macAddress[0] = 0x02;
  macAddress[1] = static_cast<byte>((chipMac >> 40) & 0xFF);
  macAddress[2] = static_cast<byte>((chipMac >> 32) & 0xFF);
  macAddress[3] = static_cast<byte>((chipMac >> 24) & 0xFF);
  macAddress[4] = static_cast<byte>((chipMac >> 16) & 0xFF);
  macAddress[5] = static_cast<byte>((chipMac >> 8) & 0xFF);
}

void printNetworkSummary() {
  Serial.println(F("\n[ETH] Configuracion de red"));
  printIpAddress(F("  IP local   : "), Ethernet.localIP());
  printIpAddress(F("  Gateway    : "), Ethernet.gatewayIP());
  printIpAddress(F("  Mascara    : "), Ethernet.subnetMask());
  printIpAddress(F("  DNS        : "), Ethernet.dnsServerIP());
}

bool isZeroIp(const IPAddress& ipAddress) {
  return ipAddress[0] == 0 &&
         ipAddress[1] == 0 &&
         ipAddress[2] == 0 &&
         ipAddress[3] == 0;
}

bool checkEthernetHardware() {
  Serial.println(F("[ETH] Verificando comunicacion SPI con ENC28J60..."));

  if (Ethernet.hardwareStatus() == EthernetNoHardware) {
    Serial.println(F("[ETH] No se detecta el ENC28J60 por SPI."));
    Serial.println(F("[ETH] Revisa 3V3, GND, CS, SCK, MISO y MOSI."));
    return false;
  }

  Serial.println(F("[ETH] ENC28J60 detectado por SPI."));
  return true;
}

void printLinkStatus() {
  const EthernetLinkStatus linkStatus = Ethernet.linkStatus();

  if (linkStatus == LinkON) {
    Serial.println(F("[ETH] Link Ethernet detectado."));
  } else if (linkStatus == LinkOFF) {
    Serial.println(F("[ETH] El modulo responde por SPI, pero no hay link Ethernet."));
    Serial.println(F("[ETH] Revisa el cable de red y el puerto del router/switch."));
  } else {
    Serial.println(F("[ETH] No se pudo leer el estado del link Ethernet."));
  }
}

void printSdCardType(uint8_t cardType) {
  Serial.print(F("[SD] Tipo de tarjeta : "));
  switch (cardType) {
    case CARD_MMC:
      Serial.println(F("MMC"));
      break;
    case CARD_SD:
      Serial.println(F("SDSC"));
      break;
    case CARD_SDHC:
      Serial.println(F("SDHC/SDXC"));
      break;
    default:
      Serial.println(F("Desconocido"));
      break;
  }
}

bool initializeSdCard() {
  deselectSpiDevices();

  Serial.println(F("\n[SD] Iniciando lector microSD..."));

  if (!SD.begin(netconfig::kSdCsPin, SPI, netconfig::kSdSpiClock)) {
    Serial.println(F("[SD] No se pudo inicializar la tarjeta SD."));
    Serial.println(F("[SD] Revisa CS, alimentacion y formato FAT/FAT32."));
    return false;
  }

  const uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println(F("[SD] El lector responde, pero no hay tarjeta insertada."));
    SD.end();
    return false;
  }

  printSdCardType(cardType);
  Serial.print(F("[SD] Tamano total    : "));
  Serial.print(static_cast<unsigned long>(SD.cardSize() / (1024ULL * 1024ULL)));
  Serial.println(F(" MB"));

  File writeFile = SD.open("/sd_test.txt", FILE_WRITE);
  if (!writeFile) {
    Serial.println(F("[SD] No se pudo crear /sd_test.txt."));
    SD.end();
    return false;
  }

  writeFile.println(F("ESP32 + ENC28J60 + SD OK"));
  writeFile.close();

  File readFile = SD.open("/sd_test.txt", FILE_READ);
  if (!readFile) {
    Serial.println(F("[SD] No se pudo volver a abrir /sd_test.txt."));
    SD.end();
    return false;
  }

  String firstLine = readFile.readStringUntil('\n');
  firstLine.trim();
  readFile.close();

  Serial.print(F("[SD] Archivo de test : "));
  Serial.println(firstLine);

  deselectSpiDevices();
  return true;
}

bool waitForResponse(EthernetClient& client, unsigned long timeoutMs) {
  const unsigned long startMs = millis();

  while (!client.available()) {
    if (!client.connected()) {
      return false;
    }

    if (millis() - startMs > timeoutMs) {
      return false;
    }

    delay(10);
  }

  return true;
}

bool testTcpConnection(const IPAddress& remoteIp, uint16_t remotePort, unsigned long timeoutMs) {
  EthernetClient client;
  const unsigned long startMs = millis();

  while (millis() - startMs < timeoutMs) {
    if (client.connect(remoteIp, remotePort)) {
      client.stop();
      return true;
    }

    delay(50);
  }

  client.stop();
  return false;
}

bool testInternetConnection() {
  IPAddress remoteIp;

  Serial.println(F("\n[TEST] Probando salida TCP al DNS publico..."));
  printIpAddress(F("[TEST] DNS objetivo : "), netconfig::dnsIp());

  if (testTcpConnection(netconfig::dnsIp(), 53, 3000UL)) {
    Serial.println(F("[TEST] Salida TCP al DNS OK."));
  } else {
    Serial.println(F("[TEST] No se pudo abrir TCP al DNS publico."));
  }

  Serial.print(F("\n[TEST] Resolviendo "));
  Serial.println(netconfig::kTestHost);

  if (Ethernet.hostByName(netconfig::kTestHost, remoteIp) == 0) {
    Serial.println(F("[TEST] Fallo el DNS."));
    return false;
  }

  if (isZeroIp(remoteIp)) {
    Serial.println(F("[TEST] DNS respondio con 0.0.0.0, se considera invalido."));
    return false;
  }

  printIpAddress(F("[TEST] IP remota : "), remoteIp);

  Serial.print(F("[TEST] Abriendo socket TCP a "));
  Serial.print(netconfig::kTestHost);
  Serial.print(':');
  Serial.println(netconfig::kTestPort);

  EthernetClient client;
  if (!client.connect(remoteIp, netconfig::kTestPort)) {
    Serial.println(F("[TEST] No se pudo abrir la conexion TCP."));
    return false;
  }

  client.print(F("GET "));
  client.print(netconfig::kTestPath);
  client.print(F(" HTTP/1.1\r\nHost: "));
  client.print(netconfig::kTestHost);
  client.print(F("\r\nUser-Agent: ESP32-ENC28J60\r\nConnection: close\r\n\r\n"));

  if (!waitForResponse(client, 5000UL)) {
    Serial.println(F("[TEST] No llego respuesta HTTP."));
    client.stop();
    return false;
  }

  String statusLine = client.readStringUntil('\n');
  statusLine.trim();

  Serial.print(F("[TEST] Respuesta : "));
  Serial.println(statusLine);

  client.stop();

  return statusLine.startsWith("HTTP/1.1 200") ||
         statusLine.startsWith("HTTP/1.1 30") ||
         statusLine.startsWith("HTTP/1.0 200") ||
         statusLine.startsWith("HTTP/1.0 30");
}

bool connectEthernet() {
  g_lastConnectAttemptMs = millis();

  Serial.println(F("\n[ETH] Iniciando ENC28J60..."));
  Ethernet.init(netconfig::kEthCsPin);

  if (!checkEthernetHardware()) {
    return false;
  }

  printLinkStatus();

  if (netconfig::kUseStaticIp) {
    Serial.println(F("[ETH] Modo IP fija."));
    Ethernet.begin(
      g_macAddress,
      netconfig::staticIp(),
      netconfig::dnsIp(),
      netconfig::gatewayIp(),
      netconfig::subnetMask()
    );
  } else {
    Serial.println(F("[ETH] Modo DHCP."));

    if (Ethernet.begin(g_macAddress, netconfig::kDhcpTimeoutMs, netconfig::kDhcpResponseTimeoutMs) == 0) {
      Serial.println(F("[ETH] Fallo el inicio Ethernet."));
      Serial.println(F("[ETH] Puede ser falta de link, DHCP sin respuesta o problema de cableado SPI."));
      return false;
    }

    Ethernet.setDnsServerIP(netconfig::dnsIp());
    Serial.println(F("[ETH] DNS reemplazado por Google DNS para la prueba."));
  }

  delay(1000);
  printNetworkSummary();

  const bool internetOk = testInternetConnection();
  Serial.println(internetOk ? F("[ETH] Conexion a Internet OK.") : F("[ETH] La interfaz respondio, pero la prueba a Internet fallo."));

  return true;
}

void ensureEthernetConnection() {
  if (g_ethernetReady) {
    return;
  }

  if (millis() - g_lastConnectAttemptMs < netconfig::kReconnectIntervalMs) {
    return;
  }

  g_ethernetReady = connectEthernet();
}

void maintainDhcpLease() {
  if (netconfig::kUseStaticIp) {
    return;
  }

  switch (Ethernet.maintain()) {
    case 1:
      Serial.println(F("[DHCP] Error renovando lease."));
      break;
    case 2:
      Serial.println(F("[DHCP] Lease renovado."));
      printNetworkSummary();
      break;
    case 3:
      Serial.println(F("[DHCP] Error rebind."));
      break;
    case 4:
      Serial.println(F("[DHCP] Rebind exitoso."));
      printNetworkSummary();
      break;
    default:
      break;
  }
}

void runPeriodicInternetTest() {
  if (millis() - g_lastInternetTestMs < netconfig::kInternetTestIntervalMs) {
    return;
  }

  g_lastInternetTestMs = millis();

  const bool internetOk = testInternetConnection();
  Serial.println(internetOk ? F("[TEST] Internet sigue funcionando.") : F("[TEST] Fallo la prueba de Internet."));
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println(F("ESP32 + ENC28J60"));
  Serial.println(F("================"));

  pinMode(netconfig::kEthCsPin, OUTPUT);
  pinMode(netconfig::kSdCsPin, OUTPUT);
  deselectSpiDevices();

  SPI.begin(
    netconfig::kEthSckPin,
    netconfig::kEthMisoPin,
    netconfig::kEthMosiPin
  );

  buildMacAddress(g_macAddress);

  Serial.print(F("[ETH] MAC usada : "));
  printMacAddress(g_macAddress);

  g_sdReady = initializeSdCard();
  g_lastConnectAttemptMs = millis() - netconfig::kReconnectIntervalMs;
  g_ethernetReady = connectEthernet();
  g_lastInternetTestMs = millis();
}

void loop() {
  ensureEthernetConnection();

  if (!g_ethernetReady) {
    delay(20);
    return;
  }

  maintainDhcpLease();
  runPeriodicInternetTest();
  delay(20);
}
