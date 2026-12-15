# vehicle_logic.h - 离车泊入相关代码片段

源文件：`D:\p4build\away_park_backup_20261211\vehicle_logic.h`
命中行数：411　合并片段：18 段

## 行 2-6
```cpp
#include "vision_speed_control_pure.h"
#include "summon_range_unlock_pure.h"
#include "away_park_pure.h"
#pragma once

```

## 行 1146-1209
```cpp
// MCU_autoParkRequest on stock 0x293 frames, preserving all other bits.
// State feedback comes from 0x399 DAS_autoparkReady / DAS_autoParked.
static portMUX_TYPE awayParkMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool awayParkEnabled = false;
static volatile bool awayParkSimulationEnabled = false;
static volatile uint32_t awayParkEnabledAtMs = 0;
static volatile uint32_t awayParkSimulationRx30a=0,awayParkSimulationRx3a1=0,awayParkSimulationTxOk=0,awayParkSimulationTxFail=0,awayParkSimulationBlocked=0,awayParkSimulationLastTxMs=0;
static volatile uint16_t awayParkSimulationLastId=0; static volatile uint8_t awayParkSimulationLastBus=0;
static volatile uint8_t awayParkSimulation30aBus=P4_BODY;
static volatile uint8_t awayParkSimulation30aDlc=8;
static volatile uint32_t awayParkSimulation3c2LastMs=0;
static uint8_t awayParkSimulation30aData[8]={},awayParkSimulation3a1AData[8]={},awayParkSimulation3a1BData[8]={};
static volatile uint32_t awayParkSimulation30aMs=0,awayParkSimulation3a1AMs=0,awayParkSimulation3a1BMs=0;
static volatile bool awayParkSimulation30aValid=false,awayParkSimulation3a1AValid=false,awayParkSimulation3a1BValid=false;
static volatile uint8_t awayParkPhase = AWAY_PARK_PHASE_IDLE;
static volatile bool awayParkSimDoneRestored = false;
static volatile uint8_t awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
static volatile uint32_t awayParkSession = 0;
static volatile uint32_t awayParkArmMs = 0;
static volatile uint32_t awayParkPhaseMs = 0;
static volatile uint32_t awayParkDeadlineMs = 0;
static volatile uint32_t awayParkAbortUntilMs = 0;
static volatile uint32_t awayParkLastTxMs = 0;
static volatile uint32_t awayParkLastStockMs = 0;
static volatile uint8_t awayParkLastStockBus = 0;
static volatile uint32_t awayParkTxOk = 0;
static volatile uint32_t awayParkTxFail = 0;
static volatile int32_t awayParkLastTxErr = 0;
static uint8_t awayParkLastBStockData[8] = {};
static volatile uint8_t awayParkLastBStockDlc = 0;
static volatile uint32_t awayParkLastBStockMs = 0;
// 0x293 也可能从 A 口来（实车截图就是 CAN A）；A 路必须单独缓存，
// 否则“开始”永远只读 B 缓存，会把正常的原车方向当成没有方向。
static uint8_t awayParkLastAStockData[8] = {};
static volatile uint8_t awayParkLastAStockDlc = 0;
static volatile uint32_t awayParkLastAStockMs = 0;
static volatile uint32_t awayParkBeginCount = 0;
static volatile uint32_t awayParkAbortCount = 0;
static volatile uint8_t awayParkLastReason = 0;  // 0 none, 1 armed, 2 running, 3 done, 4 aborted, 5 timeout, 6 stock-stale, 7 tx-fail
static volatile bool awayParkDasFresh = false;
static volatile bool awayParkReady = false;
static volatile bool awayParkParked = false;
static volatile bool awayParkWaitBrake = false;
static volatile uint32_t awayParkDasMs = 0;
// 原车 0x293 高 4 位在实车“已选好车位”时仍为 0，不能当唯一方向来源。
// 0x24E PARK_pscVehSlot 的 byte0 低 2 位是原车真正选中的车位类型。
static volatile uint8_t awayParkSlotType = 0xFF;
static volatile uint8_t awayParkSlotBus = 0;  // 1=CAN A, 2=CAN B
static volatile uint32_t awayParkSlotMs = 0;
static volatile uint32_t awayParkSlotRx = 0;
static volatile uint8_t awayParkActiveDirection = 0;  // 1..4，开始后锁定

static void awayParkObserveDas399(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 4) return;
  const uint32_t now = (uint32_t)millis();
  portENTER_CRITICAL(&awayParkMux);
  awayParkReady = awayParkReadyBitPure(data, dlc);
  awayParkParked = awayParkParkedBitPure(data, dlc);
  awayParkWaitBrake = awayParkWaitBrakeBitPure(data, dlc);
  awayParkDasMs = now;
  awayParkDasFresh = true;
  portEXIT_CRITICAL(&awayParkMux);
}

```

## 行 1571-1575
```cpp

// 直接复用首页车辆状态里的 P 挡判断：首页显示 P，这里就立即清安全状态。
static bool awayParkGearParkedFresh(uint32_t now) {
  (void)now;
  portENTER_CRITICAL(&stateMux);
```

## 行 3092-3096
```cpp
    if (!das.valid) return;
    sumRx921++;
    awayParkObserveDas399(data, dlc);
    const uint32_t now = (uint32_t)millis();
    const uint8_t dasState4 = das.apState;
```

## 行 3385-3413
```cpp

// ── 离车泊车 runtime ────────────────────────────────────────────────
static bool awayParkSupported() {
  return true;  // Every supported vehicle profile exposes 0x293 / 0x399.
}

static bool awayParkStockFreshLocked(uint32_t now) {
  return awayParkLastStockMs != 0u &&
         (uint32_t)(now - awayParkLastStockMs) <= AWAY_PARK_STOCK_FRESH_MS_PURE;
}

// 取 A/B 两路里较新的那一帧原车 0x293。返回总线：1=A，2=B。
static bool awayParkFreshStockLocked(uint32_t now, uint8_t dataOut[8],
                                     uint8_t &busOut) {
  const bool aFresh = awayParkLastAStockDlc >= 8u &&
      awayParkLastAStockMs != 0u &&
      (uint32_t)(now - awayParkLastAStockMs) <= AWAY_PARK_STOCK_FRESH_MS_PURE;
  const bool bFresh = awayParkLastBStockDlc >= 8u &&
      awayParkLastBStockMs != 0u &&
      (uint32_t)(now - awayParkLastBStockMs) <= AWAY_PARK_STOCK_FRESH_MS_PURE;
  if (!aFresh && !bFresh) return false;
  if (aFresh && (!bFresh ||
      (int32_t)(awayParkLastAStockMs - awayParkLastBStockMs) >= 0)) {
    memcpy(dataOut, awayParkLastAStockData, 8u);
    busOut = 1u;
  } else {
    memcpy(dataOut, awayParkLastBStockData, 8u);
    busOut = 2u;
  }
```

## 行 3415-3437
```cpp
}

static bool awayParkDasFreshLocked(uint32_t now) {
  return awayParkDasMs != 0u &&
         (uint32_t)(now - awayParkDasMs) <= AWAY_PARK_DAS_FRESH_MS_PURE;
}

static bool awayParkSlotFreshLocked(uint32_t now) {
  return awayParkSlotMs != 0u &&
         (uint32_t)(now - awayParkSlotMs) <= AWAY_PARK_SLOT_FRESH_MS_PURE;
}

// 方向优先级：原车 0x293 高 4 位（如果有） > 0x24E 已选车位类型。
// 0x24E 的 0..3 正好映射到 1..4（左平行/左垂直/右平行/右垂直）。
static uint8_t awayParkBestDirectionLocked(uint32_t now,
                                           const uint8_t *stockData,
                                           bool haveStock) {
  uint8_t direction = haveStock ? awayParkDirectionFrom293Pure(stockData, 8u) : 0u;
  if (direction >= 1u && direction <= 4u) return direction;
  if (awayParkSlotFreshLocked(now)) {
    direction = awayParkDirectionFromSlotTypePure(awayParkSlotType);
    if (direction >= 1u && direction <= 4u) return direction;
  }
```

## 行 3439-3512
```cpp
}

static constexpr int32_t AWAY_PARK_TX_ERR_ADMISSION = 1000;
static constexpr int32_t AWAY_PARK_TX_ERR_NO_STOCK = 1001;
static constexpr int32_t AWAY_PARK_TX_ERR_NO_DIRECTION = 1002;
static constexpr int32_t AWAY_PARK_TX_ERR_DISABLED = 1003;
static constexpr int32_t AWAY_PARK_TX_ERR_PARKED = 1004;
static constexpr int32_t AWAY_PARK_TX_ERR_BUSY = 1005;

// 只记录原车 0x24E 选中的车位类型，不改帧、不回发。
static void awayParkObserveSlot24E(uint8_t bus, uint16_t id,
                                   const uint8_t *data, uint8_t dlc,
                                   uint32_t nowMs) {
  if (!data || dlc < 8 || id != AWAY_PARK_SLOT_VEH_ID_PURE) return;
  uint8_t slotType = 0xFF;
  const bool valid = awayParkSlotTypeFrom24EPure(data, dlc, &slotType);
  portENTER_CRITICAL(&awayParkMux);
  awayParkSlotRx++;
  if (valid) {
    awayParkSlotMs = nowMs;
    awayParkSlotBus = bus;
    awayParkSlotType = slotType;
  }
  portEXIT_CRITICAL(&awayParkMux);
}

static int32_t awayParkLastTxErrSnapshot() {
  portENTER_CRITICAL(&awayParkMux);
  const int32_t err = awayParkLastTxErr;
  portEXIT_CRITICAL(&awayParkMux);
  return err;
}

static void awayParkDirectionDiagSnapshot(uint8_t &slotType, bool &slotFresh,
                                          uint8_t &activeDir, uint32_t &slotAgeMs,
                                          uint32_t &slotRx) {
  const uint32_t now = (uint32_t)millis();
  portENTER_CRITICAL(&awayParkMux);
  slotType = awayParkSlotType;
  activeDir = awayParkActiveDirection;
  slotAgeMs = awayParkSlotMs ? (uint32_t)(now - awayParkSlotMs) : 0u;
  slotFresh = awayParkSlotMs != 0u &&
      (uint32_t)(now - awayParkSlotMs) <= AWAY_PARK_SLOT_FRESH_MS_PURE;
  slotRx = awayParkSlotRx;
  portEXIT_CRITICAL(&awayParkMux);
}

static void awayParkSetPhaseLocked(uint8_t phase, uint32_t now) {
  awayParkPhase = phase;
  awayParkPhaseMs = now;
  if (phase != AWAY_PARK_PHASE_DONE) awayParkSimDoneRestored = false;
}

// 关总开关时，先拿最近一帧原车 0x293 补发一次“中止(7)”，再停止。
// A/B 两路哪一帧新就用哪一路；没有可用原车帧时不伪造，交给页面提示原因。
static bool awayParkSendAbortFromCachedStock(uint32_t now) {
  uint8_t data[8] = {};
  uint8_t stockBus = 0;
  bool have = false;
  portENTER_CRITICAL(&awayParkMux);
  have = awayParkFreshStockLocked(now, data, stockBus);
  portEXIT_CRITICAL(&awayParkMux);
  if (!have) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_STOCK;
    portEXIT_CRITICAL(&awayParkMux);
    return false;
  }
  if (!twaiNonSummonAdmissionOpen()) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkLastTxErr = AWAY_PARK_TX_ERR_ADMISSION;
    portEXIT_CRITICAL(&awayParkMux);
    return false;
  }
```

## 行 3515-3527
```cpp
  if (stockBus == 1u) {
    struct CanFrame out = {};
    out.can_id = AWAY_PARK_CHASSIS_ID_PURE;
    out.can_dlc = 8;
    out.bus = p4CanBusA();
    memcpy(out.data, data, 8);
    if (!awayParkApply293Pure(out.data, out.can_dlc,
                              AWAY_PARK_REQ_ABORT_PURE)) {
      portENTER_CRITICAL(&awayParkMux);
      awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_DIRECTION;
      portEXIT_CRITICAL(&awayParkMux);
      return false;
    }
```

## 行 3535-3546
```cpp
  } else {
    twai_message_t out = {};
    out.identifier = AWAY_PARK_CHASSIS_ID_PURE;
    out.data_length_code = 8;
    memcpy(out.data, data, 8);
    if (!awayParkApply293Pure(out.data, out.data_length_code,
                              AWAY_PARK_REQ_ABORT_PURE)) {
      portENTER_CRITICAL(&awayParkMux);
      awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_DIRECTION;
      portEXIT_CRITICAL(&awayParkMux);
      return false;
    }
```

## 行 3554-3562
```cpp
                               out.data, err == ESP_OK);
  }
  portENTER_CRITICAL(&awayParkMux);
  awayParkLastTxMs = now;
  awayParkLastTxErr = (err == ESP_OK) ? 0 : (int32_t)err;
  if (err == ESP_OK) awayParkTxOk++; else awayParkTxFail++;
  portEXIT_CRITICAL(&awayParkMux);
  return err == ESP_OK;
}
```

## 行 3564-3584
```cpp
// 原车 0x293 短暂断流时，用最近一帧 A/B 原车帧继续补发“开始”，
// 避免只靠原车来帧而把一次正常泊车误判成“发送中断”。
static void awayParkResendTick(uint32_t now) {
  bool enabled;
  uint8_t phase, request, direction;
  uint32_t lastTx;
  portENTER_CRITICAL(&awayParkMux);
  enabled = awayParkEnabled;
  phase = awayParkPhase;
  request = awayParkRequest;
  direction = awayParkActiveDirection;
  lastTx = awayParkLastTxMs;
  portEXIT_CRITICAL(&awayParkMux);
  if (!enabled || request != AWAY_PARK_REQ_BEGIN_PURE ||
      (phase != AWAY_PARK_PHASE_BEGIN && phase != AWAY_PARK_PHASE_PARKING)) {
    return;
  }
  if (lastTx != 0u &&
      (uint32_t)(now - lastTx) < AWAY_PARK_RESEND_INTERVAL_MS_PURE) {
    return;
  }
```

## 行 3587-3603
```cpp
  uint8_t stockBus = 0;
  bool have = false;
  portENTER_CRITICAL(&awayParkMux);
  have = awayParkFreshStockLocked(now, data, stockBus);
  portEXIT_CRITICAL(&awayParkMux);
  if (!have) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_STOCK;
    portEXIT_CRITICAL(&awayParkMux);
    return;
  }
  if (!twaiNonSummonAdmissionOpen()) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkLastTxErr = AWAY_PARK_TX_ERR_ADMISSION;
    portEXIT_CRITICAL(&awayParkMux);
    return;
  }
```

## 行 3607-3618
```cpp
  if (stockBus == 1u) {
    struct CanFrame out = {};
    out.can_id = AWAY_PARK_CHASSIS_ID_PURE;
    out.can_dlc = 8;
    out.bus = p4CanBusA();
    memcpy(out.data, data, 8);
    if (!awayParkApply293Pure(out.data, out.can_dlc, request, direction)) {
      portENTER_CRITICAL(&awayParkMux);
      awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_DIRECTION;
      portEXIT_CRITICAL(&awayParkMux);
      return;
    }
```

## 行 3622-3632
```cpp
  } else {
    twai_message_t out = {};
    out.identifier = AWAY_PARK_CHASSIS_ID_PURE;
    out.data_length_code = 8;
    memcpy(out.data, data, 8);
    if (!awayParkApply293Pure(out.data, out.data_length_code, request, direction)) {
      portENTER_CRITICAL(&awayParkMux);
      awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_DIRECTION;
      portEXIT_CRITICAL(&awayParkMux);
      return;
    }
```

## 行 3636-3942
```cpp
                               out.data, err == ESP_OK);
  }
  portENTER_CRITICAL(&awayParkMux);
  awayParkLastTxMs = now;
  awayParkLastTxErr = (err == ESP_OK) ? 0 : (int32_t)err;
  if (err == ESP_OK) awayParkTxOk++; else awayParkTxFail++;
  portEXIT_CRITICAL(&awayParkMux);
}

static bool awayParkSimulationApply(bool enabled) {
  if (!featureBoolPersist("apSimMask", enabled)) return false;
  portENTER_CRITICAL(&awayParkMux); awayParkSimulationEnabled = enabled; portEXIT_CRITICAL(&awayParkMux);
  return true;
}

static void awayParkSimulationRestoreStock();

static bool awayParkEnabledApply(bool enabled) {
  const bool saved = featureBoolPersist("apEnabled", enabled);
  const bool simSaved = awayParkSimulationApply(enabled);
  if (!saved || !simSaved) return false;
  const uint32_t now = (uint32_t)millis();
  bool shouldAbort = false;
  portENTER_CRITICAL(&awayParkMux);
  const bool wasEnabled = awayParkEnabled;
  const uint8_t previousPhase = awayParkPhase;
  awayParkEnabled = enabled;
  awayParkEnabledAtMs = enabled ? now : 0;
  if (!enabled) {
    shouldAbort = wasEnabled &&
        (previousPhase == AWAY_PARK_PHASE_BEGIN ||
         previousPhase == AWAY_PARK_PHASE_PARKING ||
         (previousPhase == AWAY_PARK_PHASE_FAULT && awayParkTxOk > 0u));
    awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
    awayParkPhase = AWAY_PARK_PHASE_IDLE;
    awayParkDeadlineMs = 0u;
    awayParkAbortUntilMs = 0u;
    awayParkActiveDirection = 0u;
    awayParkLastReason = shouldAbort ? 4u : 0u;
    if (!shouldAbort) awayParkLastTxErr = 0;
    awayParkSession++;
  }
  portEXIT_CRITICAL(&awayParkMux);
  if (shouldAbort) {
    (void)awayParkSendAbortFromCachedStock(now);
    portENTER_CRITICAL(&awayParkMux);
    awayParkAbortCount++;
    portEXIT_CRITICAL(&awayParkMux);
  }
  // 总开关关闭后，先把原车帧原样补发回去，把之前改写的座椅/安全带/门状态顶掉。
  if (!enabled) awayParkSimulationRestoreStock();
  return true;
}

static bool awayParkBegin() {
  const uint32_t now = (uint32_t)millis();
  bool ok = false;
  portENTER_CRITICAL(&awayParkMux);
  const bool enabled = awayParkEnabled;
  const bool parked = awayParkParked;
  const bool dasFresh = awayParkDasFreshLocked(now);
  const bool ready = awayParkReady;
  const bool stockFresh = awayParkStockFreshLocked(now);
  uint8_t direction = 0;
  uint8_t stockData[8] = {};
  uint8_t stockBus = 0;
  const bool haveStock = awayParkFreshStockLocked(now, stockData, stockBus);
  direction = awayParkBestDirectionLocked(now, stockData, haveStock);
  (void)stockBus;
  if (!enabled) {
    awayParkLastTxErr = AWAY_PARK_TX_ERR_DISABLED;
  } else if (parked) {
    awayParkLastTxErr = AWAY_PARK_TX_ERR_PARKED;
  } else if (!stockFresh) {
    awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_STOCK;
  } else if (awayParkPhase == AWAY_PARK_PHASE_BEGIN ||
             awayParkPhase == AWAY_PARK_PHASE_PARKING ||
             awayParkPhase == AWAY_PARK_PHASE_ABORTING) {
    awayParkLastTxErr = AWAY_PARK_TX_ERR_BUSY;
  } else {
    awayParkLastTxErr = 0;
  }
  if (enabled && !parked && stockFresh &&
      awayParkPhase != AWAY_PARK_PHASE_BEGIN &&
      awayParkPhase != AWAY_PARK_PHASE_PARKING &&
      awayParkPhase != AWAY_PARK_PHASE_ABORTING) {
    awayParkSession++;
    awayParkArmMs = now;
    awayParkDeadlineMs = now + AWAY_PARK_RUN_TIMEOUT_MS_PURE;
    awayParkAbortUntilMs = 0u;
    awayParkBeginCount++;
    awayParkActiveDirection = direction;
    if (dasFresh && ready) {
      awayParkRequest = AWAY_PARK_REQ_BEGIN_PURE;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_BEGIN, now);
      awayParkLastReason = 2u;  // running
    } else {
      awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_ARMED, now);
      awayParkLastReason = 1u;  // armed / waiting for ready
    }
    ok = true;
  }
  portEXIT_CRITICAL(&awayParkMux);
  return ok;
}

static bool awayParkAbort() {
  const uint32_t now = (uint32_t)millis();
  bool ok = false;
  bool shouldSendAbort = false;
  portENTER_CRITICAL(&awayParkMux);
  const uint8_t phase = awayParkPhase;
  if (awayParkEnabled &&
      (phase == AWAY_PARK_PHASE_ARMED || phase == AWAY_PARK_PHASE_BEGIN ||
       phase == AWAY_PARK_PHASE_PARKING || phase == AWAY_PARK_PHASE_FAULT)) {
    awayParkAbortCount++;
    awayParkLastReason = 4u;  // aborted
    if (phase == AWAY_PARK_PHASE_ARMED) {
      awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_IDLE, now);
    } else {
      awayParkRequest = AWAY_PARK_REQ_ABORT_PURE;
      awayParkAbortUntilMs = now + AWAY_PARK_ABORT_HOLD_MS_PURE;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_ABORTING, now);
      shouldSendAbort = true;
    }
    ok = true;
  }
  portEXIT_CRITICAL(&awayParkMux);
  if (shouldSendAbort) (void)awayParkSendAbortFromCachedStock(now);
  return ok;
}

static void awayParkCancelToFaultLocked(uint8_t reason, uint32_t now) {
  awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
  awayParkAbortUntilMs = 0u;
  awayParkLastReason = reason;
  awayParkSetPhaseLocked(AWAY_PARK_PHASE_FAULT, now);
}

static bool awayParkSimulationGateLocked(){return awayParkEnabled&&awayParkSimulationEnabled;}
static void awayParkSimulationRecordTx(uint8_t bus,uint16_t id,bool ok,uint32_t now){portENTER_CRITICAL(&awayParkMux);if(ok)awayParkSimulationTxOk++;else awayParkSimulationTxFail++;awayParkSimulationLastTxMs=now;awayParkSimulationLastBus=bus;awayParkSimulationLastId=id;portEXIT_CRITICAL(&awayParkMux);}
static bool awayParkSimulationSend30a(const uint8_t*stock,uint8_t dlc,bool adv,uint32_t now,uint8_t bus){if(dlc!=4u&&dlc!=8u)return false;struct CanFrame o={};o.can_id=0x30A;o.can_dlc=dlc;o.bus=(bus<P4_CAN_COUNT)?bus:(uint8_t)P4_BODY;memcpy(o.data,stock,dlc);uint8_t probe[8];memcpy(probe,o.data,dlc);if(!awayParkSimulationApply30aPure(probe,dlc,7,false))return false;if(memcmp(probe,o.data,dlc)==0)return false;if(!awayParkSimulationApply30aPure(o.data,dlc,7,adv))return false;if(!p4CanAllRunning()||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return false;const esp_err_t err=p4CanSendFrame(&o);const bool ok=err==ESP_OK;canATraceRecordTx(&o,ok?NATIVE_A_TX_OK:NATIVE_A_TX_SEND_ERROR,err,CAN_TX_TRACE_SOURCE_DEFAULT);xSemaphoreGive(canTxBarrierMutex);awayParkSimulationRecordTx(o.bus,0x30A,ok,now);return ok;}
static bool awayParkSimulationSend3a1A(const uint8_t*stock,bool adv,uint32_t now){struct CanFrame o={};o.can_id=0x3A1;o.can_dlc=8;memcpy(o.data,stock,8);uint8_t probe[8];memcpy(probe,o.data,8);if(!awayParkSimulationApply3a1Pure(probe,8,7,false))return false;if(memcmp(probe,o.data,8)==0)return false;if(!awayParkSimulationApply3a1Pure(o.data,8,7,adv))return false;if(!p4CanAllRunning()||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return false;const esp_err_t err=p4CanSendFrame(&o);const bool ok=err==ESP_OK;canATraceRecordTx(&o,ok?NATIVE_A_TX_OK:NATIVE_A_TX_SEND_ERROR,err,CAN_TX_TRACE_SOURCE_DEFAULT);xSemaphoreGive(canTxBarrierMutex);awayParkSimulationRecordTx(1,0x3A1,ok,now);return ok;}
static bool awayParkSimulationSend3a1B(const uint8_t*stock,bool adv,uint32_t now){if(!twaiNonSummonAdmissionOpen())return false;twai_message_t o={};o.identifier=0x3A1;o.data_length_code=8;memcpy(o.data,stock,8);uint8_t probe[8];memcpy(probe,o.data,8);if(!awayParkSimulationApply3a1Pure(probe,8,7,false))return false;if(memcmp(probe,o.data,8)==0)return false;if(!awayParkSimulationApply3a1Pure(o.data,8,7,adv))return false;esp_err_t e=canTxTwaiTransmitWithMaskTagged(&o,canTxEpochSnapshot(),CAN_TX_FRESH_VH,CAN_TX_TRACE_SOURCE_DEFAULT);researchCaptureObserveTxVh(0x3A1,8,o.data,e==ESP_OK);awayParkSimulationRecordTx(2,0x3A1,e==ESP_OK,now);return e==ESP_OK;}
// 离车泊入要发一帧 0x3C2 回去，得先有一帧原车 0x3C2 当模板。
// 以前借喇叭连响那份缓存，喇叭连响删掉后改成自己存一份（只存、不发）。
static constexpr uint32_t AWAY_PARK_STOCK_3C2_FRESH_MS = 3000u;
static portMUX_TYPE awayParkStock3c2Mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t awayParkStock3c2[8] = {};
static uint8_t awayParkStock3c2Bus = 0xff;
static bool awayParkStock3c2Valid = false;
static uint32_t awayParkStock3c2Ms = 0u;
static void awayParkStockObserve3c2(uint8_t bus, uint16_t id, uint8_t dlc,
                                    const uint8_t* data, uint32_t nowMs) {
  if (id != 0x3C2u || dlc != 8u || !data) return;
  portENTER_CRITICAL(&awayParkStock3c2Mux);
  for (uint8_t i = 0; i < 8u; ++i) awayParkStock3c2[i] = data[i];
  awayParkStock3c2Bus = bus;
  awayParkStock3c2Valid = true;
  awayParkStock3c2Ms = nowMs;
  portEXIT_CRITICAL(&awayParkStock3c2Mux);
}
static bool awayParkSimulationSend3c2(uint32_t now){uint8_t data[8]={};bool valid=false;uint8_t bus=0xff;portENTER_CRITICAL(&awayParkStock3c2Mux);valid=awayParkStock3c2Valid&&awayParkStock3c2Ms!=0u&&(uint32_t)(now-awayParkStock3c2Ms)<=AWAY_PARK_STOCK_3C2_FRESH_MS;if(valid){for(uint8_t i=0;i<8u;++i)data[i]=awayParkStock3c2[i];bus=awayParkStock3c2Bus;}portEXIT_CRITICAL(&awayParkStock3c2Mux);if(!valid||bus>=P4_CAN_COUNT)return false;const uint8_t before[8]={data[0],data[1],data[2],data[3],data[4],data[5],data[6],data[7]};if(!awayParkSimulationApply3c2Pure(data,8u,7u))return false;if(memcmp(before,data,8)==0)return false;if(!p4CanAllRunning())return false;if(xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return false;struct CanFrame o={};o.can_id=0x3C2;o.can_dlc=8;o.bus=bus;memcpy(o.data,data,8);const esp_err_t err=p4CanSendFrame(&o);const bool ok=err==ESP_OK;canATraceRecordTx(&o,ok?NATIVE_A_TX_OK:NATIVE_A_TX_SEND_ERROR,err,CAN_TX_TRACE_SOURCE_DEFAULT);xSemaphoreGive(canTxBarrierMutex);return ok;}
static bool awayParkSimulationSendRaw(uint16_t id,const uint8_t*data,uint8_t dlc,uint8_t bus){if(!data||dlc>8u||bus>=P4_CAN_COUNT||!canTxBarrierMutex)return false; // 离车泊入只看座椅/安全带/门，绝不碰 0x331。
if(id==0x331u)return false;if(!p4CanAllRunning())return false;if(xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return false;struct CanFrame o={};o.can_id=id;o.can_dlc=dlc;o.bus=bus;memcpy(o.data,data,dlc);const esp_err_t err=p4CanSendFrame(&o);xSemaphoreGive(canTxBarrierMutex);return err==ESP_OK;}
static bool awayParkSimulationSendRaw3a1B(const uint8_t*data){if(!data||!p4CanAllRunning()||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return false;struct CanFrame o={};o.can_id=0x3A1;o.can_dlc=8;o.bus=(uint8_t)P4_CHASSIS;memcpy(o.data,data,8);const esp_err_t e=p4CanSendFrame(&o);xSemaphoreGive(canTxBarrierMutex);return e==ESP_OK;}
static void awayParkSimulationRestoreStock(){
  uint8_t d30a[8]={},d3a1a[8]={},d3a1b[8]={},d3c2[8]={};
  bool v30a=false,v3a1a=false,v3a1b=false,v3c2=false;
  uint8_t b30a=P4_BODY,b3a1a=P4_BODY,b3c2=P4_BODY,dlc30a=8;
  portENTER_CRITICAL(&awayParkMux);
  v30a=awayParkSimulation30aValid;if(v30a){memcpy(d30a,awayParkSimulation30aData,8);b30a=awayParkSimulation30aBus;dlc30a=awayParkSimulation30aDlc;}
  v3a1a=awayParkSimulation3a1AValid;if(v3a1a)memcpy(d3a1a,awayParkSimulation3a1AData,8);
  v3a1b=awayParkSimulation3a1BValid;if(v3a1b)memcpy(d3a1b,awayParkSimulation3a1BData,8);
  portEXIT_CRITICAL(&awayParkMux);
  portENTER_CRITICAL(&awayParkStock3c2Mux);
  v3c2=awayParkStock3c2Valid;if(v3c2){for(uint8_t i=0;i<8u;++i)d3c2[i]=awayParkStock3c2[i];b3c2=awayParkStock3c2Bus;}
  portEXIT_CRITICAL(&awayParkStock3c2Mux);
  for(uint8_t pass=0;pass<2u;++pass){
    if(v30a)(void)awayParkSimulationSendRaw(0x30A,d30a,dlc30a,b30a);
    if(v3a1a)(void)awayParkSimulationSendRaw(0x3A1,d3a1a,8,b3a1a);
    if(v3a1b)(void)awayParkSimulationSendRaw3a1B(d3a1b);
    if(v3c2)(void)awayParkSimulationSendRaw(0x3C2,d3c2,8,b3c2);
    delay(2);
  }
}
static void awayParkSimulationObserveA(const struct CanFrame&s,uint32_t now){uint16_t id=s.can_id&0x7FF;if((s.can_id&0xC0000000UL)||(id!=0x30A&&id!=0x3A1))return;if((id==0x30A&&s.can_dlc!=4u&&s.can_dlc!=8u)||(id==0x3A1&&s.can_dlc!=8u))return;bool gate=false,valid=false;portENTER_CRITICAL(&awayParkMux);gate=awayParkSimulationGateLocked();if(id==0x30A){const bool ck=(s.can_dlc==4u)?(awayParkSimulationChecksum30a4Pure(s.data)==s.data[3]):(awayParkSimulationChecksum30aPure(s.data)==s.data[7]);if(ck){memcpy(awayParkSimulation30aData,s.data,8);awayParkSimulation30aMs=now;awayParkSimulation30aBus=s.bus;awayParkSimulation30aDlc=s.can_dlc;awayParkSimulation30aValid=true;awayParkSimulationRx30a++;valid=true;}}else if(id==0x3A1&&(s.data[6]&15)==2&&awayParkSimulationChecksum3a1Pure(s.data)==s.data[7]){memcpy(awayParkSimulation3a1AData,s.data,8);awayParkSimulation3a1AMs=now;awayParkSimulation3a1AValid=true;awayParkSimulationRx3a1++;valid=true;}portEXIT_CRITICAL(&awayParkMux);if(gate&&valid){if(id==0x30A)(void)awayParkSimulationSend30a(s.data,s.can_dlc,true,now,s.bus);else(void)awayParkSimulationSend3a1A(s.data,true,now);}}
static void awayParkSimulationObserveB(const twai_message_t&s,uint32_t now){if(s.extd||s.rtr||s.identifier!=0x3A1||s.data_length_code!=8||(s.data[6]&15)!=2||awayParkSimulationChecksum3a1Pure(s.data)!=s.data[7])return;bool gate;portENTER_CRITICAL(&awayParkMux);memcpy(awayParkSimulation3a1BData,s.data,8);awayParkSimulation3a1BMs=now;awayParkSimulation3a1BValid=true;awayParkSimulationRx3a1++;gate=awayParkSimulationGateLocked();portEXIT_CRITICAL(&awayParkMux);if(gate)(void)awayParkSimulationSend3a1B(s.data,true,now);}
static void awayParkSimulationResendTick(uint32_t now){
  // 不再 2ms 连续灌模拟帧：只跟着原车 0x30A/0x3A1/0x3C2 各回一帧。
  // 连续灌会把计数器/开关帧打成重复帧，车机会误判驾驶员离座直接挂 P。
  (void)now;
}
static void awayParkTick(uint32_t now) {
  bool enableTimedOut = false;
  uint8_t timeoutPhase = AWAY_PARK_PHASE_IDLE;
  portENTER_CRITICAL(&awayParkMux);
  timeoutPhase = awayParkPhase;
  enableTimedOut = awayParkEnabled && awayParkEnabledAtMs != 0u &&
      (uint32_t)(now - awayParkEnabledAtMs) >= AWAY_PARK_ENABLE_TIMEOUT_MS_PURE;
  portEXIT_CRITICAL(&awayParkMux);
  // 2 分钟自动关闭只在空闲/完成/故障时执行；泊车进行中不能把模拟安全状态掐掉。
  if (enableTimedOut && (timeoutPhase == AWAY_PARK_PHASE_IDLE ||
                         timeoutPhase == AWAY_PARK_PHASE_DONE ||
                         timeoutPhase == AWAY_PARK_PHASE_FAULT)) {
    (void)awayParkEnabledApply(false);
    return;
  }
  portENTER_CRITICAL(&awayParkMux);
  const bool dasFresh = awayParkDasFreshLocked(now);
  const bool ready = awayParkReady;
  const bool parked = awayParkParked;
  const bool stockFresh = awayParkStockFreshLocked(now);
  uint8_t phase = awayParkPhase;

  if (phase == AWAY_PARK_PHASE_ARMED) {
    if ((int32_t)(now - awayParkArmMs) > (int32_t)AWAY_PARK_ARM_WINDOW_MS_PURE) {
      awayParkCancelToFaultLocked(5u, now);  // timeout
    } else if (dasFresh && ready && stockFresh) {
      awayParkRequest = AWAY_PARK_REQ_BEGIN_PURE;
      awayParkLastReason = 2u;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_BEGIN, now);
    }
  } else if (phase == AWAY_PARK_PHASE_BEGIN) {
    if (parked) {
      awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
      awayParkLastReason = 3u;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_DONE, now);
    } else if ((int32_t)(now - awayParkDeadlineMs) >= 0) {
      awayParkCancelToFaultLocked(5u, now);
    } else if (!stockFresh &&
               (awayParkLastStockMs == 0u ||
                (uint32_t)(now - awayParkLastStockMs) > AWAY_PARK_STOCK_LOST_FAULT_MS_PURE)) {
      awayParkCancelToFaultLocked(6u, now);
    } else if (stockFresh && (int32_t)(now - awayParkPhaseMs) >= 1500) {
      awayParkLastReason = 2u;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_PARKING, now);
    }
  } else if (phase == AWAY_PARK_PHASE_PARKING) {
    if (parked) {
      awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
      awayParkLastReason = 3u;
      awayParkSetPhaseLocked(AWAY_PARK_PHASE_DONE, now);
    } else if ((int32_t)(now - awayParkDeadlineMs) >= 0) {
      awayParkCancelToFaultLocked(5u, now);
    } else if (!stockFresh &&
               (awayParkLastStockMs == 0u ||
                (uint32_t)(now - awayParkLastStockMs) > AWAY_PARK_STOCK_LOST_FAULT_MS_PURE)) {
      awayParkCancelToFaultLocked(6u, now);
    }
  } else if (phase == AWAY_PARK_PHASE_ABORTING) {
    if ((int32_t)(now - awayParkAbortUntilMs) >= 0) {
      awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
      awayParkLastReason = 4u;
      awayParkSetPhaseLocked(parked ? AWAY_PARK_PHASE_DONE : AWAY_PARK_PHASE_IDLE, now);
    }
  } else if (phase == AWAY_PARK_PHASE_DONE || phase == AWAY_PARK_PHASE_FAULT) {
    awayParkRequest = AWAY_PARK_REQ_NONE_PURE;
  }

  phase = awayParkPhase;
  if ((phase == AWAY_PARK_PHASE_BEGIN || phase == AWAY_PARK_PHASE_PARKING ||
       phase == AWAY_PARK_PHASE_ABORTING) &&
      awayParkTxOk > 0u) {
    const uint32_t lastTx = awayParkLastTxMs;
    if (lastTx != 0u && stockFresh &&
        (uint32_t)(now - lastTx) > AWAY_PARK_TX_STALL_MS_PURE) {
      awayParkCancelToFaultLocked(7u, now);  // tx stalled
    }
  }
  portEXIT_CRITICAL(&awayParkMux);
  awayParkResendTick(now);
  awayParkSimulationResendTick(now);
}

static void awayParkObserve293CanA(const struct CanFrame &src) {
  if ((src.can_id & 0xC0000000UL) != 0 || src.can_dlc < 8) return;
  const uint32_t now = (uint32_t)millis();
  bool enabled;
  uint8_t request, phase, direction;
  portENTER_CRITICAL(&awayParkMux);
  awayParkLastStockMs = now;
  awayParkLastStockBus = 1u;
  memcpy(awayParkLastAStockData, src.data, 8u);
  awayParkLastAStockDlc = src.can_dlc;
  awayParkLastAStockMs = now;
  enabled = awayParkEnabled;
  request = awayParkRequest;
  phase = awayParkPhase;
  direction = awayParkActiveDirection;
  portEXIT_CRITICAL(&awayParkMux);
  if (!enabled || request == AWAY_PARK_REQ_NONE_PURE ||
      phase != AWAY_PARK_PHASE_BEGIN && phase != AWAY_PARK_PHASE_PARKING &&
      phase != AWAY_PARK_PHASE_ABORTING) return;

  struct CanFrame out = {};
  out.can_id = AWAY_PARK_CHASSIS_ID_PURE;
  out.can_dlc = 8;
  memcpy(out.data, src.data, 8);
  if (!awayParkApply293Pure(out.data, out.can_dlc, request, direction)) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_DIRECTION;
    portEXIT_CRITICAL(&awayParkMux);
    return;
  }
```

## 行 3945-3987
```cpp
  const bool attempted = canTxNativeASend(&out, txEpoch, nativeAErr, nullptr);
  const bool ok = attempted && nativeAErr == ESP_OK;
  portENTER_CRITICAL(&awayParkMux);
  awayParkLastTxMs = now;
  awayParkLastTxErr = ok ? 0 : (attempted ? (int32_t)nativeAErr : (int32_t)ESP_ERR_TIMEOUT);
  if (ok) awayParkTxOk++; else awayParkTxFail++;
  portEXIT_CRITICAL(&awayParkMux);
}

static void awayParkObserve293CanB(const twai_message_t &src) {
  if (src.extd || src.rtr || src.data_length_code < 8) return;
  const uint32_t now = (uint32_t)millis();
  bool enabled;
  uint8_t request, phase, direction;
  portENTER_CRITICAL(&awayParkMux);
  awayParkLastStockMs = now;
  awayParkLastStockBus = 2u;
  memcpy(awayParkLastBStockData, src.data, 8);
  awayParkLastBStockDlc = src.data_length_code;
  awayParkLastBStockMs = now;
  enabled = awayParkEnabled;
  request = awayParkRequest;
  phase = awayParkPhase;
  direction = awayParkActiveDirection;
  portEXIT_CRITICAL(&awayParkMux);
  if (!enabled || request == AWAY_PARK_REQ_NONE_PURE ||
      phase != AWAY_PARK_PHASE_BEGIN && phase != AWAY_PARK_PHASE_PARKING &&
      phase != AWAY_PARK_PHASE_ABORTING) return;
  if (!twaiNonSummonAdmissionOpen()) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkTxFail++;
    awayParkLastTxErr = AWAY_PARK_TX_ERR_ADMISSION;
    portEXIT_CRITICAL(&awayParkMux);
    return;
  }

  twai_message_t out = src;
  if (!awayParkApply293Pure(out.data, out.data_length_code, request, direction)) {
    portENTER_CRITICAL(&awayParkMux);
    awayParkLastTxErr = AWAY_PARK_TX_ERR_NO_DIRECTION;
    portEXIT_CRITICAL(&awayParkMux);
    return;
  }
```

## 行 3991-3999
```cpp
  researchCaptureObserveTxVh((uint16_t)out.identifier, out.data_length_code,
                             out.data, err == ESP_OK);
  portENTER_CRITICAL(&awayParkMux);
  awayParkLastTxMs = now;
  awayParkLastTxErr = (err == ESP_OK) ? 0 : (int32_t)err;
  if (err == ESP_OK) awayParkTxOk++; else awayParkTxFail++;
  portEXIT_CRITICAL(&awayParkMux);
}

```

## 行 5779-5787
```cpp
    }
    if (featuresOpened && prefs.isKey("apEnabled")) {
      portENTER_CRITICAL(&awayParkMux);
      awayParkEnabled = prefs.getBool("apEnabled", false);
      awayParkEnabledAtMs = awayParkEnabled ? (uint32_t)millis() : 0u;
      awayParkSimulationEnabled = awayParkEnabled;
      portEXIT_CRITICAL(&awayParkMux);
    }
    uint8_t bytes[14] = {}; bool found = false;
```


