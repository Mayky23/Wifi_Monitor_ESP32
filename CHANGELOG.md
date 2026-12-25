# Changelog

El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/).

## [2.2] - 2026-12-25

El programa ya se presentaba como 2.1 en el monitor serie, por eso esta versión es la 2.2.

### Corregido
- Los avisos de redes con `_` o `*` en el nombre (como `MOVISTAR_1234`) no llegaban nunca: Telegram rechazaba el mensaje.
- El primer intento de conexión se saltaba siempre. Tardaba 30 segundos en conectar y no enviaba el mensaje de inicio.
- El aviso de "servicio desconectado" se intentaba enviar sin conexión. Ahora se avisa al recuperarla, con el tiempo que ha estado sin vigilar.
- En invierno la hora iba una hora adelantada.
- Un escaneo fallido se contaba como correcto.
- Algunas marcas estaban mal asignadas: TP-Link aparecía como Smart TV y Google como iPhone.
- La conexión con Telegram no comprobaba el certificado.

### Cambiado
- Los datos personales van en `ajustes.h`, que no se sube a GitHub. El sketch pasa a la carpeta `Wifi_ESP32/`, como pide el Arduino IDE.
- Al arrancar se envía un solo resumen, en lugar de un mensaje por cada red.
- El mensaje de "sigo vivo" llega cada 24 horas, no cada 5 minutos.
- El README aclara que se detectan redes, no dispositivos conectados.

### Añadido
- Aviso si otra red usa el nombre de la tuya.
- `/confiar`, `/olvidar` y `/conocidas`, con memoria permanente.
- Pruebas de las funciones de texto en `tests/`.

## Versiones anteriores

| Versión | Fecha |
| --- | --- |
| 2.0.1 | 2025-06-02 |
| 2.0 | 2025-06-02 |
| 1.1.1 | 2025-05-31 |
| 1.1 | 2025-05-31 |
| 1.0 | 2025-05-31 |

[2.2]: https://github.com/Mayky23/Wifi_Monitor_ESP32/releases/tag/v2.2.0
