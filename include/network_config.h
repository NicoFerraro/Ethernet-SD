#pragma once

#include <Arduino.h>

#ifndef ETH_CS_PIN
#define ETH_CS_PIN 5
#endif

#ifndef ETH_SCK_PIN
#define ETH_SCK_PIN 18
#endif

#ifndef ETH_MISO_PIN
#define ETH_MISO_PIN 19
#endif

#ifndef ETH_MOSI_PIN
#define ETH_MOSI_PIN 23
#endif

#ifndef SD_CS_PIN
#define SD_CS_PIN 13
#endif

#ifndef SD_SPI_CLOCK
#define SD_SPI_CLOCK 4000000UL
#endif

#ifndef USE_STATIC_IP
#define USE_STATIC_IP 0
#endif

#ifndef DHCP_TIMEOUT_MS
#define DHCP_TIMEOUT_MS 15000UL
#endif

#ifndef DHCP_RESPONSE_TIMEOUT_MS
#define DHCP_RESPONSE_TIMEOUT_MS 4000UL
#endif

#ifndef RECONNECT_INTERVAL_MS
#define RECONNECT_INTERVAL_MS 5000UL
#endif

#ifndef INTERNET_TEST_INTERVAL_MS
#define INTERNET_TEST_INTERVAL_MS 15000UL
#endif

#ifndef TEST_HOST
#define TEST_HOST "example.com"
#endif

#ifndef TEST_PORT
#define TEST_PORT 80
#endif

#ifndef TEST_PATH
#define TEST_PATH "/"
#endif

#ifndef STATIC_IP_1
#define STATIC_IP_1 192
#endif

#ifndef STATIC_IP_2
#define STATIC_IP_2 168
#endif

#ifndef STATIC_IP_3
#define STATIC_IP_3 1
#endif

#ifndef STATIC_IP_4
#define STATIC_IP_4 180
#endif

#ifndef DNS_IP_1
#define DNS_IP_1 1
#endif

#ifndef DNS_IP_2
#define DNS_IP_2 1
#endif

#ifndef DNS_IP_3
#define DNS_IP_3 1
#endif

#ifndef DNS_IP_4
#define DNS_IP_4 1
#endif

#ifndef GATEWAY_IP_1
#define GATEWAY_IP_1 192
#endif

#ifndef GATEWAY_IP_2
#define GATEWAY_IP_2 168
#endif

#ifndef GATEWAY_IP_3
#define GATEWAY_IP_3 1
#endif

#ifndef GATEWAY_IP_4
#define GATEWAY_IP_4 1
#endif

#ifndef SUBNET_MASK_1
#define SUBNET_MASK_1 255
#endif

#ifndef SUBNET_MASK_2
#define SUBNET_MASK_2 255
#endif

#ifndef SUBNET_MASK_3
#define SUBNET_MASK_3 255
#endif

#ifndef SUBNET_MASK_4
#define SUBNET_MASK_4 0
#endif

namespace netconfig {

static constexpr uint8_t kEthCsPin = ETH_CS_PIN;
static constexpr uint8_t kEthSckPin = ETH_SCK_PIN;
static constexpr uint8_t kEthMisoPin = ETH_MISO_PIN;
static constexpr uint8_t kEthMosiPin = ETH_MOSI_PIN;
static constexpr uint8_t kSdCsPin = SD_CS_PIN;
static constexpr unsigned long kSdSpiClock = SD_SPI_CLOCK;
static constexpr bool kUseStaticIp = (USE_STATIC_IP != 0);
static constexpr unsigned long kDhcpTimeoutMs = DHCP_TIMEOUT_MS;
static constexpr unsigned long kDhcpResponseTimeoutMs = DHCP_RESPONSE_TIMEOUT_MS;
static constexpr unsigned long kReconnectIntervalMs = RECONNECT_INTERVAL_MS;
static constexpr unsigned long kInternetTestIntervalMs = INTERNET_TEST_INTERVAL_MS;
static constexpr uint16_t kTestPort = TEST_PORT;
static constexpr char kTestHost[] = TEST_HOST;
static constexpr char kTestPath[] = TEST_PATH;

inline IPAddress staticIp() {
  return IPAddress(STATIC_IP_1, STATIC_IP_2, STATIC_IP_3, STATIC_IP_4);
}

inline IPAddress dnsIp() {
  return IPAddress(DNS_IP_1, DNS_IP_2, DNS_IP_3, DNS_IP_4);
}

inline IPAddress gatewayIp() {
  return IPAddress(GATEWAY_IP_1, GATEWAY_IP_2, GATEWAY_IP_3, GATEWAY_IP_4);
}

inline IPAddress subnetMask() {
  return IPAddress(SUBNET_MASK_1, SUBNET_MASK_2, SUBNET_MASK_3, SUBNET_MASK_4);
}

}  // namespace netconfig
