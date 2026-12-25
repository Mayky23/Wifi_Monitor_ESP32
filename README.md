# 🛡️ Monitor de redes WiFi con ESP32 y Telegram

![License](https://img.shields.io/badge/license-MIT-green)
![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979D?logo=arduino&logoColor=white)
![ESP32](https://img.shields.io/badge/ESP32-WiFi-E7352C?logo=espressif&logoColor=white)
![Version](https://img.shields.io/badge/version-2.2-blue)

Un ESP32 vigila las redes WiFi que hay alrededor y te avisa por Telegram cuando aparece una que no conoces, o una que usa el nombre de la tuya.

> [!NOTE]
> Detecta **puntos de acceso** (routers, repetidores, móviles compartiendo Internet), no los dispositivos conectados a tu red. Para eso mira la lista de clientes de tu router.

## 🚀 Funcionalidades

- Escaneo periódico de las redes WiFi cercanas, también las ocultas.
- Aviso especial si otra red **usa el nombre de la tuya**: puede ser alguien que la imita para robar contraseñas.
- Un único resumen al arrancar. Después solo avisa de las redes nuevas.
- Redes de confianza desde Telegram con `/confiar`. Se conservan aunque se vaya la luz.
- Fabricante del equipo (API de `macvendors.com`), señal y canal.
- Si se corta la WiFi, al volver te dice cuánto tiempo ha estado sin vigilar.
- Solo obedece a tu chat y comprueba el certificado de Telegram.

---

## 📦 Requisitos

### Hardware
- ESP32 (cualquier versión con WiFi). Solo ve redes de 2,4 GHz.
- Cable USB
- Conexión a Internet por WiFi

### Software
- [Arduino IDE](https://www.arduino.cc/en/software) con las placas **esp32** de Espressif
- Librerías (`Programa` > `Incluir biblioteca` > `Gestionar bibliotecas...`):
  - **UniversalTelegramBot** (Brian Lough)
  - **ArduinoJson** (Benoit Blanchon)

Compilado con esp32 3.0.7, UniversalTelegramBot 1.3.0 y ArduinoJson 7.4.3.

---

## 🔧 Instalación

1. Descarga el repositorio y entra en la carpeta `Wifi_ESP32`.
2. Copia `ajustes.example.h` con el nombre `ajustes.h`.
3. Pon tus datos en `ajustes.h`:

```cpp
#define WIFI_SSID     "TU_RED_WIFI"
#define WIFI_PASSWORD "TU_CONTRASEÑA"
#define BOT_TOKEN     "TU_TOKEN_DEL_BOT"
#define CHAT_ID       "TU_CHAT_ID"
```

4. Abre `Wifi_ESP32.ino` en el Arduino IDE, elige tu placa y cárgalo.

`ajustes.h` está en `.gitignore`, así que tus contraseñas no se suben a GitHub.

## 🤖 Cómo crear el Bot de Telegram y obtener los IDs

### 1. Obtener el Bot Token
Abre Telegram y busca @BotFather.

Escribe el comando:

```bash
/newbot
```
Sigue las instrucciones (elige un nombre y un nombre de usuario único para tu bot).

El BotFather te dará un Token, algo como:
```cpp
123456789:ABCDefghIjk-LMNopQRstuVWxyZ
```
Guarda este token, lo necesitarás como BOT_TOKEN.

### 2. Obtener tu Chat ID
En Telegram, envía un mensaje al bot @userinfobot.

Este te dará tu ID de usuario, algo como:
```cpp
Id: 123456789
First: MA
Lang: es
```

## ✅ Cómo usar

1. Al arrancar, el bot te envía el estado y un resumen de las redes desconocidas.
2. Si son las de tus vecinos, responde `/confiar todas`.
3. A partir de ahí solo te avisará cuando aparezca una nueva.

Si algo no funciona, abre el monitor serie a 115200 baudios.

## 📸 Ejemplo de aviso

```
🚨 RED DESCONOCIDA DETECTADA 🚨

🌐 Red: MOVISTAR_1234
🔍 MAC: A0:B1:C2:D3:E4:F5
🏭 Fabricante: TP-LINK TECHNOLOGIES CO.,LTD.
📱 Tipo: 🌐 Router TP-Link
📶 Señal: -42 dBm 🟠 CERCA
📻 Canal: 6
🕒 Hora: 25/12/2026 17:25:00

Si es de confianza: /confiar A0:B1:C2:D3:E4:F5
```

## 📚 Órdenes de Telegram

| Orden | Qué hace |
| --- | --- |
| `/estado` | Estado del monitor |
| `/stats` | Estadísticas |
| `/confiar MAC` | Dejar de avisar de una red |
| `/confiar todas` | Confiar en todas las que hay ahora, salvo las que usan el nombre de la tuya |
| `/olvidar MAC` | Volver a avisar de una red |
| `/conocidas` | Redes añadidas con `/confiar` |
| `/help` | Ayuda |

## 🛠️ Personalización

En `ajustes.h` puedes cambiar:

| Opción | Por defecto | Para qué sirve |
| --- | --- | --- |
| `MACS_CONOCIDAS` | ejemplos | Tus propios puntos de acceso |
| `UMBRAL_RSSI` | `-80` | Señal mínima para avisar, en dBm |
| `SEGUNDOS_ESCANEO` | `60` | Cada cuánto escanea |
| `MINUTOS_AUSENCIA` | `60` | Vuelve a avisar si una red reaparece después de este tiempo |
| `HORAS_ESTADO` | `24` | Cada cuánto confirma que sigue vivo (`0` = nunca) |
| `ZONA_HORARIA` | España peninsular | Hora local, con cambio de verano automático |

## 🔒 Privacidad

Para saber el fabricante, el ESP32 envía a `macvendors.com` la MAC de cada red desconocida.

## 🧪 Pruebas

Las funciones de texto se prueban en el ordenador, sin ESP32:

```bash
g++ -std=c++17 -I tests tests/test_texto.cpp -o test_texto && ./test_texto
```

---

## Licencia

Distribuido bajo licencia [MIT](LICENSE). © 2026 Miguel Ángel Roldán de Haro ([Mayky23](https://github.com/Mayky23)).
