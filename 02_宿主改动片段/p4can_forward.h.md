# p4can_forward.h - 离车泊入相关代码片段

源文件：`D:\p4build\away_park_backup_20261211\p4can_forward.h`
命中行数：10　合并片段：2 段

## 行 223-235
```cpp
static bool summonRangeUnlockSupported();
struct CanFrame;
static void awayParkStockObserve3c2(uint8_t bus, uint16_t id, uint8_t dlc, const uint8_t *data, uint32_t nowMs);
static bool awayParkSupported();
static bool awayParkEnabledApply(bool enabled);
static bool awayParkBegin();
static bool awayParkAbort();
static void awayParkTick(uint32_t nowMs);
static void awayParkObserve293CanA(const struct CanFrame &src);
static void awayParkObserve293CanB(const twai_message_t &src);
static void awayParkObserveSlot24E(uint8_t bus, uint16_t id,
                                   const uint8_t *data, uint8_t dlc,
                                   uint32_t nowMs);
```

## 行 254-258
```cpp
static void handle390(const uint8_t *data);
static void handle921(const uint8_t *data, uint8_t dlc);
static void awayParkObserveDas399(const uint8_t *data, uint8_t dlc);
static void handle1016(const uint8_t *data, uint8_t dlc);
static bool ulcNoConfirmEnabledSnapshot();
```


