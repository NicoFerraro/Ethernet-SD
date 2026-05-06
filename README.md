# ESP32 + ENC28J60 con PlatformIO

Proyecto base para conectar un `ESP32` a Ethernet con un modulo `ENC28J60`.

## Que hace

1. Arranca el bus SPI del ESP32.
2. Inicializa el `ENC28J60`.
3. Se conecta por `DHCP` o con `IP fija`, segun el entorno elegido.
4. Imprime por serial la IP, gateway, mascara y DNS.
5. Hace una prueba real de Internet:
   - resuelve `example.com` por DNS
   - abre un socket TCP al puerto `80`
   - envia un `GET /`
   - muestra la linea de estado HTTP
6. Si algo falla, informa si:
   - no detecta el `ENC28J60` por SPI
   - no hay link Ethernet
   - fallo el inicio DHCP/TX

## Cableado sugerido

Este ejemplo usa los pines SPI clasicos del ESP32 (`VSPI`):

| ENC28J60 | ESP32 |
|---|---|
| `VCC` | `3V3` |
| `GND` | `GND` |
| `SCK` | `GPIO18` |
| `SO` / `MISO` | `GPIO19` |
| `SI` / `MOSI` | `GPIO23` |
| `CS` | `GPIO5` |

Notas:

- El modulo debe trabajar a `3.3V`.
- Si tu placa ENC28J60 tiene pin `RST`, normalmente puede quedar pull-up o conectado al reset de la placa, pero este ejemplo no lo necesita por software.
- Si queres otros pines, cambia los `build_flags` en [platformio.ini](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/platformio.ini).

## Lector microSD HW-203 por el mismo SPI

El proyecto tambien inicializa un lector `microSD` compartiendo `SCK`, `MISO` y `MOSI`.

| HW-203 | ESP32 |
|---|---|
| `VCC` | `3V3` |
| `GND` | `GND` |
| `SCK` | `GPIO18` |
| `MISO` | `GPIO19` |
| `MOSI` | `GPIO23` |
| `CS` | `GPIO13` |

Notas:

- El `CS` de la SD se puede cambiar en [platformio.ini](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/platformio.ini).
- El firmware crea y relee `/sd_test.txt` para validar que la SD funcione en el mismo bus SPI que el `ENC28J60`.

## Estructura

- [platformio.ini](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/platformio.ini): dos entornos de compilacion.
- [include/network_config.h](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/include/network_config.h): valores por defecto y helpers de red.
- [src/main.cpp](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/src/main.cpp): firmware completo.
- [lib/EthernetENC](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/lib/EthernetENC): copia local de la libreria con timeouts para evitar cuelgues silenciosos.

## Probar primero con DHCP

1. Abri esta carpeta en VS Code con PlatformIO.
2. Usa el entorno `enc28j60_dhcp`.
3. Compila y sube.
4. Abri el monitor serial a `115200`.

Salida esperada aproximada:

```text
ESP32 + ENC28J60
================
[ETH] MAC usada : 02:xx:xx:xx:xx:xx
[SD] Iniciando lector microSD...
[SD] Tipo de tarjeta : SDHC/SDXC
[SD] Tamano total    : 7593 MB
[SD] Archivo de test : ESP32 + ENC28J60 + SD OK
[ETH] Iniciando ENC28J60...
[ETH] Modo DHCP.

[ETH] Configuracion de red
  IP local   : 192.168.1.120
  Gateway    : 192.168.1.1
  Mascara    : 255.255.255.0
  DNS        : 8.8.8.8

[TEST] Probando salida TCP al DNS publico...
[TEST] DNS objetivo : 8.8.8.8
[TEST] Salida TCP al DNS OK.

[TEST] Resolviendo example.com
[TEST] IP remota : 93.184.216.34
[TEST] Abriendo socket TCP a example.com:80
[TEST] Respuesta : HTTP/1.1 200 OK
[ETH] Conexion a Internet OK.
```

## Probar luego con IP fija

1. Cambia al entorno `enc28j60_static`.
2. Edita en [platformio.ini](C:/Users/nferr/OneDrive/Documentos/Nico/Codex/Ethernet/platformio.ini) estos bloques si tu red usa otra configuracion:
   - `STATIC_IP_*`
   - `GATEWAY_IP_*`
   - `SUBNET_MASK_*`
   - `DNS_IP_*`
3. Compila y sube otra vez.

Importante:

- La IP fija elegida no debe estar ocupada por otro equipo.
- Debe estar en la misma subred que tu router.

## Si no conecta

- Revisa alimentacion de `3.3V`.
- Confirma cable de red conectado al router/switch.
- Verifica que `CS`, `MISO`, `MOSI` y `SCK` coincidan con tu conexion real.
- Si el serial muestra `No se detecta el ENC28J60 por SPI`, casi seguro hay problema de cableado, `CS` incorrecto o alimentacion.
- Si el serial muestra que detecta el modulo pero no hay `link`, el problema ya no es SPI sino el cable de red, el router/switch o el puerto RJ45.
- Si la SD no inicia pero Ethernet si, revisa especialmente el `CS` propio de la SD y que ambos modulos compartan solo `SCK/MISO/MOSI`.
- Si tu modulo usa otros nombres de pines (`SDA`, `SCK`, `MOSI`, `MISO`), guiate por la funcion SPI de cada uno.
