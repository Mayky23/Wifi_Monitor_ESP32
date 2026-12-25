// Copia este archivo como "ajustes.h" y pon tus datos.
// ajustes.h está en .gitignore: así tus contraseñas no acaban en GitHub.
#pragma once

// ========== OBLIGATORIO ==========
#define WIFI_SSID     "TU_RED_WIFI"
#define WIFI_PASSWORD "TU_CONTRASEÑA"
#define BOT_TOKEN     "TU_TOKEN_DEL_BOT"
#define CHAT_ID       "TU_CHAT_ID"

// BSSID (MAC) de tus propios puntos de acceso, separados por comas.
// Deja al menos una. También puedes añadirlos después desde Telegram con /confiar.
#define MACS_CONOCIDAS "AA:BB:CC:DD:EE:FF", "11:22:33:44:55:66"

// ========== OPCIONAL ==========
#define UMBRAL_RSSI          -80   // Solo avisa si la señal es más fuerte (dBm).
#define SEGUNDOS_ESCANEO      60   // Cada cuánto escanea.
#define MINUTOS_AUSENCIA      60   // Vuelve a avisar si una red reaparece después de este tiempo.
#define HORAS_ESTADO          24   // Cada cuánto confirma que sigue vivo. 0 = nunca.

// Zona horaria con cambio de hora automático. Esta es la de España peninsular; Canarias
// es "WET0WEST,M3.5.0/1,M10.5.0". Otras: https://github.com/nayarsystems/posix_tz_db
#define ZONA_HORARIA "CET-1CEST,M3.5.0,M10.5.0/3"
#define SERVIDOR_NTP "pool.ntp.org"
