#pragma once
#include "tesla_can_fields_pure.h"
#include <stdint.h>
#include <stddef.h>

// Clean-room port of the reference firmware's "离车泊车" CAN path.
// The reverse-engineering package names the command frame "autoPark293"; the
// public Tesla DBC places MCU_autoParkRequest on 0x293 bits 26..29.
static constexpr uint16_t AWAY_PARK_CHASSIS_ID_PURE = 0x293;
static constexpr uint16_t AWAY_PARK_DAS_ID_PURE = 0x399;
// 底盘泊车 ECU 的“本车目标车位”帧；老款 Model 3/Y 在 CHASSIS/CAN B。
static constexpr uint16_t AWAY_PARK_SLOT_VEH_ID_PURE = 0x24E;
static constexpr uint32_t AWAY_PARK_SLOT_FRESH_MS_PURE = 1000u;

static constexpr uint8_t AWAY_PARK_REQ_NONE_PURE = 0;
static constexpr uint8_t AWAY_PARK_REQ_BEGIN_PURE = 12;
static constexpr uint8_t AWAY_PARK_REQ_ABORT_PURE = 7;

static constexpr uint32_t AWAY_PARK_STOCK_FRESH_MS_PURE = 500u;
static constexpr uint32_t AWAY_PARK_STOCK_LOST_FAULT_MS_PURE = 2000u;
static constexpr uint32_t AWAY_PARK_TX_STALL_MS_PURE = 1500u;
static constexpr uint32_t AWAY_PARK_RESEND_INTERVAL_MS_PURE = 20u;
static constexpr uint32_t AWAY_PARK_DAS_FRESH_MS_PURE = 800u;
static constexpr uint32_t AWAY_PARK_ARM_WINDOW_MS_PURE = 30000u;
static constexpr uint32_t AWAY_PARK_RUN_TIMEOUT_MS_PURE = 120000u;
static constexpr uint32_t AWAY_PARK_ABORT_HOLD_MS_PURE = 1000u;
static constexpr uint32_t AWAY_PARK_ENABLE_TIMEOUT_MS_PURE = 120000u;  // 总开关打开后 2 分钟自动关

enum AwayParkPhasePure : uint8_t {
  AWAY_PARK_PHASE_IDLE = 0,
  AWAY_PARK_PHASE_ARMED = 1,
  AWAY_PARK_PHASE_BEGIN = 2,
  AWAY_PARK_PHASE_PARKING = 3,
  AWAY_PARK_PHASE_ABORTING = 4,
  AWAY_PARK_PHASE_DONE = 5,
  AWAY_PARK_PHASE_FAULT = 6,
};

// 0 不可用 / 1 待命 / 2 开始泊车 / 3 泊车中 / 4 已完成 /
// 5 已暂停 / 6 已中止 / 7 已恢复 / 8 泊出完成 / 9 开始自泊 / 15 未知
static inline uint8_t awayParkStatePure(bool dasFresh, bool ready, bool parked,
                                        uint8_t phase, bool aborting) {
  if (!dasFresh) return 15u;
  if (parked || phase == AWAY_PARK_PHASE_DONE) return 4u;
  if (aborting || phase == AWAY_PARK_PHASE_ABORTING) return 6u;
  if (phase == AWAY_PARK_PHASE_BEGIN) return 2u;
  if (phase == AWAY_PARK_PHASE_PARKING) return 3u;
  if (!ready) return 0u;
  return 1u;
}

// UI_chassisControl 0x293: UI_autoParkRequest is bits 28..31 (byte[3] high nibble).
// 2026-12-09: begin writes the reference firmware's start code 12; abort writes 7.
// The car already knows the selected slot, so we no longer force 1..4 into this field.
static inline uint8_t awayParkDirectionFrom293Pure(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 8) return 0;
  return (uint8_t)((data[3] >> 4) & 0x0Fu);
}

// PARK_pscVehSlot (0x24E): byte0 low 2 bits = selected slot type.
// 0 左平行 / 1 左垂直 / 2 右平行 / 3 右垂直；其余值表示没选好。
// SizeX/SizeY 在 byte6/byte7；没车位时常为 254/255，这里做最小合法性检查。
static inline bool awayParkSlotTypeFrom24EPure(const uint8_t *data, uint8_t dlc,
                                               uint8_t *typeOut) {
  if (!data || dlc < 8 || !typeOut) return false;
  const uint8_t type = (uint8_t)(data[0] & 0x03u);
  const uint8_t sizeX = data[6];
  const uint8_t sizeY = data[7];
  if (sizeX == 0u || sizeY == 0u || sizeX >= 0xFEu || sizeY >= 0xFEu) return false;
  *typeOut = type;
  return true;
}

static inline uint8_t awayParkDirectionFromSlotTypePure(uint8_t slotType) {
  return slotType <= 3u ? (uint8_t)(slotType + 1u) : 0u;
}

static inline bool awayParkApply293Pure(uint8_t *data, uint8_t dlc,
                                        uint8_t request,
                                        uint8_t direction = 0u) {
  if (!data || dlc < 8) return false;
  uint8_t field;
  if (request == AWAY_PARK_REQ_BEGIN_PURE) {
    // 原车已经给出 1..4 方向时，保留原车方向；没有方向才用参考固件的开始码 12。
    field = (direction >= 1u && direction <= 4u) ? direction : 12u;
  } else if (request == AWAY_PARK_REQ_ABORT_PURE) {
    field = 7u;
  } else {
    return false;
  }
  data[3] = (uint8_t)((data[3] & 0x0Fu) | (uint8_t)((field & 0x0Fu) << 4));
  const uint8_t counter = (uint8_t)(((data[6] >> 4) + 1u) & 0x0Fu);
  data[6] = (uint8_t)((data[6] & 0x0Fu) | (uint8_t)(counter << 4));
  data[7] = teslaAdditiveChecksumPure(AWAY_PARK_CHASSIS_ID_PURE, data);
  return true;
}

static inline uint8_t awayParkRequestFrom293Pure(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 8) return 0xFFu;
  return awayParkDirectionFrom293Pure(data, dlc);
}

static inline bool awayParkReadyBitPure(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 4) return false;
  return (data[3] & 0x01u) != 0u;  // bit 24 DAS_autoparkReady
}

static inline bool awayParkParkedBitPure(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 4) return false;
  return (data[3] & 0x02u) != 0u;  // bit 25 DAS_autoParked
}

static inline bool awayParkWaitBrakeBitPure(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 4) return false;
  return (data[3] & 0x04u) != 0u;  // bit 26 DAS_autoparkWaitingForBrake
}
