# dashboard_source.html - 离车泊入相关代码片段

源文件：`D:\p4build\away_park_backup_20261211\dashboard_source.html`
命中行数：17　合并片段：12 段

## 行 789-793
```html
      <summary class="cardHead pwr-card-head">
        <div><h2>优化重启 Bug</h2><p class="sub">开机优先补发 10 帧；P 档驻车持续保活，减少车机空闲重启</p></div>
        <span class="pwr-head-right"><span class="pwr-chev" aria-hidden="true"></span><button class="sw on pwr-head-sw" id="eapSw" aria-label="优化重启 Bug"></button></span>
      </summary>
      <div class="pwr-card-body">
```

## 行 1186-1196
```html
    </details>

    <details class="card pwr-card" id="awayParkCard">
      <summary class="cardHead pwr-card-head">
        <div><h2>离车泊入（实验）</h2></div>
        <span class="pwr-head-right"><span class="pwr-chev" aria-hidden="true"></span><button type="button" class="sw pwr-head-sw" id="apSw" role="switch" aria-label="启用离车泊入（实验）" aria-checked="false"></button></span>
      </summary>
      <div class="pwr-card-body">
      <div class="row" style="border-top:0;padding-top:0;display:none"><div class="lbl">自动模拟安全状态<span class="hint">跟随离车泊入总开关，打开 2 分钟后自动关闭</span></div><b id="apSimState">已关闭</b></div>
      <div class="kv"><span>自动关闭倒计时</span><b id="apCountdown">已关闭</b></div>
      <div class="kv"><span>车辆状态</span><b id="apVehicle">—</b></div>
```

## 行 1853-1857
```html
  // 开：先开增强辅助（被封车辆 → TLSSC 恢复），再开补发；关：先停补发，再撤增强辅助。
  function bindEapPair() {
    const a = $('eapRestore'), b = $('eapSw');
    if (!a || !b) return;
    let running = false;
```

## 行 1860-1864
```html
      a.dataset.busy = b.dataset.busy = '1';
      setSw('eapRestore', want, true);
      setSw('eapSw', want, true);
      let half = false;
      try {
```

## 行 1897-1901
```html
      } catch (e) {
        setSw('eapRestore', !want, true);
        setSw('eapSw', !want, true);
        logTx('门控拦截', '增强辅助 + 优化重启', errText(e));
        toast('失败：' + errText(e), true);
```

## 行 2112-2116
```html
  function renderEap(s) {
    if (!s) return;
    setSw('eapSw', !!s.enabled);
    const limit = Number(s.frameLimit) || 40;
    txt('eapPre', (s.banned && s.restore) ? '已开启' : '未开启');
```

## 行 2281-2285
```html
    setSw('hsHornSw', !!(S.lighting && S.lighting.hornFlash));
    setSw('hsFogSw', !!(S.lighting && S.lighting.rearFogStrobe));
    renderAwayPark();
  }

```

## 行 2352-2359
```html
  }

  function renderAwayPark() {
    const ap = S.ap || {};
    setSw('apSw', !!ap.enabled);
    txt('apSimState', ap.simulationActive ? '模拟中' : (ap.phase === 'done' ? '已清除（没人）' : (ap.enabled ? '已打开' : '已关闭')));
    const enableRemain = Number(ap.enableRemainMs || 0);
    if (!ap.enabled) {
```

## 行 2444-2448
```html
        safe('/api/vision-control/stats'),
        safe('/api/lighting/stats'),
        safe('/api/away-park/stats')
      ]);
      if (features) S.features = features;
```

## 行 2573-2578
```html
    }, refreshMoreAll);

    bindToggle('apSw', async (on) => {
      await jpost('/api/away-park/config?enabled=' + (on ? 1 : 0));
      return { kind: '仅配置', frame: '离车泊入（实验）', note: on ? '已授权离车泊入（实验）' : '关闭离车泊入（实验）' };
    }, refreshMoreAll);
```

## 行 2584-2588
```html
      try {
        const armed = S.ap && S.ap.phase === 'armed';
        await jpost(armed ? '/api/away-park/abort' : '/api/away-park/begin');
        toast(armed ? '已退出待命' : '开始请求已下发');
        await refreshMoreAll();
```

## 行 2596-2600
```html
      apAbort.dataset.busy = '1';
      try {
        await jpost('/api/away-park/abort');
        toast('已下发中止');
        await refreshMoreAll();
```


