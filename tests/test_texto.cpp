// Pruebas de texto.h en el ordenador, sin ESP32:
//
//   g++ -std=c++17 -I tests tests/test_texto.cpp -o test_texto && ./test_texto
#include "../Wifi_ESP32/texto.h"
#include <iostream>

static int fallos = 0;

static void comprobar(const char* que, const std::string& obtenido, const std::string& esperado) {
  if (obtenido == esperado) return;
  fallos++;
  std::cout << "FALLO " << que << ": '" << obtenido << "' en lugar de '" << esperado << "'\n";
}

int main() {
  comprobar("nombre con guion bajo", escaparMarkdown("MOVISTAR_1234"), "MOVISTAR\\_1234");
  comprobar("todos los especiales", escaparMarkdown("a*b`c[d]"), "a\\*b\\`c\\[d]");
  comprobar("texto normal", escaparMarkdown("Casa de Ana 5G"), "Casa de Ana 5G");

  comprobar("mac en minúsculas", normalizarMac("aa:bb:cc:dd:ee:ff"), "AA:BB:CC:DD:EE:FF");
  comprobar("mac con guiones", normalizarMac("A0-B1-C2-D3-E4-F5"), "A0:B1:C2:D3:E4:F5");
  comprobar("mac sin separar", normalizarMac("a0b1c2d3e4f5"), "A0:B1:C2:D3:E4:F5");
  comprobar("mac corta", normalizarMac("A0:B1:C2"), "");
  comprobar("mac con letras no válidas", normalizarMac("ZZ:B1:C2:D3:E4:F5"), "");
  comprobar("mac vacía", normalizarMac(""), "");

  comprobar("mac local", esMacLocal("A2:B1:C2:D3:E4:F5") ? "sí" : "no", "sí");
  comprobar("mac de fabricante", esMacLocal("B8:27:EB:00:00:00") ? "sí" : "no", "no");

  comprobar("fabricante", tipoPorFabricante("TP-LINK TECHNOLOGIES CO.,LTD."), "🌐 Router TP-Link");
  comprobar("fabricante desconocido", tipoPorFabricante("Desconocido"), "❓ Sin identificar");

  comprobar("rssi -29", nivelCercania(-29), "🔴 MUY CERCA");
  comprobar("rssi -30", nivelCercania(-30), "🟠 CERCA");
  comprobar("rssi -70", nivelCercania(-70), "🟢 LEJANO");

  comprobar("duración corta", duracion(59), "0m");
  comprobar("duración en horas", duracion(3 * 3600 + 5 * 60), "3h 5m");
  comprobar("duración en días", duracion(2 * 86400 + 60), "2d 0h 1m");

  String orden, argumento;
  separarOrden("/Confiar@MiBot  aa:bb:cc:dd:ee:ff ", orden, argumento);
  comprobar("orden", orden, "/confiar");
  comprobar("argumento", argumento, "aa:bb:cc:dd:ee:ff");
  separarOrden("/estado", orden, argumento);
  comprobar("orden sin argumento", orden + "|" + argumento, "/estado|");

  std::cout << (fallos == 0 ? "Todo correcto\n" : "Hay fallos\n");
  return fallos == 0 ? 0 : 1;
}
