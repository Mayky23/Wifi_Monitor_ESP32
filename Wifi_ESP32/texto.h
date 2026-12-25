// Funciones que solo trabajan con texto y números. Están separadas del sketch
// para poder probarlas en el ordenador (carpeta tests/), sin ESP32.
#pragma once
#include <Arduino.h>

// Telegram rechaza el mensaje entero si hay un '_' o un '*' suelto. Sin escaparlos,
// una red llamada MOVISTAR_1234 no llegaba a avisar nunca.
inline String escaparMarkdown(const String& texto) {
  String salida;
  for (unsigned int i = 0; i < texto.length(); i++) {
    char c = texto[i];
    if (c == '_' || c == '*' || c == '`' || c == '[') salida += '\\';
    salida += c;
  }
  return salida;
}

// Deja una MAC como "AA:BB:CC:DD:EE:FF". Devuelve "" si no es válida.
inline String normalizarMac(const String& texto) {
  String hex;
  for (unsigned int i = 0; i < texto.length(); i++) {
    char c = texto[i];
    if (c == ':' || c == '-' || c == ' ') continue;
    if (c >= 'a' && c <= 'f') c -= 32;
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return "";
    hex += c;
  }
  if (hex.length() != 12) return "";

  String mac;
  for (unsigned int i = 0; i < 12; i++) {
    if (i > 0 && i % 2 == 0) mac += ':';
    mac += hex[i];
  }
  return mac;
}

// Las MAC "locales" no las asigna un fabricante: son aleatorias o de redes virtuales
// (la red de invitados de un router, por ejemplo). Se reconocen por el segundo dígito.
inline bool esMacLocal(const String& mac) {
  char c = mac.length() > 1 ? mac[1] : '0';
  return c == '2' || c == '6' || c == 'A' || c == 'E' || c == 'a' || c == 'e';
}

inline String tipoPorFabricante(const String& fabricante) {
  struct Regla { const char* contiene; const char* tipo; };
  static const Regla reglas[] = {
    {"apple", "🍎 Apple"},
    {"samsung", "📱 Samsung"},
    {"xiaomi", "📱 Xiaomi"},
    {"raspberry", "🥧 Raspberry Pi"},
    {"espressif", "🔧 ESP32/ESP8266"},
    {"amazon", "🔊 Amazon"},
    {"google", "🏠 Google"},
    {"nest labs", "🏠 Google Nest"},
    {"tp-link", "🌐 Router TP-Link"},
    {"cisco", "🌐 Router Cisco"},
    {"huawei", "🌐 Huawei"},
    {"zte", "🌐 Router ZTE"},
    {"intel", "💻 Equipo con WiFi Intel"},
  };
  String minusculas = fabricante;
  minusculas.toLowerCase();
  for (const Regla& regla : reglas) {
    if (minusculas.indexOf(regla.contiene) != -1) return regla.tipo;
  }
  return "❓ Sin identificar";
}

inline String nivelCercania(int rssi) {
  if (rssi > -30) return "🔴 MUY CERCA";
  if (rssi > -50) return "🟠 CERCA";
  if (rssi > -70) return "🟡 MEDIO";
  return "🟢 LEJANO";
}

inline String duracion(unsigned long segundos) {
  unsigned long dias = segundos / 86400;
  unsigned long horas = segundos % 86400 / 3600;
  unsigned long minutos = segundos % 3600 / 60;
  String texto;
  if (dias > 0) texto += String(dias) + "d ";
  if (dias > 0 || horas > 0) texto += String(horas) + "h ";
  return texto + String(minutos) + "m";
}

// Separa "/confiar AA:BB:..." en orden y argumento. En los grupos, Telegram
// añade el nombre del bot a la orden (/estado@MiBot) y hay que quitarlo.
inline void separarOrden(const String& texto, String& orden, String& argumento) {
  int espacio = texto.indexOf(' ');
  orden = espacio == -1 ? texto : texto.substring(0, espacio);
  argumento = espacio == -1 ? String("") : texto.substring(espacio + 1);
  argumento.trim();
  int arroba = orden.indexOf('@');
  if (arroba != -1) orden = orden.substring(0, arroba);
  orden.toLowerCase();
}
