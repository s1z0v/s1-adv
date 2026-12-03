#pragma once
#include <ArduinoJson.h>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace phuket_weather {
constexpr char kUrl[] = "https://api.open-meteo.com/v1/forecast?latitude=7.89&longitude=98.40"
    "&current=temperature_2m,relative_humidity_2m,weather_code,is_day&timeformat=unixtime";
constexpr size_t kBodyLimit = 1024;
constexpr uint32_t kRefreshMs = 15U * 60000U;
constexpr uint32_t kRetryMs = 2U * 60000U;
constexpr int64_t kStaleSeconds = 30 * 60;
constexpr int64_t kKeepSeconds = 24 * 3600;

struct Sample {
  uint32_t stamp = 0;
  int16_t temperatureTenths = 0;
  uint8_t humidity = 0;
  uint8_t code = 0;
  bool day = false;

  bool usable(int64_t now) const {
    return stamp && now >= 1700000000 && now - stamp <= kKeepSeconds && now - stamp >= -900;
  }
  bool stale(int64_t now) const { return now - stamp >= kStaleSeconds; }
};

inline Sample decode(const char* body, size_t length, int64_t now) {
  if (!length || length > kBodyLimit) return {};
  // Fixed capacity bounds the parser as well as the received body.
  StaticJsonDocument<1024> doc;
  if (deserializeJson(doc, body, length, DeserializationOption::NestingLimit(4))) return {};
  JsonObjectConst data = doc["current"].as<JsonObjectConst>();
  if (!data["time"].is<uint32_t>() || !data["temperature_2m"].is<float>() ||
      !data["relative_humidity_2m"].is<uint8_t>() || !data["weather_code"].is<uint8_t>() ||
      !data["is_day"].is<uint8_t>()) return {};
  const float temperature = data["temperature_2m"].as<float>();
  const auto humidity = data["relative_humidity_2m"].as<uint8_t>();
  const auto code = data["weather_code"].as<uint8_t>();
  const auto day = data["is_day"].as<uint8_t>();
  if (!std::isfinite(temperature) || temperature < -60 || temperature > 65 || humidity > 100 ||
      code > 99 || day > 1) return {};
  Sample sample{data["time"].as<uint32_t>(), static_cast<int16_t>(std::lround(temperature * 10)),
                humidity, code, day == 1};
  return sample.usable(now) ? sample : Sample{};
}

// HTTP/1.0 identity body: a known length or a clean connection close.
template <class Stream, class Clock, class Wait, class Cancel>
size_t readBody(Stream& stream, int length, char (&body)[kBodyLimit + 1],
                Clock clock, Wait wait, Cancel cancelled) {
  if (length == 0 || length < -1 || length > static_cast<int>(kBodyLimit)) return 0;
  const uint32_t started = clock();
  size_t used = 0;
  while (!cancelled() && clock() - started < 2500U) {
    if (length >= 0 && used == static_cast<size_t>(length)) return used;
    int ready = stream.available();
    if (ready > 0) {
      size_t room = (length >= 0 ? static_cast<size_t>(length) : sizeof(body)) - used;
      size_t count = static_cast<size_t>(ready) < room ? static_cast<size_t>(ready) : room;
      int n = stream.read(reinterpret_cast<uint8_t*>(body + used), count);
      if (n > 0) {
        used += static_cast<size_t>(n);
        if (used > kBodyLimit) return 0;
        continue;
      }
    } else if (!stream.connected()) {
      return length == -1 ? used : 0;
    }
    wait();
  }
  return 0;
}

struct Cache {
  Sample sample;
  bool attempted = false;
  uint32_t lastMs = 0;
  uint32_t intervalMs = kRetryMs;

  bool due(uint32_t now) const { return !attempted || now - lastMs >= intervalMs; }
  void defer(uint32_t now, uint32_t interval = kRetryMs) {
    attempted = true;
    lastMs = now;
    intervalMs = interval;
  }
  void accept(Sample next, uint32_t nowMs, int64_t now) {
    if (next.usable(now) && (!sample.usable(now) || next.stamp >= sample.stamp)) {
      sample = next;
      defer(nowMs, next.stale(now) ? kRetryMs : kRefreshMs);
    }
  }
};

enum class Sky : uint8_t { Clear, PartlyCloudy, Cloud, Fog, Drizzle, Rain, Snow, Storm, Unknown };
inline Sky skyFor(uint8_t code) {
  switch (code) {
    case 0: return Sky::Clear;
    case 1: case 2: return Sky::PartlyCloudy;
    case 3: return Sky::Cloud;
    case 45: case 48: return Sky::Fog;
    case 51: case 53: case 55: case 56: case 57: return Sky::Drizzle;
    case 61: case 63: case 65: case 66: case 67: case 80: case 81: case 82: return Sky::Rain;
    case 71: case 73: case 75: case 77: case 85: case 86: return Sky::Snow;
    case 95: case 96: case 99: return Sky::Storm;
    default: return Sky::Unknown;
  }
}
inline const char* skyLabel(Sky sky, bool day) {
  switch (sky) {
    case Sky::Clear: return day ? "Clear skies" : "Clear night";
    case Sky::PartlyCloudy: return "Partly cloudy";
    case Sky::Cloud: return "Overcast";
    case Sky::Fog: return "Fog";
    case Sky::Drizzle: return "Drizzle";
    case Sky::Rain: return "Rain";
    case Sky::Snow: return "Snow";
    case Sky::Storm: return "Thunderstorms";
    default: return "Conditions unknown";
  }
}
}  // namespace phuket_weather
