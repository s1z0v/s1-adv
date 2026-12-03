  switch (gUiMode) {
      case UiMode::Radio:
        renderInternetRadioUi();
        break;
      case UiMode::VlcRemote:
        renderVlcRemoteUi();
        break;
      case UiMode::ChessMind:
        renderChessMindUi();
        break;
      case UiMode::PocketSynth:
        renderPocketSynthUi();
        break;
      case UiMode::Snake:
        renderSnakeUi();
        break;
      case UiMode::PhuketWeather:
        renderPhuketWeather();
        break;
      case UiMode::Minesweeper:
        renderMinesweeperUi();
        break;
      case UiMode::Mesh:
        renderMeshUi();
        break;
      case UiMode::Checkers:
        renderCheckersDemoUi();
        break;
      case UiMode::Chess:
        renderChessDemoUi();
        break;
      case UiMode::Files:
        renderFileManagerUi();
        break;
      case UiMode::Nes:
        renderNesMenu();
        break;
      case UiMode::Home:
        renderAssistantPulseUi();
        break;
      case UiMode::Face:
        renderFaceOnlyUi();
        break;
      case UiMode::Hero:
        renderHeroUi();
        break;
      case UiMode::Clock:
        renderClockUi();
        break;
      case UiMode::Battery:
        renderBatteryUi();
        break;
      case UiMode::Voice:
        renderVoicePlayerUi();
        break;
      case UiMode::Focus:
        renderFocusUi();
        break;
      case UiMode::Library:
        renderLibraryUi();
        break;
      case UiMode::AudioFolders:
        renderAudioFoldersUi();
        break;
      case UiMode::Notes:
        renderNotesUi();
        break;
      case UiMode::Assets:
        renderAssetsUi();
        break;
      case UiMode::Ota:
        renderOtaUi();
        break;
      case UiMode::Settings:
      case UiMode::FocusSettings:
      case UiMode::ScreenSettings:
        renderSettingsUi();
        break;
      case UiMode::Calculator:
        renderCalculatorUi();
        break;
      case UiMode::Alarm:
        renderAlarmUi();
        break;
      case UiMode::Stopwatch:
        renderStopwatchUi();
        break;
      case UiMode::Calendar:
        renderCalendarUi();
        break;
      case UiMode::SmartLamp:
        renderSmartLampUi();
        break;
      case UiMode::Sonar:
        renderSonarUi();
        break;
      case UiMode::RfidLab:
        renderRfidLabUi();
        break;
      case UiMode::IrRemote:
        renderIrRemoteUi();
        break;
      case UiMode::KeyRush:
        renderKeyRushUi();
        break;
      case UiMode::BrainFlow:
        renderBrainFlowUi();
        break;
      case UiMode::Tetris:
        renderTetrisUi();
        break;
      case UiMode::CMatrix:
        renderCMatrixUi();
        break;
      case UiMode::Logs:
        renderLogsUi();
        break;
      case UiMode::ChatFull:
      case UiMode::ChatFace:
      default:
        renderChatUi();
        break;
  }
  renderChatCommandsOverlay();
  renderVoiceNotice();
  presentUiFrame();
  uint32_t renderCostMs = millis() - renderStartMs;
  if (renderCostMs >= 45U && millis() - gLastUiSlowLogMs >= 2000U) {
    gLastUiSlowLogMs = millis();
    logf("[UI] render slow mode=%d thinking=%d recording=%d playback=%d ms=%u",
         static_cast<int>(gUiMode), gThinking ? 1 : 0, gRecording ? 1 : 0,
         gPlaybackActive ? 1 : 0, static_cast<unsigned>(renderCostMs));
  }
}

void renderBootSplash(const char* stage) {
  uint32_t renderStartMs = millis();
  auto& d = M5Cardputer.Display;
  const uint16_t bg = rgb565_local(3, 8, 14);
  const uint16_t panel = rgb565_local(4, 10, 14);
  const uint16_t panelLine = rgb565_local(36, 58, 66);
  const uint16_t mint = rgb565_local(111, 255, 230);
  const uint16_t mintDim = rgb565_local(32, 94, 89);
  const uint16_t gold = rgb565_local(255,136,64);
  const uint16_t muted = rgb565_local(135, 154, 149);
  uint8_t stageIndex = 0;
  String stageName = stage && stage[0] ? String(stage) : String("");
  if (stageName == "Display") {
    stageIndex = 1;
  } else if (stageName == "Audio") {
    stageIndex = 2;
  } else if (stageName == "Storage") {
    stageIndex = 3;
  } else if (stageName == "Input") {
    stageIndex = 4;
  } else if (stageName == "Config") {
    stageIndex = 5;
  } else if (stageName == "Wi-Fi") {
    stageIndex = 6;
  }

  d.fillScreen(bg);
  d.fillTriangle(0, 104, 240, 40, 240, 135, rgb565_local(5, 18, 23));
  d.fillRoundRect(7, 7, 226, 121, 9, panel);
  d.drawRoundRect(7, 7, 226, 121, 9, panelLine);

  d.setFont(&fonts::Font2);
  d.setTextSize(1);
  d.fillRoundRect(15, 14, 86, 17, 7, rgb565_local(6, 16, 13));
  d.drawRoundRect(15, 14, 86, 17, 7, mint);
  d.setTextColor(TFT_WHITE, rgb565_local(6, 16, 13));
  d.setCursor(23, 18);
  d.print("ADV ");
  d.setTextColor(mint, rgb565_local(6, 16, 13));
  d.print(kAppVersion);

  uint8_t pct = static_cast<uint8_t>(clampValue<int>(12 + stageIndex * 14, 12, 96));
  String pctText = String(pct) + "%";
  d.setTextColor(gold, panel);
  d.setCursor(220 - d.textWidth(pctText), 18);
  d.print(pctText);
  d.drawRoundRect(109, 18, 60, 4, 2, panelLine);
  d.fillRoundRect(111, 19, max<int>(2, pct * 56 / 100), 2, 1, mint);

  const char* names[] = {"DSP", "AUD", "SD", "KEY", "CFG", "NET"};
  for (int i = 0; i < 6; ++i) {
    int16_t x = 22 + i * 34;
    uint16_t fill = (i + 1 <= stageIndex) ? rgb565_local(13, 46, 43) : rgb565_local(7, 17, 21);
    uint16_t line = (i + 1 <= stageIndex) ? mint : rgb565_local(34, 47, 52);
    d.fillRoundRect(x, 48, 27, 25, 6, fill);
    d.drawRoundRect(x, 48, 27, 25, 6, line);
    d.setFont(&fonts::Font0);
    d.setTextColor((i + 1 <= stageIndex) ? TFT_WHITE : muted, fill);
    d.setCursor(x + (27 - d.textWidth(names[i])) / 2, 57);
    d.print(names[i]);
  }

  const char* states[] = {"BOOT", "CORE", "I/O", "NET"};
  const char* label = states[clampValue<int>((stageIndex + 1) / 2, 0, 3)];
  d.setFont(&fonts::Font4);
  d.setTextColor(TFT_WHITE, panel);
  int16_t tw = d.textWidth(label);
  d.setCursor((240 - tw) / 2, 91);
  d.print(label);
  d.setFont(&fonts::Font2);
  d.setTextColor(muted, panel);
  String subtitle = stage && stage[0] ? String("boot / ") + stage : "boot";
  d.setCursor((240 - d.textWidth(subtitle)) / 2, 115);
  d.print(subtitle);
  Serial.printf("[UI] boot stage=%s ms=%u\n", stage && stage[0] ? stage : "-",
                static_cast<unsigned>(millis() - renderStartMs));
}

}  // namespace

void setup() {
  gMainLoopTaskHandle = xTaskGetCurrentTaskHandle();
  Serial.setRxBufferSize(4096);
  Serial.setTxBufferSize(4096); // Keep complete diagnostics when the host is reading.
  // A connected cable is not proof that the host drains USB logs. Never let
  // a full CDC/JTAG TX buffer stall capture, SD service or the UI thread.
  Serial.setTxTimeoutMs(0);
  Serial.begin(115200);
  Serial.println("[BOOT] serial ready");
  Serial.printf("[BOOT] reset_reason=%d\n", static_cast<int>(esp_reset_reason()));
  delay(800);
  ensureBangkokTimezone();

  auto cfg = M5.config();
  cfg.internal_imu = true;
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.setBrightness(180);
  M5Cardputer.Display.setFont(&fonts::Font2);
  M5Cardputer.Display.setTextSize(1);
  renderBootSplash("Display");
  gCanvasBuffer.setPsram(psramFound());
  gCanvasBuffer.setColorDepth(8);
  gCanvasSpriteActive = gCanvasBuffer.createSprite(240, 135) != nullptr;
  gCanvas.setTextWrap(false);
  gCanvas.setFont(&fonts::Font2);
  gCanvas.setTextSize(1);
  configureEmojiRendering();
  gOtaBootApplyMode = readOtaApplyBootRequest();
  if (!gOtaBootApplyMode) {
    setUiMode(UiMode::Home);
    setStatus("Starting...", 0);
    render();
  }

  if (!gOtaBootApplyMode) {
    initSpeaker();
  }
  initStorage();
  if (!gOtaBootApplyMode) {
    randomSeed(micros());
    scheduleBlink();
    gImuEnabled = M5.Imu.isEnabled();
    logf("[IMU] enabled=%d type=%d", gImuEnabled, static_cast<int>(M5.Imu.getType()));
    setupKeyboardInput();
    gTimeValid = hasValidSystemTime();
  }

  loadConfig();
  loadFocusSettings();
  loadDeviceSettings();
  applyDisplayBrightness();
  if (!gOtaBootApplyMode) {
    applySpeakerVolumeSetting();
  }
  markUserActivity();
  loadAlarmSettings();
  beginOtaBootGuard();
  schedulePostInstallStoryIfNeeded();
  if (gOtaBootApplyMode) {
    Serial.printf("[OTA] clean boot updater heap=%u largest=%u\n",
                  static_cast<unsigned>(ESP.getFreeHeap()),
                  static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
    renderBootSplash("Wi-Fi");
    if (ensureWifi()) {
      setStatus("OTA clean updater", 0);
      render();
      fetchRemoteOtaManifest();
      applyOtaFromManifest();
    } else {
      clearOtaApplyBootRequest();
      setStatus("OTA Wi-Fi failed", 2200);
    }
    // A skipped or failed clean updater must still start the normal keyboard
    // and apps. Successful flashing reboots inside applyOtaFromManifest().
    clearOtaApplyBootRequest();
    gOtaBootApplyMode=false;
    gOtaApplyInProgress=false;
    gTransferUiActive=false;
    restoreUiCanvasAfterNetwork();
    initSpeaker();
    applySpeakerVolumeSetting();
    randomSeed(micros());
    scheduleBlink();
    gImuEnabled=M5.Imu.isEnabled();
    setupKeyboardInput();
    gTimeValid=hasValidSystemTime();
    setUiMode(UiMode::Home);
    setStatus("Update skipped. Ready",2200);
  }

  loadPetState();
  pushSystem("Device ready: " + gDeviceId);
  pushSystem("Ctrl+Space = EN/RU");
  pushSystem("Voice: Ctrl x2 / Ctrl+V / hold G0");
  pushSystem("Tab menu, Ctrl+K commands, Ctrl+R Realtime");
  pushSystem("/pet = AI pet, /petreset resets");
  pushSystem(String("FW ") + kAppVersion + " " + String(kBuildGitSha).substring(0, 10));
  logf("[BOOT] device_id=%s", gDeviceId.c_str());
  logf("[BOOT] version=%s git=%s build=%s", kAppVersion, kBuildGitSha, kBuildTime);
  logHeapStats("boot-before-wifi");

  startDeferredBoot();

  render();
}

void serviceRealtimeExclusiveLoop(uint32_t loopStartMs) {
  // Realtime owns the loop while active. Do not service storage, OTA, normal
  // hub traffic, clocks, inbox, games, sensors, or background application work.
  gWifiReady = WiFi.status() == WL_CONNECTED;
  pollTyping();
  serviceRealtimeVoice();
  updateBlink();

  const uint32_t now = millis();
  if (now - gLastRenderMs >= kBusyRenderIntervalMs) {
    render();
    gLastRenderMs = now;
  }
  const uint32_t loopCostMs = millis() - loopStartMs;
  if (loopCostMs > gLoopMaxMs) {
    gLoopMaxMs = loopCostMs;
  }
  if (loopCostMs >= 80U && now - gLastLoopSlowMs >= 2000U) {
    gLastLoopSlowMs = now;
    logf("[RT][LOOP] slow ms=%u max=%u connected=%d awaiting=%d playback=%d",
         static_cast<unsigned>(loopCostMs),
         static_cast<unsigned>(gLoopMaxMs),
         static_cast<int>(gRealtimeConnected),
         static_cast<int>(gRealtimeAwaiting),
         static_cast<int>(gRealtimePlaybackActive));
  }
  // This path returns before loop()'s normal delay. yield() alone cannot run
  // a lower-priority idle task, which reclaims self-deleted network workers.
  // Keep that reclamation alive while the mic and TLS share the limited heap.
  delay(1);
}

void loop() {
  uint32_t loopStartMs = millis();
  sampleUiHealth();
  M5Cardputer.update();
  refreshKeyboardState();

  // Keep the USB debug/control path alive even while Realtime owns every
  // other subsystem. This lets automated smoke tests and rt.close recover a
  // session without a physical reset.
  handleHostSerialInput();
  serviceNesTransfer();
  serviceRealtimeDialCompletion();
  updateFocusTimer();
  if (gRealtimeExclusiveMode) pauseSnake();
  if (gRealtimeExclusiveMode) {
    serviceRealtimeExclusiveLoop(loopStartMs);
    return;
  }
  updateG0VoiceTrigger();
  pollTyping();
  serviceSnake();
  serviceInternetRadio();
  serviceVlcRemote();
  if (vlcBusy()) {
    // Bounded DNS/TCP owner; keep input/timers alive, defer background TLS/OTA.
    updateBatterySnapshot();serviceSmartLamp();serviceFocusLamp();serviceAlarm();
    if(millis()-gLastRenderMs>=kRenderIntervalMs){render();gLastRenderMs=millis();}
    delay(1);return;
  }
  if (radioBusy()) {
    // Streaming owns one audio channel and its heap. Keep navigation alive,
    // but never let background TLS/capture/OTA borrow or reinitialize it.
    updateBatterySnapshot();
    serviceSmartLamp(); serviceFocusLamp(); serviceAlarm();
    if (millis()-gLastRenderMs>=kRenderIntervalMs) { render(); gLastRenderMs=millis(); }
    delay(1); return;
  }
  servicePocketSynth();
  if (synthAudioBusy() || synthForegroundAllowed()) {
    // The ADV PCM producer runs independently; keep heavy background owners paused.
    // An unacknowledged producer/drain also fences background audio/TLS owners.
    updateBatterySnapshot(); serviceOtaBootGuard(); serviceAlarm();
    updateVoiceTrigger(); serviceIdleScreensaver();
    if (millis()-gLastRenderMs>=33U) { render(); gLastRenderMs=millis(); }
    delay(1); return;
  }
  if (gMeshBusOwned) {
    serviceMeshMode();
    if (gMeshBusOwned) {
      updateBatterySnapshot();
      serviceSmartLamp();
      serviceFocusLamp();
      serviceAlarm();
      serviceMemoryGuard();
      if (millis()-gLastRenderMs>=kRenderIntervalMs) { render(); gLastRenderMs=millis(); }
      delay(1);
      return;
    }
  }
  traceUiService("serviceInboxNetworkCompletion", [] { serviceInboxNetworkCompletion(); });
  traceUiService("serviceVoicePreconnect", [] { serviceVoicePreconnect(); });
  traceUiService("serviceVoiceReplySpeech", [] { serviceVoiceReplySpeech(); });
  if (!gCanvasSpriteActive && gUiMode != UiMode::Nes && !gInboxHttpBusy && !gVoiceReplySpeechBusy &&
      !gVoiceDialBusy && !gSubmitting && !gRecording && !gPlaybackActive && !gRealtimeDialBusy) {
    static uint32_t retryCanvasMs = 0;
    if (millis() - retryCanvasMs >= 1000) {
      retryCanvasMs = millis(); clearEmojiCache(); M5Cardputer.Speaker.end();
      restoreUiCanvasAfterNetwork();
      if (gCanvasSpriteActive) initSpeaker();
    }
  }
  servicePendingRealtimeStart();
  if (gUiMode == UiMode::Nes) { serviceNesApp(); delay(1); return; }
  serviceSetupPortal();
  updateImuMotion();
  updateStatusLed();
  gTimeValid = hasValidSystemTime();

  if (gPendingRestart) {
    delay(600);
    ESP.restart();
  }

  traceUiService("serviceDeferredBoot", [] { serviceDeferredBoot(); });
  if (bootBackgroundAllowsConnectivity()) {
    traceUiService("maintainConnectivity", [] { maintainConnectivity(); });
  }
  if (kUseHubWebSocket) {
    gWs.loop();
  }
  serviceOtaBootGuard();
  syncClockFromNtp(false);
  updateBatterySnapshot();
  serviceFocusCue();
  serviceFocusMetronome();
  serviceAlarm();
  serviceKeyRush();
  serviceChessDemo();
  serviceCheckersDemo();
  serviceMinesweeper();
  serviceBrainFlow();
  serviceTetris();
  serviceSmartLamp();
  serviceFocusLamp();
  serviceSonar();
  if (gUiMode == UiMode::IrRemote || gIrRemoteLearning) {
    serviceIrRemote();
  }
  serviceRfidLab();
  servicePet();
  traceUiService("processCompletedTextTurn", [] { processCompletedTextTurn(); });
  if (!gPendingTextTurns.empty()) maybeStartNextTextTurn();
  serviceMemoryGuard();
  updateVoiceTrigger();
  serviceRealtimeVoice();
  if (gRealtimeExclusiveMode) {
    return;
  }
  traceUiService("serviceRecordingToFile", [] { serviceRecordingToFile(); });
  traceUiService("servicePlaybackStream", [] { servicePlaybackStream(); });
  serviceDeferredDeviceActions();
  traceUiService("servicePendingOtaAction", [] { servicePendingOtaAction(); });
  servicePostInstallStory();
  serviceIdleScreensaver();
  traceUiService("servicePendingLogsUpload", [] { servicePendingLogsUpload(); });
  traceUiService("serviceAutoInboxPoll", [] { serviceAutoInboxPoll(); });
  servicePhuketWeather();

  if (gPlaybackActive && !gPlaybackStreaming && !gRealtimePlaybackActive &&
      !M5Cardputer.Speaker.isPlaying()) {
    gPlaybackActive = false;
    if (gRealtimeRestartAfterPlayback && gRealtimeHandsFreeActive) {
      gRealtimeNextListenMs = millis() + kRealtimeListenRestartDelayMs;
    }
    if (gDynamicPlaybackBuffer) {
      free(gDynamicPlaybackBuffer);
      gDynamicPlaybackBuffer = nullptr;
    }
    if (gTtsBuffer) {
      releaseTtsBuffer();
    }
    if (gRecordBuffer && !gRecording && !gSubmitting && !gThinking) {
      releaseRecordBuffer();
    }
    if (!gRecording && !gThinking && !gSubmitting) {
      setFaceMode(FaceMode::Idle);
      setStatus("Reply finished", 1000);
    }
  }

  updateBlink();

  uint32_t now = millis();
  uint32_t renderInterval = kRenderIntervalMs;
  if (gRecording || gSubmitting || gThinking) {
    renderInterval = (gThinking && !gRecording && gUiMode == UiMode::Home)
                         ? kThinkRenderIntervalMs
                         : kBusyRenderIntervalMs;
  }
  if (now - gLastRenderMs >= renderInterval) {
    render();
    gLastRenderMs = now;
  }
  uint32_t loopCostMs = millis() - loopStartMs;
  if (loopCostMs > gLoopMaxMs) {
    gLoopMaxMs = loopCostMs;
  }
  if (loopCostMs >= 120U && now - gLastLoopSlowMs >= 2000U) {
    gLastLoopSlowMs = now;
    logf("[LOOP] slow ms=%u max=%u mode=%d thinking=%d submit=%d playback=%d rt=%d/%d",
         static_cast<unsigned>(loopCostMs),
         static_cast<unsigned>(gLoopMaxMs),
         static_cast<int>(gUiMode),
         static_cast<int>(gThinking),
         static_cast<int>(gSubmitting),
         static_cast<int>(gPlaybackActive),
         static_cast<int>(gRealtimeActive),
         static_cast<int>(gRealtimeAwaiting));
  }
  delay(1); // Let idle tasks reclaim finished network-worker resources.
}
