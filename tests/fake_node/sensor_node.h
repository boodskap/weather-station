// Stands in for the shared sensor_node.h: settings, a battery, files in memory, and no radio.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);
void beforeRestart();

#define LOG(...) do { if (false) printf(__VA_ARGS__); } while (0)

extern std::map<std::string, std::vector<uint8_t>> fakeFiles;
extern int fakeWrites;
inline bool readFile(const char* name, void* data, size_t size) {
  const auto f = fakeFiles.find(name);
  if (f == fakeFiles.end() || f->second.size() != size) return false;
  memcpy(data, f->second.data(), size);
  return true;
}
inline bool writeFile(const char* name, const void* data, size_t size) {
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  fakeFiles[name] = std::vector<uint8_t>(bytes, bytes + size);
  fakeWrites++;
  return true;
}
extern std::map<uint8_t, int32_t> fakeSettings;
inline int32_t setting(uint8_t code) {
  if (fakeSettings.count(code)) return fakeSettings[code];
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) if (i.code == code) return i.value;
  return 0;
}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
