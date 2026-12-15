# web_api.h - 离车泊入相关代码片段

源文件：`D:\p4build\away_park_backup_20261211\web_api.h`
命中行数：85　合并片段：10 段

## 行 3524-3549
```cpp


static const char *awayParkPhaseName(uint8_t phase) {
  switch (phase) {
    case AWAY_PARK_PHASE_IDLE: return "idle";
    case AWAY_PARK_PHASE_ARMED: return "armed";
    case AWAY_PARK_PHASE_BEGIN: return "begin";
    case AWAY_PARK_PHASE_PARKING: return "parking";
    case AWAY_PARK_PHASE_ABORTING: return "aborting";
    case AWAY_PARK_PHASE_DONE: return "done";
    case AWAY_PARK_PHASE_FAULT: return "fault";
    default: return "unknown";
  }
}

static const char *awayParkTxErrText(int32_t err) {
  switch (err) {
    case 0: return "";
    case AWAY_PARK_TX_ERR_ADMISSION: return "发送通道被召唤占用";
    case AWAY_PARK_TX_ERR_NO_STOCK: return "没有可用的原车泊车帧";
    case AWAY_PARK_TX_ERR_NO_DIRECTION: return "开始码没有发出去，请再点一次开始";
    case AWAY_PARK_TX_ERR_DISABLED: return "离车泊入总开关没开";
    case AWAY_PARK_TX_ERR_PARKED: return "车辆已经停好，不需要再开始";
    case AWAY_PARK_TX_ERR_BUSY: return "正在泊车，不能重复开始";
    case ESP_ERR_TIMEOUT: return "发送忙，稍后再试";
    case ESP_ERR_INVALID_STATE: return "放行条件未满足（数据线未醒或状态过期）";
```

## 行 3553-3557
```cpp
}

static String awayParkStatsJson() {
  const uint32_t now = (uint32_t)millis();
  bool enabled, simulationEnabled, simulationActive, sim30a, sim3a1a, sim3a1b, ready, parked, waitBrake;
```

## 行 3563-3612
```cpp
  uint8_t slotType, slotBus, activeDirection;
  uint32_t slotMs, slotRx;
  portENTER_CRITICAL(&awayParkMux);
  enabled = awayParkEnabled;
  simulationEnabled = awayParkSimulationEnabled;
  simulationActive = enabled && simulationEnabled;
  sim30a = awayParkSimulation30aValid;
  sim3a1a = awayParkSimulation3a1AValid;
  sim3a1b = awayParkSimulation3a1BValid;
  enabledAtMs = awayParkEnabledAtMs;
  ready = awayParkReady;
  parked = awayParkParked;
  waitBrake = awayParkWaitBrake;
  phase = awayParkPhase;
  request = awayParkRequest;
  session = awayParkSession;
  deadline = awayParkDeadlineMs;
  lastStock = awayParkLastStockMs;
  txOk = awayParkTxOk;
  txFail = awayParkTxFail;
  lastTxErr = awayParkLastTxErr;
  beginCount = awayParkBeginCount;
  abortCount = awayParkAbortCount;
  dasMs = awayParkDasMs;
  stockBus = awayParkLastStockBus;
  reason = awayParkLastReason;
  slotType = awayParkSlotType;
  slotBus = awayParkSlotBus;
  slotMs = awayParkSlotMs;
  slotRx = awayParkSlotRx;
  activeDirection = awayParkActiveDirection;
  portEXIT_CRITICAL(&awayParkMux);
  const bool dasFresh = dasMs != 0u &&
      (uint32_t)(now - dasMs) <= AWAY_PARK_DAS_FRESH_MS_PURE;
  const bool stockFresh = lastStock != 0u &&
      (uint32_t)(now - lastStock) <= AWAY_PARK_STOCK_FRESH_MS_PURE;
  uint8_t stockReq = 0;
  {
    uint8_t stockData[8] = {};
    uint8_t stockReqBus = 0;
    if (awayParkFreshStockLocked(now, stockData, stockReqBus)) {
      stockReq = awayParkDirectionFrom293Pure(stockData, 8u);
    }
  }
  const uint8_t state = awayParkStatePure(dasFresh, ready, parked, phase, false);
  uint32_t remaining = 0u;
  if ((phase == AWAY_PARK_PHASE_ARMED || phase == AWAY_PARK_PHASE_BEGIN ||
       phase == AWAY_PARK_PHASE_PARKING) && deadline != 0u &&
      (int32_t)(deadline - now) > 0) {
    remaining = (uint32_t)(deadline - now);
```

## 行 3617-3625
```cpp
  if (enabled) {
    const uint32_t elapsed = enabledAtMs ? (uint32_t)(now - enabledAtMs) : 0u;
    enableRemain = elapsed >= AWAY_PARK_ENABLE_TIMEOUT_MS_PURE
        ? 0u : (AWAY_PARK_ENABLE_TIMEOUT_MS_PURE - elapsed);
  }
  const bool slotFresh = slotMs != 0u &&
      (uint32_t)(now - slotMs) <= AWAY_PARK_SLOT_FRESH_MS_PURE;
  const uint32_t slotAge = slotMs ? (uint32_t)(now - slotMs) : 0u;
  String json;
```

## 行 3631-3642
```cpp
  jw.boolean("simulation30aValid", sim30a);
  jw.boolean("simulation3a1Valid", sim3a1a || sim3a1b);
  jw.u32("simulation30aDlc", awayParkSimulation30aDlc);
  jw.u32("simulationTxOk", awayParkSimulationTxOk);
  jw.u32("simulationTxFail", awayParkSimulationTxFail);
  jw.u32("simulationBlocked", awayParkSimulationBlocked);
  jw.u32("simulationLastId", awayParkSimulationLastId);
  jw.u32("simulationLastBus", awayParkSimulationLastBus);
  jw.boolean("supported", awayParkSupported());
  jw.string("phase", awayParkPhaseName(phase));
  jw.u32("state", (uint32_t)state);
  jw.boolean("ready", ready);
```

## 行 3661-3667
```cpp
  jw.u32("txFail", txFail);
  jw.i32("lastTxErr", lastTxErr);
  const char *lastTxErrText = awayParkTxErrText(lastTxErr);
  if (!lastTxErrText[0] &&
      (phase == AWAY_PARK_PHASE_BEGIN || phase == AWAY_PARK_PHASE_PARKING) &&
      !stockFresh) {
    lastTxErrText = "原车泊车帧暂时断了";
```

## 行 3676-3684
```cpp
}

static void httpAwayParkStats() {
  server.send(200, "application/json", awayParkStatsJson());
}

static void httpAwayParkUpdate() {
  bool enabled = false;
  if (!httpBoolArg("enabled", enabled)) {
```

## 行 3686-3710
```cpp
    return;
  }
  if (enabled && !awayParkSupported()) {
    server.send(409, "application/json",
                "{\"ok\":false,\"error\":\"away park unavailable\"}");
    return;
  }
  if (!awayParkEnabledApply(enabled)) {
    server.send(503, "application/json", "{\"ok\":false,\"error\":\"save failed\"}");
    return;
  }
  server.send(200, "application/json", awayParkStatsJson());
}

static void httpAwayParkBegin() {
  if (!awayParkSupported()) {
    server.send(409, "application/json",
                "{\"ok\":false,\"error\":\"away park unavailable\"}");
    return;
  }
  if (!awayParkBegin()) {
    const int32_t err = awayParkLastTxErrSnapshot();
    String reason = awayParkTxErrText(err);
    if (reason.length() == 0)
      reason = "开始被拦下：请检查总开关、P 挡和原车泊车帧";
```

## 行 3713-3726
```cpp
    return;
  }
  server.send(200, "application/json", awayParkStatsJson());
}

static void httpAwayParkAbort() {
  if (!awayParkAbort()) {
    server.send(409, "application/json",
                "{\"ok\":false,\"error\":\"abort blocked: not active\"}");
    return;
  }
  server.send(200, "application/json", awayParkStatsJson());
}

```

## 行 6774-6782
```cpp
    server.on("/api/summon-range-unlock/config", HTTP_POST,
              httpSummonRangeUnlockUpdate);
    server.on("/api/away-park/stats", HTTP_GET, httpAwayParkStats);
    server.on("/api/away-park/config", HTTP_GET, httpAwayParkStats);
    server.on("/api/away-park/config", HTTP_POST, httpAwayParkUpdate);
    server.on("/api/away-park/begin", HTTP_POST, httpAwayParkBegin);
    server.on("/api/away-park/abort", HTTP_POST, httpAwayParkAbort);
    server.on("/api/summon/stats", HTTP_GET, httpSummonStats);
    server.on("/api/summon/tlssc-enable", HTTP_POST, httpSummonTlsscEnable);
```


