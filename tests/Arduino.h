// Imitación mínima de la clase String de Arduino, solo para las pruebas.
#pragma once
#include <algorithm>
#include <string>

class String : public std::string {
 public:
  String() {}
  String(const char* texto) : std::string(texto) {}
  String(const std::string& texto) : std::string(texto) {}
  explicit String(unsigned long numero) : std::string(std::to_string(numero)) {}

  int indexOf(char c) const { return posicion(find(c)); }
  int indexOf(const char* texto) const { return posicion(find(texto)); }
  String substring(size_t desde) const { return substr(std::min(desde, size())); }
  String substring(size_t desde, size_t hasta) const { return substr(desde, hasta - desde); }
  void toLowerCase() { std::transform(begin(), end(), begin(), [](unsigned char c) { return tolower(c); }); }
  void trim() {
    size_t inicio = find_first_not_of(" \t\r\n");
    if (inicio == npos) { clear(); return; }
    *this = substr(inicio, find_last_not_of(" \t\r\n") - inicio + 1);
  }

 private:
  static int posicion(size_t lugar) { return lugar == npos ? -1 : static_cast<int>(lugar); }
};

inline String operator+(const String& a, const char* b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const String& a, const String& b) {
  return String(static_cast<const std::string&>(a) + static_cast<const std::string&>(b));
}
