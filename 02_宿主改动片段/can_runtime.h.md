# can_runtime.h - 离车泊入相关代码片段

源文件：`D:\p4build\away_park_backup_20261211\can_runtime.h`
命中行数：15　合并片段：9 段

## 行 381-390
```cpp
    // only hooked A/B, which left the battery card empty when BMS was Party-only.
    bmsObserveFrame(frame.bus,(uint16_t)(frame.can_id&0x7ffUL),frame.data,frame.can_dlc);
    awayParkObserveSlot24E(3u, (uint16_t)(frame.can_id & 0x7ffUL),
                           frame.data, frame.can_dlc, (uint32_t)millis());
    // 第三路只观察 0x3C2，留一份原车模板给离车泊入回帧用。
    if ((frame.can_id & 0xc0000000UL) == 0u && frame.can_dlc == 8u &&
        (uint16_t)(frame.can_id & 0x7ffUL) == 0x3C2u)
      awayParkStockObserve3c2(frame.bus, 0x3C2u, frame.can_dlc,
                              frame.data, (uint32_t)millis());
    // 0x30A 在标准平台 上走 Party；第三路必须也收模板，否则安全带/座椅模拟发不出去。
```

## 行 392-396
```cpp
      const uint16_t simId = (uint16_t)(frame.can_id & 0x7ffUL);
      if (simId == 0x30Au || simId == 0x3A1u)
        awayParkSimulationObserveA(frame, (uint32_t)millis());
    }
    if (!canUsbPassive() && !activeProfileIsYl() &&
```

## 行 589-597
```cpp
      researchCaptureObserveParty(partyId, rxf.can_dlc, rxf.data);
      driverMonitorCaptureObserve(DRIVER_MONITOR_BUS_A, partyId, rxf.can_dlc, rxf.data);
      awayParkObserveSlot24E(1u, partyId, rxf.data, rxf.can_dlc, frameNow);
      if (partyId == 0x30Au || partyId == 0x3A1u) awayParkSimulationObserveA(rxf, frameNow);
      if (partyId == UI_CHASSIS_CONTROL_ID && rxf.can_dlc >= 8) {
        uiAutoLaneChangeObserveAndInjectCanA(rxf);
        awayParkObserve293CanA(rxf);
      }
      if (partyId == 0x7FF && rxf.can_dlc == 8)
```

## 行 602-606
```cpp
        visionControlObserveBody(rxf, countryRxEpoch, prefetchedRxMs[bi]);
      if (partyId == 0x3C2u)
        awayParkStockObserve3c2(rxf.bus, partyId, rxf.can_dlc, rxf.data,
                                prefetchedRxMs[bi]);
      if (activeCanAIsParty()) {
```

## 行 613-617
```cpp
        // Platform A 的 DAS_status 0x399 在 Party A；离车泊入的完成位也从这里取。
        if (partyId == 0x399 && rxf.can_dlc >= 6)
          awayParkObserveDas399(rxf.data, rxf.can_dlc);
        if (activeProfileIsYl() && partyId == VISUAL_DEBUG_ID && rxf.can_dlc >= 8) {
          visualBehaviorType = (uint8_t)readBitsLE(rxf.data, 56, 2);
```

## 行 628-632
```cpp
        // 离车泊入的 ready/parked 完成位必须从这里补一份。
        if (partyId == 0x39B && rxf.can_dlc >= 6)
          awayParkObserveDas399(rxf.data, rxf.can_dlc);
        if (partyId == UI_POWERTRAIN_ID && rxf.can_dlc == 8 && activeProfilePedalMapSupported())
          handlePedalMap334OnCanA(rxf);
```

## 行 743-747
```cpp
        continuousApObserveStock(1, (uint16_t)f.identifier, f.data, f.data_length_code, countryRxEpoch, stockRxMs);
    if (!f.extd && !f.rtr) lightingObserve(p4CanBusB(), f.identifier, f.data_length_code, f.data, countryRxEpoch, stockRxMs);
    if (!f.extd && !f.rtr) awayParkStockObserve3c2(p4CanBusB(), (uint16_t)(f.identifier & 0x7FFu), f.data_length_code, f.data, stockRxMs);
    if (!f.extd && !f.rtr) serviceModeObserve(p4CanBusB(), f.identifier, f.data_length_code, f.data, countryRxEpoch, stockRxMs);
      bool mux1StockClaimed = false;
```

## 行 771-782
```cpp
        researchCaptureObserveVh((uint16_t)f.identifier, f.data_length_code, f.data);
        driverMonitorCaptureObserve(DRIVER_MONITOR_BUS_B, (uint16_t)f.identifier, f.data_length_code, f.data);
        if (f.identifier == 0x3A1u) awayParkSimulationObserveB(f, frameNow);
        switch (f.identifier) {
        case UI_CHASSIS_CONTROL_ID:
          uiAutoLaneChangeObserveAndInjectCanB(f);
          awayParkObserve293CanB(f);
          break;
        case AWAY_PARK_SLOT_VEH_ID_PURE:
          awayParkObserveSlot24E(2u, (uint16_t)f.identifier, f.data,
                                 f.data_length_code, frameNow);
          break;
```

## 行 902-906
```cpp
    refreshSummonState();
    driverWindowLabServiceTick();
    awayParkTick((uint32_t)millis());
    r79TransportTick();
    summonRangeUnlockTxTick((uint32_t)millis());
```


