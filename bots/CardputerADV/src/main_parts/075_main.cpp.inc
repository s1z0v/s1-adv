namespace {
int fetchPhuketWeather(phuket_weather::Sample& output) {
  if (gInboxCancelRequested || WiFi.status() != WL_CONNECTED || !hasValidSystemTime()) return 0;
  WiFiClientSecure secure;
  configureSecureClient(secure);
  secure.setHandshakeTimeout(2);
  HTTPClient http;
  http.useHTTP10(true);
  http.setConnectTimeout(1800);
  http.setTimeout(1500);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  if (!http.begin(secure, phuket_weather::kUrl)) return 0;
  // Fixed public endpoint: never attach bridge auth, device ID, or live location.
  http.addHeader("Accept-Encoding", "identity");
  const int code = gInboxCancelRequested ? 0 : http.GET();
  if (code == 200 && !gInboxCancelRequested) {
    if (auto* stream = http.getStreamPtr()) {
      char body[phuket_weather::kBodyLimit + 1];
      const size_t size = phuket_weather::readBody(*stream, http.getSize(), body,
          [] { return static_cast<uint32_t>(millis()); }, [] { delay(1); },
          [] { return gInboxCancelRequested; });
      if (size && !gInboxCancelRequested) output = phuket_weather::decode(body, size, time(nullptr));
    }
  }
  http.end();
  return code;
}

void finishPhuketWeather(const InboxHttpResult* result, bool cancelled) {
  const uint32_t now = millis();
  gPhuketWeather.defer(now, result && result->code == 429 ? phuket_weather::kRefreshMs : phuket_weather::kRetryMs);
  if (!cancelled && result && result->code == 200) gPhuketWeather.accept(result->weather, now, time(nullptr));
  if (gUiMode == UiMode::PhuketWeather) gUiFramePolicy.invalidate();
}

void servicePhuketWeather() {
  if (!gDeviceSettings.screensaverEnabled || !gScreensaverActive || gScreenOffActive || gLauncherVisible ||
      gUiMode != UiMode::PhuketWeather || gSetupPortalActive || gVoiceNoticeVisible || gPendingRestart ||
      gInboxHttpBusy || gPendingLogsUpload || gPendingOtaCheckAction || gPendingOtaApplyAction ||
      gVoiceReplyPending || gG0VoiceHeld || gVoiceCapturePreparing || !gInboxAckQueue.empty() ||
      !backgroundHttpWorkAllowed() || !hasValidSystemTime() || !gPhuketWeather.due(millis()) ||
      ESP.getFreeHeap() < 64U * 1024 || heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < 24U * 1024) return;
  // Called after automatic bridge work. Failed allocations also get weather-only backoff.
  gPhuketWeather.defer(millis());
  std::unique_ptr<InboxHttpPayload> payload(new (std::nothrow) InboxHttpPayload());
  if (!payload) return;
  payload->weather = true;
  if (startInboxNetworkRequest(std::move(payload))) gUiFramePolicy.invalidate();
}

void drawPhuketWeatherIcon(int x, int y, phuket_weather::Sky sky, bool day, uint16_t bg) {
  using phuket_weather::Sky;
  constexpr uint16_t sun = 0xFE28, moon = 0xBDD7, cloud = 0xD6FB, rain = 0x45BF;
  auto& d = gCanvas;
  if (sky == Sky::Clear || sky == Sky::PartlyCloudy) {
    const int sx = sky == Sky::Clear ? x : x - 5;
    const int sy = sky == Sky::Clear ? y : y - 10;
    if (day) {
      d.fillCircle(sx, sy, 9, sun);
      d.drawFastHLine(sx - 16, sy, 4, sun);
      d.drawFastHLine(sx + 13, sy, 4, sun);
      d.drawFastVLine(sx, sy - 16, 4, sun);
      d.drawFastVLine(sx, sy + 13, 4, sun);
    } else {
      d.fillCircle(sx, sy, 11, moon);
      d.fillCircle(sx + 5, sy - 5, 10, bg);
    }
    if (sky == Sky::Clear) return;
  }
  if (sky == Sky::Unknown) {
    d.drawCircle(x, y, 13, moon);
    return;
  }
  d.fillCircle(x - 9, y, 7, cloud);
  d.fillCircle(x, y - 5, 9, cloud);
  d.fillCircle(x + 10, y, 6, cloud);
  d.fillRoundRect(x - 16, y, 32, 8, 4, cloud);
  if (sky == Sky::Rain || sky == Sky::Drizzle || sky == Sky::Storm) {
    for (int dx = -8; dx <= 10; dx += 9) d.drawLine(x + dx, y + 11, x + dx - 3, y + 17, rain);
    if (sky == Sky::Storm) d.fillTriangle(x + 1, y + 8, x + 7, y + 8, x - 2, y + 21, sun);
  } else if (sky == Sky::Fog) {
    d.drawFastHLine(x - 12, y + 12, 24, moon);
    d.drawFastHLine(x - 8, y + 17, 16, moon);
  } else if (sky == Sky::Snow) {
    for (int dx = -9; dx <= 9; dx += 9) d.fillCircle(x + dx, y + 14, 2, cloud);
  }
}

void renderPhuketWeather() {
  auto& d = gCanvas;
  constexpr uint16_t bg = 0x08A5, card = 0x1149, text = 0xF7FF, muted = 0xB6BA;
  constexpr uint16_t skyBlue = 0x667F, amber = 0xFDEB;
  const int64_t now = time(nullptr);
  const auto& sample = gPhuketWeather.sample;
  const bool have = sample.usable(now);
  const bool stale = have && sample.stale(now);

  d.fillScreen(bg);
  d.setTextSize(1);
  d.setFont(&fonts::Font2);
  d.setTextColor(text, bg);
  d.setCursor(12, 8);
  d.print("PHUKET, THAILAND");
  char clockText[8] = "--:--";
  if (now >= 1700000000) {
    // Phuket UTC+7, no DST, independent of clock display format.
    const unsigned minutes = static_cast<unsigned>((now / 60 + 420) % 1440);
    snprintf(clockText, sizeof(clockText), "%02u:%02u", minutes / 60, minutes % 60);
  }
  d.setTextColor(skyBlue, bg);
  d.setCursor(228 - d.textWidth(clockText), 8);
  d.print(clockText);
  d.fillRoundRect(8, 29, 224, 77, 9, card);
  if (have) {
    const auto sky = phuket_weather::skyFor(sample.code);
    drawPhuketWeatherIcon(40, 63, sky, sample.day, card);
    char value[16];
    const int t = sample.temperatureTenths;
    const unsigned magnitude = static_cast<unsigned>(t < 0 ? -t : t);
    snprintf(value, sizeof(value), "%s%u.%u", t < 0 ? "-" : "", magnitude / 10, magnitude % 10);
    d.setFont(&fonts::Font4);
    d.setTextColor(text, card);
    d.setCursor(77, 34);
    d.print(value);
    const int unitX = 77 + d.textWidth(value) + 5;
    d.drawCircle(unitX + 2, 41, 2, text);
    d.setFont(&fonts::Font2);
    d.setCursor(unitX + 7, 37);
    d.print("C");
    d.setTextColor(muted, card);
    d.setCursor(77, 65);
    d.print(phuket_weather::skyLabel(sky, sample.day));
    snprintf(value, sizeof(value), "Humidity %u%%", static_cast<unsigned>(sample.humidity));
    d.setCursor(77, 85);
    d.print(value);
  } else {
    d.setFont(&fonts::Font2);
    d.setTextColor(text, card);
    d.setCursor(20, 45);
    d.print(gInboxWeatherRequest ? "Updating weather..." : "Weather unavailable");
    d.setTextColor(muted, card);
    d.setCursor(20, 71);
    d.print(!gWifiReady ? "Waiting for Wi-Fi" : now < 1700000000 ? "Waiting for time sync" :
            "Refreshes automatically");
  }
  d.setFont(&fonts::Font0);
  d.setTextColor(stale ? amber : muted, bg);
  d.setCursor(12, 117);
  if (have) {
    char seen[22];
    const unsigned minutes = static_cast<unsigned>((sample.stamp / 60U + 420U) % 1440U);
    snprintf(seen, sizeof(seen), "%s %02u:%02u ICT", stale ? "Stale" : "As of", minutes / 60, minutes % 60);
    d.print(seen);
  }
  d.setTextColor(muted, bg);
  d.setCursor(228 - d.textWidth("Open-Meteo"), 117);
  d.print("Open-Meteo");
}
}  // namespace
