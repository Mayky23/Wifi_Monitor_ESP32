/*
  Monitor WiFi con ESP32 y Telegram

  Escanea las redes WiFi (puntos de acceso) que hay alrededor y avisa por
  Telegram cuando aparece una que no conoces, o una que usa el nombre de la tuya.

  Antes de compilar: copia ajustes.example.h como ajustes.h y pon tus datos.
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <UniversalTelegramBot.h>
#include <algorithm>
#include <esp_timer.h>
#include <time.h>
#include <vector>

#if !__has_include("ajustes.h")
#error "Falta ajustes.h: copia ajustes.example.h como ajustes.h y pon tus datos."
#endif
#include "ajustes.h"
#include "texto.h"

const char* const VERSION = "2.2";

const unsigned long MS_ESCANEO = SEGUNDOS_ESCANEO * 1000UL;
const unsigned long MS_AUSENCIA = MINUTOS_AUSENCIA * 60000UL;
const unsigned long MS_ESTADO = HORAS_ESTADO * 3600000UL;
const unsigned long MS_RECONEXION = 30000;
const unsigned long MS_TELEGRAM = 2000;
const int INTENTOS_ENVIO = 3;
const size_t MAX_REDES = 100;      // Límite de redes en memoria.
const size_t MAX_CONFIADAS = 200;  // Límite de lo que cabe en la memoria permanente.
const size_t MAX_RESUMEN = 30;     // Redes que caben en un mensaje de Telegram.

struct Red {
  String mac;
  String nombre;
  int rssi;
  int canal;
  unsigned long vistaPorUltimaVez;
  bool avisada;
};

const char* const macsConfig[] = {MACS_CONOCIDAS};

WiFiClientSecure clienteTelegram;
UniversalTelegramBot bot(BOT_TOKEN, clienteTelegram);
Preferences memoria;

std::vector<Red> redes;         // Redes desconocidas vistas hace poco.
std::vector<String> confiadas;  // Las que se añaden con /confiar.

unsigned long ultimoEscaneo = 0;
unsigned long ultimoIntentoWifi = 0;
unsigned long ultimoEstado = 0;
unsigned long ultimaConsulta = 0;
unsigned long inicioCorte = 0;
bool wifiIntentado = false;
bool sinWifi = false;
bool inicioAvisado = false;
bool primerEscaneo = true;  // Sigue a true hasta que se envía el primer resumen.
unsigned long escaneos = 0;
unsigned long avisos = 0;

// ========== TIEMPO ==========
// millis() vuelve a cero cada 49 días; este contador no.
unsigned long segundosEncendido() {
  return (unsigned long)(esp_timer_get_time() / 1000000LL);
}

String fechaHora() {
  struct tm ahora;
  if (!getLocalTime(&ahora, 100)) return "sin hora";
  char texto[24];
  strftime(texto, sizeof(texto), "%d/%m/%Y %H:%M:%S", &ahora);
  return texto;
}

// ========== TELEGRAM ==========
bool enviar(const String& mensaje) {
  for (int intento = 1; intento <= INTENTOS_ENVIO; intento++) {
    if (bot.sendMessage(CHAT_ID, mensaje, "Markdown")) return true;
    Serial.printf("Error al enviar a Telegram (intento %d de %d)\n", intento, INTENTOS_ENVIO);
    delay(2000);
  }
  return false;
}

// ========== WIFI ==========
bool conectarWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (sinWifi) {
      sinWifi = false;
      if (inicioAvisado) {
        enviar("✅ *Conexión recuperada*\nHa estado sin WiFi " + duracion((millis() - inicioCorte) / 1000) +
               ". Mientras tanto no se ha vigilado.");
      }
    }
    return true;
  }

  if (wifiIntentado && !sinWifi) {
    sinWifi = true;
    inicioCorte = millis();
    Serial.println("Se ha perdido la conexión WiFi");
  }
  if (wifiIntentado && millis() - ultimoIntentoWifi < MS_RECONEXION) return false;
  wifiIntentado = true;
  ultimoIntentoWifi = millis();

  Serial.print("Conectando a la WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
  }
  bool conectado = WiFi.status() == WL_CONNECTED;
  Serial.println(conectado ? " IP: " + WiFi.localIP().toString() : String(" sin conexión"));
  return conectado;
}

// ========== REDES CONOCIDAS ==========
bool esConocida(const String& mac) {
  for (const char* conocida : macsConfig) {
    if (mac.equalsIgnoreCase(conocida)) return true;
  }
  return std::find(confiadas.begin(), confiadas.end(), mac) != confiadas.end();
}

void cargarConfiadas() {
  String guardadas = memoria.getString("confiadas", "");
  for (unsigned int i = 0; i + 17 <= guardadas.length(); i += 17) {
    confiadas.push_back(guardadas.substring(i, i + 17));
  }
}

bool guardarConfiadas() {
  String todas;
  todas.reserve(confiadas.size() * 17);
  for (const String& mac : confiadas) todas += mac;
  return memoria.putString("confiadas", todas) == todas.length();
}

void olvidarAviso(const String& mac) {
  redes.erase(std::remove_if(redes.begin(), redes.end(), [&](const Red& red) { return red.mac == mac; }),
              redes.end());
}

// ========== IDENTIFICACIÓN ==========
String buscarFabricante(const String& mac) {
  if (esMacLocal(mac)) return "MAC virtual o aleatoria";

  HTTPClient http;
  http.setTimeout(5000);
  http.begin("https://api.macvendors.com/" + mac);
  int codigo = http.GET();
  String fabricante = "Desconocido";
  if (codigo == 200) {
    fabricante = http.getString();
    fabricante.trim();
    if (fabricante.length() > 50) fabricante = fabricante.substring(0, 47) + "...";
  } else if (codigo != 404) {  // 404: la MAC no está en la lista de fabricantes.
    Serial.printf("macvendors.com ha respondido %d\n", codigo);
  }
  http.end();
  return fabricante;
}

bool imitaMiRed(const Red& red) {
  return red.nombre == WIFI_SSID;
}

String nombreRed(const Red& red) {
  return red.nombre.length() > 0 ? escaparMarkdown(red.nombre) : String("(oculta)");
}

// ========== AVISOS ==========
bool avisarRed(const Red& red) {
  String fabricante = buscarFabricante(red.mac);
  String mensaje;
  if (imitaMiRed(red)) {
    mensaje += "🚨 *OTRA RED USA EL NOMBRE DE LA TUYA* 🚨\n";
    mensaje += "Puede ser un repetidor tuyo o alguien que la imita para robar contraseñas.\n\n";
  } else {
    mensaje += "🚨 *RED DESCONOCIDA DETECTADA* 🚨\n\n";
  }
  mensaje += "🌐 *Red*: " + nombreRed(red) + "\n";
  mensaje += "🔍 *MAC*: `" + red.mac + "`\n";
  mensaje += "🏭 *Fabricante*: " + escaparMarkdown(fabricante) + "\n";
  mensaje += "📱 *Tipo*: " + tipoPorFabricante(fabricante) + "\n";
  mensaje += "📶 *Señal*: " + String(red.rssi) + " dBm " + nivelCercania(red.rssi) + "\n";
  mensaje += "📻 *Canal*: " + String(red.canal) + "\n";
  mensaje += "🕒 *Hora*: " + fechaHora() + "\n\n";
  mensaje += "Si es de confianza: `/confiar " + red.mac + "`";
  return enviar(mensaje);
}

// Al arrancar todas las redes son nuevas: se envían juntas en vez de una a una.
bool avisarPrimerEscaneo(const std::vector<Red*>& nuevas) {
  String mensaje = "📡 *Redes desconocidas alrededor*: " + String(nuevas.size()) + "\n\n";
  bool hayImitadoras = false;
  for (size_t i = 0; i < nuevas.size() && i < MAX_RESUMEN; i++) {
    bool imita = imitaMiRed(*nuevas[i]);
    hayImitadoras |= imita;
    mensaje += (imita ? "⚠️ " : "• ") + nombreRed(*nuevas[i]);
    mensaje += " `" + nuevas[i]->mac + "` " + String(nuevas[i]->rssi) + " dBm\n";
  }
  if (nuevas.size() > MAX_RESUMEN) mensaje += "… y " + String(nuevas.size() - MAX_RESUMEN) + " más\n";
  if (hayImitadoras) {
    mensaje += "\n⚠️ Usa el nombre de tu red. Si es un repetidor tuyo, confírmalo con `/confiar` y su MAC.\n";
  }
  mensaje += "\nSi las demás son normales, envía `/confiar todas`. A partir de ahora solo avisaré de las nuevas.";
  return enviar(mensaje);
}

// ========== ESCANEO ==========
void escanear() {
  int total = WiFi.scanNetworks(false, true);  // Incluye las redes ocultas.
  if (total < 0) {
    Serial.printf("El escaneo ha fallado (%d)\n", total);
    WiFi.scanDelete();
    return;
  }
  escaneos++;
  Serial.printf("Escaneo %lu: %d redes\n", escaneos, total);

  unsigned long ahora = millis();
  String miRouter = WiFi.BSSIDstr();
  redes.erase(std::remove_if(redes.begin(), redes.end(),
                             [ahora](const Red& red) { return ahora - red.vistaPorUltimaVez > MS_AUSENCIA; }),
              redes.end());

  for (int i = 0; i < total; i++) {
    String mac = WiFi.BSSIDstr(i);
    if (WiFi.RSSI(i) < UMBRAL_RSSI || mac == miRouter || esConocida(mac)) continue;

    auto vista = std::find_if(redes.begin(), redes.end(), [&](const Red& red) { return red.mac == mac; });
    if (vista == redes.end()) {
      if (redes.size() >= MAX_REDES) continue;
      redes.push_back({mac, WiFi.SSID(i), (int)WiFi.RSSI(i), (int)WiFi.channel(i), ahora, false});
    } else {
      vista->rssi = WiFi.RSSI(i);
      vista->vistaPorUltimaVez = ahora;
    }
  }
  WiFi.scanDelete();

  // Si un aviso no se puede enviar, queda pendiente para el siguiente escaneo.
  std::vector<Red*> nuevas;
  for (Red& red : redes) {
    if (!red.avisada) nuevas.push_back(&red);
  }
  if (primerEscaneo && nuevas.size() > 1) {
    if (!avisarPrimerEscaneo(nuevas)) return;
    for (Red* red : nuevas) red->avisada = true;
    avisos += nuevas.size();
  } else {
    for (Red* red : nuevas) {
      if (!avisarRed(*red)) return;
      red->avisada = true;
      avisos++;
      delay(1000);  // macvendors.com admite una consulta por segundo.
    }
  }
  primerEscaneo = false;
}

// ========== ÓRDENES DE TELEGRAM ==========
String textoEstado() {
  String texto = "📊 *Estado del monitor*\n\n";
  texto += "🕒 *Hora*: " + fechaHora() + "\n";
  texto += "⏱️ *Encendido*: " + duracion(segundosEncendido()) + "\n";
  texto += "📡 *Red*: " + escaparMarkdown(WIFI_SSID) + " (" + String(WiFi.RSSI()) + " dBm)\n";
  texto += "🆔 *IP*: " + WiFi.localIP().toString() + "\n";
  texto += "🔍 *Escaneos*: " + String(escaneos) + "\n";
  texto += "🚨 *Redes avisadas*: " + String(avisos);
  return texto;
}

String textoEstadisticas() {
  String texto = "📈 *Estadísticas*\n\n";
  texto += "📡 *Desconocidas cerca*: " + String(redes.size()) + "\n";
  texto += "✅ *Conocidas*: " + String(sizeof(macsConfig) / sizeof(macsConfig[0]) + confiadas.size()) + "\n";
  texto += "⏱️ *Escaneo cada*: " + String(SEGUNDOS_ESCANEO) + " s\n";
  texto += "🎯 *Umbral*: " + String(UMBRAL_RSSI) + " dBm\n";
  texto += "💾 *Memoria libre*: " + String(ESP.getFreeHeap() / 1024) + " KB\n";
  texto += "🏷️ *Versión*: " + String(VERSION);
  return texto;
}

String textoAyuda() {
  String texto = "🤖 *Monitor WiFi*\n\n";
  texto += "Aviso cuando aparece una red WiFi que no conoces.\n\n";
  texto += "`/estado` - Estado del monitor\n";
  texto += "`/stats` - Estadísticas\n";
  texto += "`/confiar MAC` - Dejar de avisar de una red\n";
  texto += "`/confiar todas` - Confiar en todas las que hay ahora\n";
  texto += "`/olvidar MAC` - Volver a avisar de una red\n";
  texto += "`/conocidas` - Redes añadidas con /confiar\n\n";
  texto += "🔴 más de -30 dBm · 🟠 -30 a -50 · 🟡 -50 a -70 · 🟢 menos de -70";
  return texto;
}

String confiar(const String& argumento) {
  std::vector<String> nuevas;
  if (argumento.equalsIgnoreCase("todas") || argumento.equalsIgnoreCase("todo")) {
    for (const Red& red : redes) {
      if (!imitaMiRed(red)) nuevas.push_back(red.mac);  // Estas hay que confirmarlas una a una.
    }
    if (nuevas.empty()) return "No hay redes desconocidas ahora mismo.";
  } else {
    String mac = normalizarMac(argumento);
    if (mac.length() == 0) return "Escribe la MAC así: `/confiar AA:BB:CC:DD:EE:FF`";
    if (esConocida(mac)) return "Esa red ya era de confianza.";
    nuevas.push_back(mac);
  }

  if (confiadas.size() + nuevas.size() > MAX_CONFIADAS) return "❌ No caben más redes. Quita alguna con /olvidar.";
  size_t anteriores = confiadas.size();
  confiadas.insert(confiadas.end(), nuevas.begin(), nuevas.end());
  if (!guardarConfiadas()) {
    confiadas.resize(anteriores);
    return "❌ No se ha podido guardar.";
  }
  for (const String& mac : nuevas) olvidarAviso(mac);
  return "✅ Redes añadidas: " + String(nuevas.size());
}

String olvidar(const String& argumento) {
  String mac = normalizarMac(argumento);
  if (mac.length() == 0) return "Escribe la MAC así: `/olvidar AA:BB:CC:DD:EE:FF`";
  auto encontrada = std::find(confiadas.begin(), confiadas.end(), mac);
  if (encontrada == confiadas.end()) return "Esa red no está entre las añadidas con /confiar.";
  confiadas.erase(encontrada);
  return guardarConfiadas() ? "✅ Volveré a avisar de `" + mac + "`" : String("❌ No se ha podido guardar.");
}

String textoConocidas() {
  if (confiadas.empty()) return "No has añadido ninguna red con /confiar.";
  String texto = "✅ *Redes de confianza*\n";
  for (const String& mac : confiadas) texto += "`" + mac + "`\n";
  return texto;
}

String responder(const String& texto) {
  String orden, argumento;
  separarOrden(texto, orden, argumento);
  if (orden == "/estado" || orden == "/estatus" || orden == "/status") return textoEstado();
  if (orden == "/stats") return textoEstadisticas();
  if (orden == "/confiar") return confiar(argumento);
  if (orden == "/olvidar") return olvidar(argumento);
  if (orden == "/conocidas") return textoConocidas();
  if (orden == "/help" || orden == "/ayuda" || orden == "/start") return textoAyuda();
  return "❓ No conozco esa orden. Usa /help.";
}

void atenderTelegram() {
  if (millis() - ultimaConsulta < MS_TELEGRAM) return;
  ultimaConsulta = millis();

  int mensajes = bot.getUpdates(bot.last_message_received + 1);
  while (mensajes > 0) {
    for (int i = 0; i < mensajes; i++) {
      if (bot.messages[i].chat_id != CHAT_ID) continue;  // Solo obedece a su dueño.
      Serial.println("Orden: " + bot.messages[i].text);
      enviar(responder(bot.messages[i].text));
    }
    mensajes = bot.getUpdates(bot.last_message_received + 1);
  }
}

// ========== PROGRAMA PRINCIPAL ==========
void setup() {
  Serial.begin(115200);
  Serial.printf("\nMonitor WiFi v%s\n", VERSION);

  memoria.begin("wifisec", false);
  cargarConfiadas();

  // Comprueba que habla de verdad con Telegram. Para eso el ESP32 necesita estar en hora:
  // el reloj se ajusta solo en cuanto hay conexión.
  clienteTelegram.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  configTzTime(ZONA_HORARIA, SERVIDOR_NTP);
}

void loop() {
  if (!conectarWifi()) {
    delay(1000);
    return;
  }

  struct tm ahora;
  if (!inicioAvisado) {
    if (!getLocalTime(&ahora, 5000)) return;  // Sin la hora no se puede validar el certificado.
    inicioAvisado = enviar("🛡️ *Monitor WiFi en marcha*\n\n" + textoEstado() + "\n\nEnvía /help para ver las órdenes.");
    ultimoEstado = millis();
  }

  if (ultimoEscaneo == 0 || millis() - ultimoEscaneo >= MS_ESCANEO) {
    ultimoEscaneo = millis();
    escanear();
  }

  if (MS_ESTADO > 0 && millis() - ultimoEstado >= MS_ESTADO) {
    ultimoEstado = millis();
    enviar("💓 " + textoEstado());
  }

  atenderTelegram();
  delay(100);
}
