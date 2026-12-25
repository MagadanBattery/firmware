#pragma once
#include <Arduino.h>

namespace Magadan {
static const char dashboardPage[] PROGMEM = R"MB(<!doctype html>
<html lang="ru"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>MagadanBattery · Контроль батареи</title>
<style>
:root{color-scheme:dark;--bg:#0b1115;--card:#131d23;--line:#28363e;--text:#edf5f6;--muted:#a0b2bb;--mint:#66e3b2;--blue:#77beff;--amber:#ffc078;--red:#ff918a}
*{box-sizing:border-box}body{margin:0;color:var(--text);background:var(--bg);font:15px/1.45 system-ui,sans-serif;font-variant-numeric:tabular-nums}
main{width:min(1080px,94%);margin:auto;padding-bottom:24px}header,.row,.between,.brand,.links,.reading,.key{display:flex;align-items:center;gap:12px}
header,.row,.between{justify-content:space-between}header{padding:24px 0}.brand{font-weight:720;font-size:21px;letter-spacing:-.7px}.brand span{color:var(--mint)}
small,.muted,footer{color:var(--muted);font-size:13px}.links{flex-wrap:wrap;font-size:13px;gap:18px}.led:before{content:"";display:inline-block;width:7px;height:7px;background:currentColor;border-radius:50%;margin-right:7px;vertical-align:2px}
.good{color:var(--mint)}.warn{color:var(--amber)}.bad{color:var(--red)}.blue{color:var(--blue)}.hidden,[hidden]{display:none!important}
section,.summary,dialog{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:22px;min-width:0}
.summary{display:grid;grid-template-columns:1.05fr repeat(3,1fr);align-items:center;gap:16px;background:linear-gradient(110deg,#16332f,#132328 38%,var(--card) 75%)}
.metric{padding-left:24px;border-left:1px solid #35494b}.metric strong,.ring strong{font-size:clamp(23px,3vw,34px);letter-spacing:-1px;font-weight:600;white-space:nowrap}.metric small{display:block;margin-bottom:4px}
.ring{display:grid;place-items:center;width:108px;aspect-ratio:1;border-radius:100%;background:conic-gradient(var(--mint) var(--soc,0%),#304646 0)}
.ring div{background:#152c2c;width:96px;height:96px;border-radius:100%;display:grid;align-content:center;justify-items:center}.ring strong{font-size:26px}
.charge{display:grid;justify-items:center}.grid,.bottom{display:grid;gap:16px;margin-top:16px;grid-template-columns:1.3fr 1fr}.side{display:grid;gap:16px;grid-template-rows:auto 1fr;min-width:0}
h2,h3,p{margin:0}h2{font-size:18px;letter-spacing:-.35px;font-weight:620}h3{font-weight:600;font-size:12px;letter-spacing:1.3px;color:var(--muted);text-transform:uppercase;margin:20px 0 12px}
.cells{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}.cell{border:1px solid var(--line);border-radius:12px;padding:11px 6px;text-align:center;background:#10191e}.cell b{display:block;font-size:21px;font-weight:580;margin-top:5px}
.cold{border-color:#44749a;color:#90ceff;background:#152733}.zone,.divider{border-top:1px solid var(--line);padding-top:14px;margin-top:14px}
.zone .row{margin-bottom:6px}.row b,.between b{font-weight:580}.row b:last-child,.reading b{font-size:18px}
.track{height:5px;background:#2c3b43;border-radius:8px;overflow:hidden;margin-top:9px}.track div{height:100%;background:var(--amber);transition:width .25s}
.tag{border-radius:20px;padding:4px 10px;background:#21323a;font-size:13px;font-weight:550}.key{gap:7px}.key i{width:9px;height:9px;display:inline-block;border-radius:50%;background:var(--c)}
.list{display:grid;gap:10px;margin-top:14px}.list .row{gap:12px}.list .row span:last-child{text-align:right;font-weight:530}
button,select{background:#213039;color:var(--text);border:1px solid #384b54;font:inherit;border-radius:10px;padding:10px 14px;cursor:pointer}
button.primary{color:#08261d;background:var(--mint);border-color:transparent;font-weight:650}button.stop{background:#492a29;border-color:#764341;color:#ffbcb6}button:disabled{opacity:.55;cursor:default}
button:enabled:hover{filter:brightness(1.12)}button:focus-visible,select:focus-visible{outline:2px solid var(--blue);outline-offset:3px}
#toggle,#emergencyStop,#systemReset,#manualStart{width:100%;margin-top:10px}#alerts{font-size:14px;line-height:1.5;margin-top:10px}#alerts:empty{margin:0}
dialog{max-width:min(400px,94%);color:var(--text)}dialog p{margin:14px 0 22px}dialog::backdrop{background:#03080bc9}
#coldChargeAlert{padding:12px 15px;border-radius:12px;background:#422826;margin-bottom:10px;font-weight:650}#offline{padding:12px 15px;border-radius:12px;background:#422826;margin-bottom:14px}#chart{display:block;width:100%;height:174px;margin-top:10px;touch-action:pan-y}
.legend{display:flex;gap:8px 18px;flex-wrap:wrap;font-size:13px}#log{max-height:232px;overflow-y:auto;margin-top:12px;padding-right:6px}
.entry{display:grid;grid-template-columns:auto 1fr;gap:13px;padding:9px 0;border-top:1px solid var(--line);font-size:14px}time{color:var(--muted);font:13px/1.6 monospace}
footer{padding:18px 2px 0}select{font-size:13px;padding:7px 9px}#note{min-height:20px;margin-top:8px}
@media(max-width:850px){.grid,.bottom{grid-template-columns:1fr}.side{grid-template-columns:1fr 1fr;grid-template-rows:auto}.summary{gap:8px}.metric{padding-left:15px}.ring{width:88px}.ring div{width:78px;height:78px}.ring strong{font-size:21px}}
@media(max-width:640px){header{flex-wrap:wrap;gap:10px;padding:16px 2px}.links{gap:14px}.summary{grid-template-columns:1.15fr 1fr;gap:16px 8px;padding:16px}.metric:nth-child(3){border:0;padding:0 6px;text-align:center}.side{grid-template-columns:1fr}.grid,.bottom,.side{gap:12px}.grid,.bottom{margin-top:12px}section{padding:16px}.cell b{font-size:18px}.cells{gap:5px}.cell small{font-size:12px}.row,.between{gap:6px}.brand{font-size:20px}.zone small{font-size:12px}h2{font-size:17px}body{font-size:14px}footer{flex-wrap:wrap}}
.mb-tabs{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:7px;margin:6px 0 12px}.mb-tabs button{padding:9px 5px;font-weight:600;min-width:0}.mb-tabs button[aria-selected="true"]{color:var(--mint);border-color:#49876f;background:#17352d}
#chartsPanel,#monitorPanel{padding:14px;min-width:0}.chart-time{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:4px;margin-bottom:8px}.chart-time button,.chart-tools button{font-size:12px;padding:7px 3px;white-space:nowrap;min-width:0}.chart-time button[aria-pressed="true"]{border-color:var(--mint);color:var(--mint);background:#18362e}
.chart-tools{display:flex;gap:4px;align-items:center;margin-bottom:4px}.chart-tools button{padding:6px 11px}.chart-tools small{flex:1;min-width:0;font-size:11px;overflow-wrap:anywhere}
#unifiedChart{width:100%;height:390px;display:block;touch-action:pan-y;background:#10191e;border-radius:8px}
#chartChecks{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:5px;margin-top:8px}
.series-tile{min-width:0;min-height:38px;display:flex;gap:6px;align-items:center;justify-content:flex-start;padding:6px 7px;border-radius:7px;background:#172229;border-color:#34434c;text-align:left;font-size:12px;line-height:1.15;overflow-wrap:anywhere}
.series-tile i{width:9px;height:9px;flex:0 0 9px;background:var(--series);border-radius:2px;opacity:.65}.series-tile[aria-pressed="true"]{border-color:var(--series);background:var(--series-bg);color:var(--series)}.series-tile[aria-pressed="true"] i{opacity:1;box-shadow:0 0 7px var(--series)}
#chartReadout{display:flex;flex-wrap:wrap;gap:3px 9px;font-size:11px;padding:6px 0;overflow-wrap:anywhere}#chartHint{font-size:11px;line-height:1.3;margin-top:7px}
.monitor-grid{display:grid;grid-template-columns:minmax(0,1fr) 44px minmax(0,1fr);gap:8px;align-items:start}.monitor-pane{min-width:0;display:grid;gap:7px}.monitor-heading{display:flex;align-items:center;justify-content:space-between;gap:6px;flex-wrap:wrap}.monitor-heading h2{font-size:16px}.monitor-tools{display:flex;gap:5px;flex-wrap:wrap}.monitor-tools button,.monitor-pane button{font-size:12px;padding:7px 8px}
.monitor-console,.chat-stream{display:block;width:100%;height:350px;min-width:0;overflow:auto;background:#0c1419;color:#9be7bf;border:1px solid var(--line);border-radius:8px;padding:9px;white-space:pre-wrap;overflow-wrap:anywhere;font:11px/1.45 ui-monospace,SFMono-Regular,Consolas,monospace;resize:vertical;margin:0}
.chat-stream{color:var(--text);font:13px/1.45 system-ui,sans-serif;resize:none}.chat-msg{padding:9px;margin:0 0 7px;border-radius:8px;background:#1a2931;white-space:pre-wrap;overflow-wrap:anywhere;user-select:text}.chat-msg[data-role="user"]{background:#17342d;border:1px solid #2d5749}.chat-msg small{display:block;margin-bottom:4px;color:var(--muted)}
.transfer-bar{display:grid;align-content:center;gap:8px;align-self:stretch}.transfer-bar button{padding:9px 2px;font-size:24px;line-height:1;background:#17352d;border-color:#49876f;color:var(--mint)}
.monitor-pane textarea,.monitor-pane input{font:13px system-ui,sans-serif;min-width:0;width:100%;padding:8px;background:#0d171c;color:var(--text);border:1px solid var(--line);border-radius:8px;resize:vertical}.monitor-pane textarea{min-height:60px}.monitor-pane details{font-size:12px;color:var(--muted)}.monitor-pane details[open]{display:grid;gap:6px}.monitor-pane summary{cursor:pointer}.monitor-pane label{display:block;margin-top:5px}.monitor-note{font-size:11px;color:var(--muted);overflow-wrap:anywhere}
@media(max-width:640px){header{padding:10px 0 5px;gap:5px}.links{gap:7px;font-size:11px}.brand{font-size:19px}.mb-tabs{margin-top:5px;margin-bottom:8px}.mb-tabs button{padding:7px 3px;font-size:13px}#chartsPanel,#monitorPanel{padding:9px}#unifiedChart{height:280px}.series-tile{font-size:11px;min-height:34px;padding:4px;gap:5px}#chartChecks{grid-template-columns:repeat(3,minmax(0,1fr));gap:4px}.monitor-grid{grid-template-columns:minmax(0,1fr);gap:8px}.transfer-bar{display:flex;justify-content:center;gap:8px}.transfer-bar button{flex:1;font-size:20px;padding:7px}.monitor-console,.chat-stream{height:230px}}
.monitor-pane textarea.monitor-console{font:11px/1.45 ui-monospace,SFMono-Regular,Consolas,monospace;color:#9be7bf;min-height:180px;height:350px;white-space:pre-wrap;overflow-wrap:anywhere;resize:vertical}
@media(max-width:640px){.monitor-pane textarea.monitor-console{height:230px}.transfer-bar button:first-child::after{content:"  Логи в GPT";font-size:12px;vertical-align:middle}.transfer-bar button:last-child::after{content:"  Команда";font-size:12px;vertical-align:middle}}
/* Compact outdoor-weather chip. Inner battery sensors remain separate. */
.weather-chip{display:flex;align-items:center;gap:7px;padding:5px 9px;border-radius:11px;background:#17242c;text-align:left;white-space:nowrap;line-height:1.1;margin-left:auto}
.weather-chip #weatherIcon{font-size:23px}.weather-chip b{display:block;font-size:17px;font-weight:650}.weather-chip small{font-size:10px;display:block;margin-top:3px;max-width:90px;overflow:hidden;text-overflow:ellipsis}
#weatherPanel{margin:5px 0 12px;padding:14px}#weatherPanel .weather-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:7px 14px;margin:12px 0}
#weatherPanel input{min-width:0;width:100%;padding:8px;background:#213039;color:inherit;border:1px solid #384b54;border-radius:8px;font:inherit}
#weatherHours{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:4px;margin:8px 0}#weatherHours div{background:#10191e;border-radius:8px;padding:6px 2px;text-align:center}#weatherHours b{display:block;font-size:12px}#weatherHours small{font-size:10px}
#weatherMatches{display:grid;gap:5px;margin:6px 0}#weatherMatches button{text-align:left;font-size:12px;padding:7px}
@media(max-width:640px){header .links{width:100%;justify-content:space-between}.weather-chip{padding:4px 7px}.weather-chip #weatherIcon{font-size:19px}.weather-chip b{font-size:15px}.weather-chip small{max-width:72px}}
/* Touch-first controls: no numeric input field or keyboard zoom. */
.manual-control-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:12px 0 6px}
.manual-control{min-width:0;background:#10191e;border:1px solid var(--line);border-radius:14px;padding:8px 6px;text-align:center}
.manual-control-label{display:block;color:var(--muted);font-size:12px;line-height:1.2}
.manual-wheel-wrap{position:relative;width:min(100%,112px);height:114px;margin:7px auto 0}
.manual-wheel-wrap:before{content:"";position:absolute;inset:38px 0 38px;background:#1f363c;border:1px solid #40646b;border-radius:9px;pointer-events:none}
.manual-wheel{position:relative;height:114px;overflow-y:auto;scroll-snap-type:y mandatory;overscroll-behavior:contain;touch-action:pan-y;-webkit-overflow-scrolling:touch;scrollbar-width:none;user-select:none;-webkit-user-select:none;outline-offset:3px}
.manual-wheel::-webkit-scrollbar{display:none}.manual-wheel-spacer,.manual-wheel-item{height:38px;display:grid;place-items:center;flex:none}
.manual-wheel-item{scroll-snap-align:center;font-size:19px;color:#81939c;font-weight:450;line-height:1}
.manual-wheel-item.selected{color:var(--text);font-size:26px;font-weight:700}
.manual-wheel[aria-disabled="true"]{overflow:hidden;opacity:.65}.manual-wheel[aria-disabled="true"] .manual-wheel-item.selected{color:var(--text)}
.manual-knob{position:relative;width:min(100%,140px);aspect-ratio:1;margin:0 auto;touch-action:none;user-select:none;-webkit-user-select:none;outline-offset:3px;border-radius:50%;cursor:grab}
.manual-knob:active{cursor:grabbing}.manual-knob[aria-disabled="true"]{cursor:default;opacity:.6}
.manual-knob svg{width:100%;height:100%;display:block;overflow:visible}.manual-knob-value{position:absolute;inset:0;display:grid;place-content:center;pointer-events:none;line-height:1.1}
.manual-knob-value strong{font-size:25px;letter-spacing:-.7px}.manual-knob-value small{font-size:10px;margin-top:3px}
.manual-control small{font-size:11px}.manual-pwm-label{font-size:12px;margin:3px 0 6px;min-height:18px}
#manualPowerApply{width:100%;margin-top:5px;padding:9px 5px}
#manualStart{position:relative;display:flex;justify-content:center;align-items:center;gap:8px;min-height:52px;overflow:hidden;font-weight:700;touch-action:manipulation;transition:background .2s,border-color .2s}
#manualStart:disabled{opacity:1}#manualStart[data-phase="offline"]:disabled,#manualStart[data-phase="blocked"]:disabled{opacity:.55}
#manualStart[data-phase="sending"],#manualStart[data-phase="waiting"]{background:#3e3423;border-color:#967344;color:#ffe1a3}
#manualStart[data-phase="heating"]{background:#3b201b;border-color:#f16e46;color:#ffe5cf;animation:heatButtonGlow 2.2s ease-in-out infinite}
#manualStart[data-phase="error"]{background:#452a2a;border-color:#87443f;color:#ffd2ce}
#manualStart[data-phase="zero"]{background:#203039;border-color:#40515b;color:#d4e4e9}
.manual-status-light{width:10px;height:10px;flex:none;border-radius:50%;background:#687b85}
#manualStart[data-phase="idle"] .manual-status-light{background:#176d52}
#manualStart[data-phase="waiting"] .manual-status-light,#manualStart[data-phase="sending"] .manual-status-light{background:#f7b755;animation:manualPulse 1.8s ease-in-out infinite}
#manualStart[data-phase="heating"] .manual-status-light{background:#ff754a;box-shadow:0 0 9px #ff683a}
#manualStart[data-phase="error"] .manual-status-light{background:#ff8f85}
.manual-indicators{display:flex;gap:4px;position:absolute;right:9px;bottom:5px}
.manual-indicators i{background:currentColor;opacity:.19;width:5px;height:5px;border-radius:100%}
.manual-indicators i.on{background:#ff9b64;opacity:1;box-shadow:0 0 5px #ff7b37;animation:manualPulse 1.8s ease-in-out infinite}
.manual-indicators i:nth-child(2){animation-delay:.2s}.manual-indicators i:nth-child(3){animation-delay:.4s}
@keyframes heatButtonGlow{0%,100%{box-shadow:inset 0 0 8px #f26c3530,0 0 4px #f26c3520}50%{box-shadow:inset 0 0 25px #f26c3550,0 0 14px #f26c3540}}
@keyframes manualPulse{0%,100%{opacity:.65}50%{opacity:1}}
@media(prefers-reduced-motion:reduce){#manualStart,.manual-status-light,.manual-indicators i{animation:none!important}}
</style></head>
<body><main>
<header><div class="brand"><svg width="40" height="32" viewBox="0 0 40 32" fill="none" stroke="#66e3b2" stroke-width="2.6" stroke-linejoin="round"><rect x="2" y="4" width="32" height="24" rx="6"/><path d="M37 12v8M6 22l8-12 5 8 4-6 7 10"/></svg><div>Magadan<span>Battery</span></div><small>2.0</small></div>
<button type="button" class="weather-chip" id="weatherToggle" aria-expanded="false" aria-controls="weatherPanel" aria-label="Погода"><span id="weatherIcon">🌡️</span><span><b id="weatherTemp">— °C</b><small id="weatherPlace">Магадан</small></span></button>
<div class="links"><span id="ble" class="led muted">BLE</span><span id="bms" class="led muted">BMS</span><span class="muted" id="sync">Подключение…</span></div></header>
<section id="weatherPanel" hidden aria-label="Погода и анализ охлаждения">
<div class="between"><div><h2>Погода</h2><small id="weatherCityLabel">Магадан, Россия</small></div><button id="weatherRefresh" type="button">Обновить</button></div>
<div class="weather-grid"><div><small>На улице</small><p id="weatherDetails">—</p></div><div><small>Минимум · 6 ч</small><p id="weatherForecast">—</p></div></div>
<div id="weatherHours"></div>
<small id="weatherUpdated">—</small><p class="muted" id="weatherStatus"></p>
<div class="divider"><h2>Риск охлаждения</h2><p id="weatherRisk" class="warn" aria-live="polite">—</p><small>Прогноз и датчики ячеек. Рекомендация, не команда подогрева.</small></div>
<details class="divider"><summary>Изменить город</summary><div class="row"><input id="weatherSearch" type="search" maxlength="100" placeholder="Название города" aria-label="Название города"><button id="weatherFind" type="button">Найти</button></div><small id="weatherSearchStatus"></small><div id="weatherMatches"></div><button id="weatherResetCity" type="button">Магадан</button></details>
<p class="muted"><a href="https://open-meteo.com/" target="_blank" rel="noopener noreferrer" style="color:var(--blue)">Open-Meteo</a> · данные через интернет телефона; город сохраняется в браузере.</p>
</section>
<div id="offline" role="alert" hidden></div><div id="coldChargeAlert" role="alert" hidden></div>
<nav class="mb-tabs" aria-label="Разделы"><button type="button" id="overviewTab" aria-selected="true">Обзор</button><button type="button" id="chartsTab" aria-selected="false">Графики</button><button type="button" id="monitorTab" aria-selected="false">Монитор</button></nav><div id="overviewPanel"><div class="summary">
<div class="charge"><div class="ring" id="ring"><div><strong id="soc">—</strong><small>Заряд</small></div></div></div>
<div class="metric"><small>Напряжение</small><strong id="v">—</strong></div>
<div class="metric"><small>Ток</small><strong id="a">—</strong></div>
<div class="metric"><small>Мощность батареи</small><strong id="w">—</strong></div></div>
<div class="grid">
<section><div class="between"><h2>Температура</h2><span class="tag">°C</span></div>
<h3>Ячейки</h3><div class="cells" id="cells"></div>
<h3>Зоны нагрева</h3><div id="zones"></div>
</section>
<div class="side"><section><div class="between"><h2>Подогрев</h2><span class="tag" id="mode">—</span></div>
<div class="list">
<div class="row"><span class="muted">Внешнее питание</span><span id="source">—</span></div>
<div class="row"><span class="muted">Защита</span><span id="safety">—</span></div>
<div class="row"><span class="muted">Профиль BMS</span><span id="profile">—</span></div>
<div class="row"><span class="muted">Мощность подогрева ≈</span><span id="heaterW">—</span></div>
<div class="row"><span class="muted">До разрешения заряда ≈</span><span id="eta">—</span></div>
</div>
<div id="alerts" aria-live="polite"></div>
<div class="divider"><div class="row"><b>Ручной нагрев</b><strong id="manualTime">—</strong></div>
<div class="manual-control-grid">
  <div class="manual-control"><span class="manual-control-label">Таймер · мин</span><div class="manual-wheel-wrap"><div id="manualMinutes" class="manual-wheel" role="spinbutton" tabindex="0" aria-label="Продолжительность в минутах" aria-valuemin="10" aria-valuemax="60" aria-valuenow="10" aria-valuetext="10 минут"><div class="manual-wheel-spacer" aria-hidden="true"></div></div></div><small>Прокрутите</small></div>
  <div class="manual-control"><span class="manual-control-label">PWM ручного пуска</span><div id="manualKnob" class="manual-knob" role="slider" tabindex="0" aria-label="Заданный PWM ручного нагрева, реальные проценты" aria-valuemin="0" aria-valuemax="25" aria-valuenow="25"><svg viewBox="0 0 150 150" aria-hidden="true"><path d="M36.1 113.9 A55 55 0 1 1 113.9 113.9" fill="none" stroke="#30414b" stroke-width="9" stroke-linecap="round"/><path id="manualLimitArc" d="M36.1 113.9 A55 55 0 1 1 113.9 113.9" pathLength="100" stroke-dasharray="25 100" fill="none" stroke="#674540" stroke-width="9" stroke-linecap="round"/><path id="manualPowerArc" d="M36.1 113.9 A55 55 0 1 1 113.9 113.9" pathLength="100" stroke-dasharray="25 100" fill="none" stroke="#ff574e" stroke-width="4.25" stroke-linecap="round"/><circle id="manualPowerThumb" cx="24.2" cy="54.0" r="4.3" fill="#ffd7cc"/><text x="26" y="130" fill="#a0b2bb" font-size="10">0</text><text x="108" y="130" fill="#a0b2bb" font-size="10">100</text></svg><div class="manual-knob-value"><strong id="manualPowerValue">25%</strong><small>задано PWM</small></div></div><small id="manualPowerTarget">Доступно до 25% PWM</small></div>
</div>
<p class="muted manual-pwm-label" id="manualApplied">Фактический PWM —</p>
<button type="button" class="primary" id="manualPowerApply" hidden disabled>Применить мощность</button>
<button type="button" class="primary" id="manualStart" data-phase="offline" disabled><span class="manual-status-light" aria-hidden="true"></span><span id="manualButtonText">Нет связи</span><span class="manual-indicators" aria-hidden="true"><i id="manualLed0"></i><i id="manualLed1"></i><i id="manualLed2"></i></span></button>
<p id="manualFeedback" aria-live="polite" class="muted"></p>
<p class="muted" style="margin-top:6px">Резерв 60% при разряде. После таймера — стоп.</p></div>
<button type="button" class="stop" id="emergencyStop" disabled>Аварийная остановка</button>
<button type="button" class="primary" id="toggle" disabled>Возобновить автоматику</button>
<button type="button" id="systemReset" disabled>Сброс и перезапуск ESP32</button>
<p class="muted" id="note">От батареи: мороз, резерв 60%. От внешнего питания: прогрев до +10 °C.</p></section>
<section><div class="between"><h2>Климат</h2><span class="muted">Внутри корпуса</span></div>
<div class="list"><div class="row"><span class="muted">Воздух</span><span id="air">—</span></div><div class="row"><span class="muted">Влажность</span><span id="rh">—</span></div>
<div class="row"><span class="muted">Кристалл ESP32</span><span id="chipTemp">—</span></div><div class="row"><span class="muted">Первое измерение кристалла</span><span id="chipFirst">—</span></div><div class="row"><span class="muted">Точка росы</span><span id="dew">—</span></div><div class="row"><span class="muted">Риск конденсации</span><span id="risk">—</span></div>
<div class="row"><span class="muted">Запас до росы / инея</span><span id="margin">—</span></div>
<p class="muted">Риск по температуре ячеек.</p>
</div></section></div></div>
<div class="bottom">
<section><div class="between"><h2>События</h2><small>Запуск · время работы</small></div><div id="log"></div></section></div>
<section><div class="between"><h2>Прошивка</h2><a href="/update" style="color:#66e3b2">Обновление</a></div></section><footer class="between"><span>MagadanBattery 2.0</span><span id="uptime">—</span></footer>
</div><section id="chartsPanel" hidden aria-label="Графики">
<div id="chartPeriods" class="chart-time" aria-label="Период"></div>
<div class="chart-tools"><small id="chartStatus">Ожидание данных</small><button type="button" id="zoomOut" aria-label="Уменьшить масштаб">−</button><button type="button" id="zoomIn" aria-label="Увеличить масштаб">+</button><button type="button" id="liveChart">Сейчас</button></div>
<canvas id="unifiedChart" role="img" aria-label="Интерактивный график измерений"></canvas><div id="chartReadout" hidden></div><div id="chartChecks" aria-label="Параметры графика"></div>
<p class="muted" id="chartHint">Сдвигайте график пальцем; нажмите на точку для просмотра. Электрическая история накапливается в открытом браузере.</p>
</section>
<section id="monitorPanel" hidden aria-label="Монитор">
<div class="monitor-grid">
<div class="monitor-pane">
<div class="monitor-heading"><h2>Монитор ESP32</h2><small id="monitorStatus">Ожидание</small></div>
<div class="monitor-tools"><button type="button" id="monitorPause">Пауза</button><button type="button" id="monitorClear">Очистить экран</button><button type="button" id="monitorCopy">Копировать</button><button type="button" id="monitorSave">TXT</button></div>
<button type="button" id="monitorEvents">Журнал сбоев и поездки</button>
<textarea id="monitorText" class="monitor-console" readonly spellcheck="false" aria-label="Диагностические логи"></textarea>
<label for="commandDraft">Черновик команды PowerShell</label><textarea id="commandDraft" spellcheck="false" placeholder="Команды из GPT появятся здесь."></textarea>
<button type="button" id="commandCopy">Копировать команду для ПК</button><small class="monitor-note" id="commandStatus">Ничего не выполняется автоматически.</small>
</div>
<div class="transfer-bar"><button type="button" id="toChat" title="Передать выбранные логи в GPT" aria-label="Логи в GPT">→</button><button type="button" id="toMonitor" title="Перенести предложенную команду" aria-label="Команда в черновик">←</button></div>
<div class="monitor-pane">
<div class="monitor-heading"><h2>GPT-чат</h2><small id="chatStatus">Не подключён</small></div>
<details id="chatSetup"><summary>Подключение GPT</summary><label>HTTPS-адрес моста<input id="chatEndpoint" type="url" placeholder="https://.../magadan-chat" autocomplete="off"></label><label>Токен моста (не API-ключ)<input id="chatToken" type="password" autocomplete="off"></label><button type="button" id="chatConfigure">Подключить</button></details>
<div id="chatStream" class="chat-stream" aria-live="polite"></div><textarea id="chatInput" spellcheck="false" placeholder="Вопрос или показания для анализа" aria-label="Сообщение GPT"></textarea>
<div class="monitor-tools"><button type="button" id="chatSend" class="primary">Отправить GPT</button><button type="button" id="chatReset">Очистить чат</button><button type="button" id="chatCopy">Копировать сообщение</button></div>
<small class="monitor-note">Логи отправляются только после нажатия «Отправить GPT». Мост требует подключения к интернету.</small>
</div>
</div></section>
</main><dialog id="confirm"><h2>Возобновить автоматику?</h2><p>Контроллер возобновит автоматический подогрев при подтверждённом внешнем напряжении и исправной системе.</p><div class="between"><button id="cancel">Отмена</button><button class="primary" id="yes">Разрешить</button></div></dialog>
<script src="/weather.js"></script>
<script>
'use strict';
const $=id=>document.getElementById(id);
function put(id,value,cls){const node=$(id);node.textContent=value;if(cls!==undefined)node.className=cls}
const fmt=(x,n=1,unit='')=>Number.isFinite(x)?x.toFixed(n).replace('.',',')+unit:'—';
const temp=x=>fmt(x,1,' °C');
// Same conversion for live cards and history (history values are in tenths).
function cellValue(raw,correction,scale=1){
 if(!Number.isFinite(raw)||!Number.isFinite(correction))return null;
 const v=(raw+correction)/scale;
 return Number.isFinite(v)?v:null;
}
function clock(ms){const sec=Math.floor(ms/1000);return [Math.floor(sec/3600),Math.floor(sec/60)%60,sec%60].map(n=>(''+n).padStart(2,'0')).join(':')}
const labels=['Ячейка 1','Ячейка 2','Ячейка 3','Ячейка 4','Левый','Правый','Нижний','Блок ESP32','BMS','Воздух'];
const reasons={FAULT_LATCHED:"Авария сохранена · сброс после устранения",RECOVERY_CONFIRM:"Восстановление данных",FAULT_STORAGE:"Ошибка памяти защит",BOARD_FAULT:'Датчик электроники отсутствовал (архив)',BOARD_OK:'Датчик электроники восстановлен',ZONE_RESTORED:'Зона восстановлена',NONE:'Блокировка снята',DISABLED:'Режим выключен',OTA:'Обновление программы',RESET_LOCK:'Выполняется перезапуск',BMS_OFFLINE:'Нет связи с BMS',BMS_STALE:'Данные BMS устарели',BMS_PROFILE:'Проверьте настройки BMS',CELL_LIMITS:'Проверьте температурные защиты батареи',MOS_LIMITS_UNVERIFIED:'Проверьте пороги защиты ключей BMS',MOS_HOT:'Перегрев ключей BMS',COLD_DISCHARGE:'Ниже −20 °C требуется подтверждённое питание без разряда',MANUAL_TEMPERATURE:'Достигнут предел температуры ручного режима',MANUAL_LOW_VOLTAGE:'Низкое или неподтверждённое напряжение ячеек',CELL_COUNT:'Проверьте состав батареи',BMS_TEMP_INVALID:'Нет достоверных показаний всех датчиков',TEMP_OFFSET_UNVERIFIED:'Поправка температуры не подтверждена',PROBE_ROM_UNVERIFIED:'Датчик не найден',PROBE_STALE:'Нет свежих измерений',PROBE_TEMP_INVALID:'Ошибка датчика',SOURCE_UNKNOWN:'Нет данных о питании',SOURCE_ABSENT:'Ожидание внешнего питания',DISCHARGE_MOS_OFF:'BMS запретила разряд',ENV_STALE:'Нет данных о климате',OVER_TEMPERATURE:'Перегрев ячейки',PWM_FAULT:'Сбой управления матами',BMS_DATA:'Неверные данные BMS',POWER_FAULT:'Напряжение вне безопасного диапазона или нет данных INA',SOC_LIMIT:'Резерв заряда: 60% · ручной нагрев завершён',CONFIRMING:'Проверка питания',NO_ZONES:'Нет доступных матов',MAT_HOT:'Перегрев мата',BOOT:'Контроллер запущен',BLE_ON:'BLE подключён',BLE_OFF:'Связь BLE потеряна',DATA_ON:'Данные BMS получены',DATA_OFF:'Данные BMS недоступны',ARM:'Автоматический режим',DISARM:'Подогрев приостановлен',PRESENT:'Питание подтверждено',ABSENT:'Питание не подтверждено',UNKNOWN:'Питание неизвестно',FAULT:'Ошибка питания',RESERVE:'Переход на батарею',COLD:'Запрос на подогрев',WARM:'Запрос на подогрев снят',START:'Начат нагрев',STOP:'Нагрев остановлен'};
Object.assign(reasons,{INVALID_POWER:'Выберите от 0 до 100%',NO_MANUAL_SESSION:'Таймер уже завершён или остановлен',CELL_VOLTAGE_UNKNOWN:'Ожидание свежих напряжений ячеек',SOC_UNKNOWN:'Ожидание достоверного SOC',INVALID_TIMER:'Выберите от 10 до 60 минут',ALREADY_RUNNING:'Таймер уже идёт',NVS_WRITE_FAILED:'Не удалось сохранить остановку автоматики',OPERATOR_STOP:'Остановлено вручную',SOC_LIMIT:'Резерв заряда 60%',MANUAL_LOW_VOLTAGE:'Низкое напряжение ячейки'});
const message=k=>reasons[k]||'Проверьте систему';
for(let i=0;i<4;i++)$('cells').insertAdjacentHTML('beforeend','<div class="cell"><small>'+labels[i]+'</small><b id="c'+i+'">—</b></div>');
for(let i=0;i<3;i++)$('zones').insertAdjacentHTML('beforeend','<div class="zone"><div class="row"><b>Обогрев '+(i+1)+' <small>· '+labels[4+i].toLowerCase()+'</small></b></div>'+(i===1?'<div class="row muted" style="margin-bottom:7px"><span>Зона BMS · силовые ключи</span><span id="mos">—</span></div>':'')+'<div class="row muted"><span id="z'+i+'">—</span><span id="p'+i+'">—</span></div><div class="track"><div id="bar'+i+'" style="width:0"></div></div></div>');
let state=null,historyData={samples:[],events:[]},weekly={week:0,rev:-1,samples:[]},revision=-1,busy=false,polling=false,manualFeedbackError='';
// Manual controls: local draft choices are independent of device acknowledgement.
const MANUAL_ROW=38;
let manualSelectedMinutes=10,manualPowerSelected=100,manualPowerDirty=false,manualWasActive=false,manualPointer=null,manualPowerError='',commandEpoch=0,powerBusy=false;
function manualClamp(value,min,max){return Number.isFinite(value)?Math.min(max,Math.max(min,Math.round(value))):min}
function manualMinutesFromScroll(top){return 10+manualClamp(top/MANUAL_ROW,0,50)}
function manualDialPercent(dx,dy){
 const deg=Math.atan2(dx,-dy)*180/Math.PI;
 return manualClamp((deg+135)*100/270,0,100);
}
const manualWheel=$('manualMinutes'),manualKnob=$('manualKnob');
const manualRows=[];
for(let n=10;n<=60;n++){
 const row=document.createElement('div');row.className='manual-wheel-item';row.textContent=String(n);row.dataset.minutes=String(n);row.setAttribute('aria-hidden','true');
 manualWheel.append(row);manualRows.push(row);
}
const lastSpacer=document.createElement('div');lastSpacer.className='manual-wheel-spacer';lastSpacer.setAttribute('aria-hidden','true');manualWheel.append(lastSpacer);
function manualIdleLabel(){
 if($('manualStart').dataset.phase==='idle')put('manualButtonText','Пуск · '+manualSelectedMinutes+' мин');
}
function manualReadMinutes(){
 const n=manualMinutesFromScroll(manualWheel.scrollTop);
 if(manualSelectedMinutes!==n||!manualRows[n-10].classList.contains('selected')){
  manualSelectedMinutes=n;manualRows.forEach((row,i)=>row.classList.toggle('selected',i===n-10));
  manualWheel.setAttribute('aria-valuenow',String(n));manualWheel.setAttribute('aria-valuetext',n+' мин');manualIdleLabel();
 }
 return n;
}
function manualSetMinutes(n){
 n=manualClamp(n,10,60);manualWheel.scrollTop=(n-10)*MANUAL_ROW;manualReadMinutes();
}
manualWheel.addEventListener('scroll',manualReadMinutes,{passive:true});
manualWheel.addEventListener('click',e=>{
 if(manualWheel.getAttribute('aria-disabled')==='true')return;
 const row=e.target.closest('.manual-wheel-item');if(row)manualSetMinutes(Number(row.dataset.minutes));
});
manualWheel.addEventListener('keydown',e=>{
 if(manualWheel.getAttribute('aria-disabled')==='true')return;
 const n=manualReadMinutes();
 const next={ArrowDown:n+1,ArrowRight:n+1,ArrowUp:n-1,ArrowLeft:n-1,PageDown:n+5,PageUp:n-5,Home:10,End:60}[e.key];
 if(next!==undefined){e.preventDefault();manualSetMinutes(next)}
});
// The API retains its bounded 0–100 request fraction for compatibility.
 // Every visible dial value and angle is instead an absolute hardware duty.
function manualCap(){return state&&Number.isInteger(state.manualMaxDuty)&&state.manualMaxDuty>0&&state.manualMaxDuty<=64?state.manualMaxDuty:64}
function manualDutyPercent(duty){return duty===255?100:duty*100/256}
function manualSelectedDuty(){return Math.round(manualCap()*manualPowerSelected/100)}
function manualPercentLabel(p){return String(Math.round(p*10)/10)+'%'}
function manualDrawPower(){
 const cap=manualCap(),p=manualDutyPercent(manualSelectedDuty()),max=manualDutyPercent(cap),deg=(-135+270*p/100)*Math.PI/180;
 put('manualPowerValue',manualPercentLabel(p));put('manualPowerTarget','Доступно до '+manualPercentLabel(max)+' PWM');
 manualKnob.setAttribute('aria-valuemax',String(max));manualKnob.setAttribute('aria-valuenow',String(p));manualKnob.setAttribute('aria-valuetext',manualPercentLabel(p)+' фактической шкалы PWM');
 const arc=$('manualPowerArc'),thumb=$('manualPowerThumb');
 $('manualLimitArc').setAttribute('stroke-dasharray',max+' 100');
 arc.setAttribute('stroke-dasharray',p+' 100');arc.setAttribute('stroke-width',String(2+9*p/100));
 arc.setAttribute('stroke','rgb(255,'+Math.round(140-65*p/100)+','+Math.round(125-65*p/100)+')');
 arc.style.visibility=p?'visible':'hidden';
 thumb.setAttribute('cx',String(75+55*Math.sin(deg)));thumb.setAttribute('cy',String(75-55*Math.cos(deg)));
 const apply=$('manualPowerApply'),running=!!(state&&state.manualActive);
 apply.hidden=!running;
 const changed=running&&Number.isInteger(state.manualPower)&&manualPowerSelected!==state.manualPower;
 apply.disabled=busy||powerBusy||!changed||!state.driver||state.otaActive;
 if(running)put('manualPowerApply',powerBusy?'Отправляем…':changed?'Применить '+manualPercentLabel(p):'Мощность задана');
}
function manualSetPower(p,user=false){
 const cap=manualCap();
 const duty=manualClamp(p*256/100,0,cap);
 manualPowerSelected=manualClamp(duty*100/cap,0,100);
 if(user){manualPowerError='';manualPowerDirty=!!(state&&state.manualActive&&manualPowerSelected!==state.manualPower);}
 manualDrawPower();
}
function manualPointerValue(e){
 const r=manualKnob.getBoundingClientRect();
 return manualDialPercent(e.clientX-r.left-r.width/2,e.clientY-r.top-r.height/2);
}
manualKnob.addEventListener('pointerdown',e=>{
 if(manualKnob.getAttribute('aria-disabled')==='true'||(e.pointerType==='mouse'&&e.button!==0))return;
 const r=manualKnob.getBoundingClientRect(),dx=e.clientX-r.left-r.width/2,dy=e.clientY-r.top-r.height/2;
 if(Math.hypot(dx,dy)<r.width*.19)return;
 e.preventDefault();manualPointer=e.pointerId;manualKnob.setPointerCapture(e.pointerId);manualSetPower(manualPointerValue(e),true);
});
manualKnob.addEventListener('pointermove',e=>{if(manualPointer===e.pointerId)manualSetPower(manualPointerValue(e),true)});
for(const type of ['pointerup','pointercancel','lostpointercapture'])manualKnob.addEventListener(type,e=>{if(manualPointer===e.pointerId)manualPointer=null});
manualKnob.addEventListener('keydown',e=>{
 if(manualKnob.getAttribute('aria-disabled')==='true')return;
 const p=manualDutyPercent(manualSelectedDuty()),next={ArrowRight:p+1,ArrowUp:p+1,ArrowLeft:p-1,ArrowDown:p-1,PageUp:p+10,PageDown:p-10,Home:0,End:100}[e.key];
 if(next!==undefined){e.preventDefault();manualSetPower(next,true)}
});
function setManualButton(phase,label,pwm=[]){
 const btn=$('manualStart');btn.dataset.phase=phase;put('manualButtonText',label);
 for(let i=0;i<3;i++)$('manualLed'+i).classList.toggle('on',phase==='heating'&&Number(pwm[i])>0);
}
function lockManualControls(wheelLocked,knobLocked){
 manualWheel.setAttribute('aria-disabled',String(wheelLocked));manualWheel.tabIndex=wheelLocked?-1:0;
 manualKnob.setAttribute('aria-disabled',String(knobLocked));manualKnob.tabIndex=knobLocked?-1:0;
 if(knobLocked)manualPointer=null;
}
function manualOffline(){
 setManualButton('offline','Нет связи');put('manualApplied','Фактический PWM — нет данных');
 $('manualStart').disabled=true;$('manualPowerApply').disabled=true;
 lockManualControls(false,false);
}
function renderManual(s,active){
 const running=!!s.manualActive;
 if(running&&Number.isInteger(s.manualPower)&&(!manualWasActive||(!manualPowerDirty&&manualPointer===null)))manualPowerSelected=manualClamp(s.manualPower,0,100);
 if(!running&&manualWasActive){manualPowerDirty=false;manualPowerError=''}
 manualWasActive=running;
 const disabled=busy||!s.driver||s.otaActive||s.reason==='RESET_LOCK';
 lockManualControls(busy||running,disabled||powerBusy);
 $('manualStart').disabled=disabled||running||powerBusy;
 if(running){
  manualFeedbackError='';
  const zero=s.manualPower===0;
  if(active)setManualButton('heating',zero?'Плавное снижение PWM':'Нагрев активен',s.pwm);
  else if(zero)setManualButton('zero','Таймер · 0% мощности');
  else setManualButton('waiting','Таймер идёт · ожидание');
  let feedback=active?'PWM '+s.pwm.map(v=>fmt(manualDutyPercent(v),1,'%')).join(' / '):zero?'Мощность задана 0%':s.reason==='NONE'?'Плавный пуск матов…':'Ожидание · '+message(s.reason);
  if(manualPowerError)feedback+=' · '+manualPowerError;
  put('manualFeedback',feedback,manualPowerError?'bad':active?'good':'warn');
 }else{
  const blocked=disabled&&!busy;
  setManualButton(blocked?'blocked':manualFeedbackError?'error':'idle',blocked?'Пуск недоступен':manualFeedbackError?'Пуск не подтверждён · повторить':'Пуск · '+manualReadMinutes()+' мин');
  if(manualFeedbackError)put('manualFeedback',manualFeedbackError,'bad');
  else if(s.manualStopReason&&s.manualStopReason!=='NONE')put('manualFeedback',s.manualStopReason==='TIMEOUT'?'Таймер завершён':message(s.manualStopReason),'muted');
  else put('manualFeedback','','muted');
 }
 put('manualApplied','Фактический PWM '+s.pwm.map(v=>fmt(manualDutyPercent(v),1,'%')).join(' / '));
 manualDrawPower();
}
manualReadMinutes();manualDrawPower();

function render(s){
 if(window.MagadanWeather)window.MagadanWeather.observe(s);
 const t=s.t;
 put('ble',s.ble?'BLE подключён':'Нет BLE','led '+(s.ble?'good':'warn'));
 put('bms',s.fresh?'BMS на связи':'Нет данных BMS','led '+(s.fresh?'good':'warn'));
 put('sync','Обновлено '+new Date().toLocaleTimeString('ru-RU'));
 const chargeWarnings={COLD_CHARGING:'ОПАСНО: по датчикам ячейка ≤ 0 °C, ток заряда положительный. Прекратите заряд штатным способом.',COLD_CHARGE_MOS_ON:'Холодные ячейки: ключ заряда открыт. Проверьте запрет заряда на морозе.',COLD_CHARGE_UNKNOWN:'Холодный запуск: фактическое состояние заряда не подтверждено. Не начинайте заряд до проверки.',CHARGING_TEMP_UNKNOWN:'Ток заряда есть, температура ячеек не подтверждена. Прекратите заряд до проверки.',UNKNOWN:'Температура или состояние заряда не подтверждены.'};
 const chargeWarning=chargeWarnings[s.coldCharge]||'';
 put('coldChargeAlert',chargeWarning);$('coldChargeAlert').hidden=!chargeWarning;
 put('uptime','Время работы '+clock(s.ms));
 put('soc',fmt(s.soc,0,'%'));$('ring').style.setProperty('--soc',(s.soc||0)+'%');
 put('v',fmt(s.v,2,' В'));put('a',fmt(s.a,2,' А'));put('w',fmt(s.w,1,' Вт'));
 // Show one temperature per cell, with the validated-mode correction only.
 const estimated=Number.isFinite(s.correction);
 const cells=t.slice(0,4).map(v=>s.fresh&&Number.isFinite(v)?(estimated?cellValue(v,s.correction):v):null);
 const min=Math.min(...cells.filter(Number.isFinite));
 for(let i=0;i<4;i++){
  put('c'+i,fmt(cells[i]));
  $('c'+i).title=Number.isFinite(cells[i])?(estimated?'Температура с учётом расчётной поправки':'Сырое измерение · поправка не подтверждена'):'Нет достоверного измерения';
  $('c'+i).parentElement.className='cell'+(Number.isFinite(cells[i])&&cells[i]>=40?' bad':cells[i]===min&&min<=10?' cold':'');
 }
 put('heaterW',fmt(s.heaterW,1,' Вт'));
 const etaStatus={LEARNING:'Накопление данных',UNAVAILABLE:'Нет достоверных данных',PAUSED:'Ожидание нагрева',NO_RISE:'Нет устойчивого роста',TOO_LONG:'Более суток',WAIT_BMS:'Ожидание BMS',CHARGING:'Заряд идёт',CHARGE_ALLOWED:'Заряд разрешён, тока нет'};
 const eta=Number.isFinite(s.etaMin)?(s.etaMin<60?Math.ceil(s.etaMin)+' мин':Math.floor(Math.ceil(s.etaMin)/60)+' ч '+(Math.ceil(s.etaMin)%60)+' мин'):etaStatus[s.etaStatus]||'—';
 put('eta',eta,s.etaStatus==='CHARGING'||s.etaStatus==='CHARGE_ALLOWED'?'good':'muted');
 for(let i=0;i<3;i++){
  const pwm=s.pwm[i]===255?100:s.pwm[i]*100/256, fault=s.zones[i]!=='NONE';
  put('z'+i,fault?message(s.zones[i]):pwm?'Нагрев':(s.enabled||s.manualActive)?'Ожидание':'Выключен',fault?'bad':pwm?'warn':'');
  put('p'+i,'PWM '+fmt(pwm,1,'%'));$('bar'+i).style.width=pwm+'%';
 }
 put('mos',temp(t[8]));
 put('source',({UNKNOWN:'Нет данных',ABSENT:'Не подтверждено',PRESENT:'Подтверждено',CONFIRMING:'Проверяется',FAULT:'Ошибка'})[s.source],s.source==='PRESENT'?'good':s.source==='FAULT'?'bad':'warn');
 const local=s.zones.some(x=>x!=='NONE'), waiting=['NONE','DISABLED','SOURCE_ABSENT','SOURCE_UNKNOWN','CONFIRMING','BMS_OFFLINE','BMS_STALE','BMS_TEMP_INVALID','TEMP_OFFSET_UNVERIFIED','RECOVERY_CONFIRM'].includes(s.reason), blocked=!waiting;
 put('safety',blocked?'Блокировка':s.reason!=='NONE'&&s.reason!=='DISABLED'?'Ожидание':s.profileWarning?'Проверьте BMS':local?'Ограничение зон':'В норме',blocked?'bad':(local||s.profileWarning||s.reason!=='NONE')?'warn':'good');
 put('profile',!s.fresh?'—':s.profile?'Проверен':'Не подтверждён',!s.fresh?'muted':s.profile?'good':'warn');
 const active=s.pwm.some(Boolean);
 const autoLabel=s.heatMode==='FROST'?'Мороз · АКБ':s.heatMode==='CHARGE_PREHEAT'?'Прогрев к заряду':'Ожидание питания';
 put('mode',s.manualActive?(active?'Ручной нагрев':'Ручной · ожидание'):!s.enabled?'Выключен':autoLabel,'tag '+(active?'warn':blocked?'bad':''));
 const alerts=[];
 if(s.bound===false)alerts.push('Устройство батареи не привязано');
 else if(!s.fresh)alerts.push(s.ble?'Связь есть, ожидаем пакет измерений':'Восстанавливаем Bluetooth');
 if(s.tempGrace)alerts.push('Краткий сбой одного датчика · удержание сниженной мощности');
 if(s.coldRecovery)alerts.push('Холодный запуск · восстанавливаем датчики; нагрев ждёт достоверных условий');
 if(s.inaFresh===false)alerts.push('Нет свежих данных INA');
 if(s.fresh&&!estimated)alerts.push('Температура без расчётной поправки');
 if(s.pwmRecoveries)alerts.push('Восстановлений ШИМ: '+s.pwmRecoveries);

 const limit={EVE_LF105_TEMP_LIMITS_EXCEEDED:'Пороги BMS 70/60 °C выходят за рабочий предел ячеек EVE LF105 +55 °C',CELL_OTP_CHARGE_ABOVE_55:'Порог перегрева при заряде выше 55 °C',CELL_OTP_DISCHARGE_ABOVE_55:'Порог перегрева при разряде выше 55 °C'};
 if(!['NONE','DISABLED','BMS_PROFILE','CELL_LIMITS'].includes(s.reason))alerts.push(message(s.reason));
 if((s.profileWarning&&s.profileWarning!==s.reason)||['BMS_PROFILE','CELL_LIMITS'].includes(s.reason))
  alerts.push(limit[s.profileWarning]||(s.profileWarning==='MOS_LIMITS_UNVERIFIED'?message(s.profileWarning):null)||message(s.reason==='CELL_LIMITS'?'CELL_LIMITS':'BMS_PROFILE'));
 if(s.faultLatched&&s.faultReason)alerts.push(message(s.faultReason));
 put('alerts',alerts.join(' · '),blocked?'bad':'warn');
 put('manualTime',s.manualActive?Math.floor(s.manualRemainingSec/60)+':'+String(s.manualRemainingSec%60).padStart(2,'0'):(s.manualStopReason==='TIMEOUT'?'Таймер завершён':s.manualStopReason&&s.manualStopReason!=='NONE'?message(s.manualStopReason):'—'),s.manualActive?'good':'muted');
 renderManual(s,active);
 put('note',s.manualActive?'Авто выключено на время ручного пуска и после таймера.':s.otaActive?'Автоматика временно приостановлена для обновления':s.enabled?'От батареи: пуск ниже 0 °C, до +10 °C, резерв 60%. Внешнее питание: прогрев к заряду до +10 °C.':'Остановка сохраняется после перезапуска. Возобновите вручную.');
 $('emergencyStop').disabled=busy;
 $('toggle').disabled=busy||s.enabled||!s.driver||s.reason==='OTA';
 $('systemReset').disabled=busy||s.reason==='OTA';
 put('chipTemp',temp(s.chipTemp));put('chipFirst',temp(s.chipFirstTemp));
 put('air',temp(t[9]));put('rh',fmt(s.humidity,1,' %'));put('dew',temp(s.dew));
 put('margin',temp(s.margin));
 put('risk',({NORMAL:'Низкий',HIGH:'Высокий',WARNING:'Повышенный',CONDENSATION_POSSIBLE:'Возможен конденсат'})[s.risk]||'Нет данных',s.risk==='NORMAL'?'good':s.risk==='UNKNOWN'?'muted':s.risk==='CONDENSATION_POSSIBLE'?'bad':'warn');
}
function events(){
 const list=$('log');list.replaceChildren();
 for(const [ms,code,z,boot] of historyData.events){
  const row=document.createElement('div'),time=document.createElement('time'),text=document.createElement('span');
  row.className='entry';time.textContent=(boot?'№'+boot+' · ':'')+clock(ms);text.textContent=(z?labels[3+z]+' мат · ':'')+message(code);
  row.append(time,text);list.append(row);
 }
}
function showHistory(data){historyData=data;events();}
const series=[['Ячейка 1','°C','#66e3b2'],['Ячейка 2','°C','#77beff'],['Ячейка 3','°C','#ffc078'],['Ячейка 4','°C','#d5a5ff'],['MOSFET','°C','#ff7777'],['Воздух','°C','#c5d86d'],['Влажность','%','#5bd6df'],['Напряжение АКБ','В','#f0e68c'],['Ток АКБ','А','#ff9bd2'],['Мощность АКБ','Вт','#ffae60'],['Заряд','%','#aabaff'],['INA CH1','В','#79d9a1'],['INA CH2','В','#b8a0ff'],['INA CH3','В','#f0a0a0'],['PWM левый','%','#ff5555'],['PWM правый','%','#55aaff'],['PWM нижний','%','#aaff55'],['Подогрев ≈','Вт','#eeeeee']];
const PREF='mb.chart.v2';
function loadPref(){try{const p=JSON.parse(localStorage.getItem(PREF)||'null');return p&&typeof p==='object'?p:{}}catch{return {}}}
const pref=loadPref(),periods=[[900,'15 мин'],[3600,'1 ч'],[21600,'6 ч'],[86400,'24 ч'],[604800,'7 д']];
const selected=new Set(Array.isArray(pref.ids)?pref.ids.filter(v=>Number.isInteger(v)&&v>=0&&v<series.length):[0,1,2,3]),liveRows=[];
let period=periods.some(p=>p[0]===pref.period)?pref.period:900,zoom=1,pinnedEnd=null,cursorX=null,drag=null,lastLive=0,archiveAnchor=null,plotWidth=1;
const cv=$('unifiedChart');
function storePref(){try{localStorage.setItem(PREF,JSON.stringify({ids:[...selected],period}))}catch{}}
function button(label,fn){const b=document.createElement('button');b.type='button';b.textContent=label;b.onclick=fn;return b}
function syncSeries(){for(const b of $('chartChecks').children)b.setAttribute('aria-pressed',String(selected.has(Number(b.dataset.id))))}
function syncPeriods(){for(const b of $('chartPeriods').children)b.setAttribute('aria-pressed',String(Number(b.dataset.period)===period))}
series.forEach((s,i)=>{const b=button('',()=>{selected.has(i)?selected.delete(i):selected.add(i);syncSeries();storePref();draw()});b.className='series-tile';b.dataset.id=i;b.style.setProperty('--series',s[2]);b.style.setProperty('--series-bg',s[2]+'22');const dot=document.createElement('i');dot.setAttribute('aria-hidden','true');const title=document.createElement('span');title.textContent=s[0];b.title=s[0]+' · '+s[1];b.append(dot,title);$('chartChecks').append(b)});syncSeries();
periods.forEach(([p,label])=>{const b=button(label,()=>{period=p;zoom=1;pinnedEnd=null;cursorX=null;syncPeriods();storePref();draw()});b.dataset.period=p;$('chartPeriods').append(b)});syncPeriods();
function switchTab(name){for(const [n,p] of [['overview','overviewPanel'],['charts','chartsPanel'],['monitor','monitorPanel']]){$(p).hidden=n!==name;$(n+'Tab').setAttribute('aria-selected',String(n===name))}if(name==='charts')draw();if(name==='monitor'&&!polling&&!busy)refresh()}
$('overviewTab').onclick=()=>switchTab('overview');$('chartsTab').onclick=()=>switchTab('charts');$('monitorTab').onclick=()=>switchTab('monitor');
function zoomBy(f){zoom=Math.max(1,Math.min(period/60,zoom*f));cursorX=null;draw()}
$('zoomIn').onclick=()=>zoomBy(1.5);$('zoomOut').onclick=()=>zoomBy(1/1.5);$('liveChart').onclick=()=>{pinnedEnd=null;zoom=1;cursorX=null;draw()};
function sampleTime(s){return s.receivedAt||Date.now()}
function capture(s){const now=sampleTime(s);archiveAnchor={boot:s.boot,ms:s.ms,at:now};if(now-lastLive<9000&&liveRows.length)return;lastLive=now;liveRows.push([now,...s.t.slice(0,4).map(v=>s.fresh?cellValue(v,s.correction):null),s.t[8],s.t[9],s.humidity,s.v,s.a,s.w,s.soc,...s.ina,...s.pwm.map(v=>Number.isFinite(v)?(v===255?100:v*100/256):null),s.heaterW]);while(liveRows.length>8640)liveRows.shift();draw()}
function axisRange(rows,ids,unit){
 let lo=Infinity,hi=-Infinity;
 if(unit==='%')return {lo:0,hi:100,step:25,digits:0,data:rows.some(r=>ids.some(i=>Number.isFinite(r[i+1])))};
 for(const r of rows)for(const i of ids){const v=r[i+1];if(Number.isFinite(v)){lo=Math.min(lo,v);hi=Math.max(hi,v)}}
 const data=Number.isFinite(lo);if(!data){lo=0;hi=unit==='°C'?20:unit==='В'?16:unit==='А'?10:100}
 const minSpan=unit==='В'?.2:unit==='°C'?1:unit==='А'?1:4;
 const pad=Math.max((hi-lo)*.08,(minSpan-hi+lo)/2,0);
 lo-=pad;hi+=pad;const ideal=(hi-lo)/4,mag=Math.pow(10,Math.floor(Math.log10(ideal))),step=[1,2,2.5,5,10].map(v=>v*mag).find(v=>v>=ideal)||mag*10;
 let bottom=Math.floor(lo/step)*step,top=bottom+4*step;if(top<hi-1e-8){top=Math.ceil(hi/step)*step;bottom=top-4*step;if(bottom>lo){bottom=Math.floor(lo/step)*step;top=Math.ceil(hi/step)*step}}
 return {lo:bottom,hi:top,step,digits:Math.min(3,Math.max(0,Math.ceil(-Math.log10(step))+((step/Math.pow(10,Math.floor(Math.log10(step)))===2.5)?1:0))),data}
}
function rowsForChart(start,end){
 const a=archiveAnchor,archive=!a?[]:historyData.samples.filter(r=>r[11]===a.boot&&r[0]<=a.ms).map(r=>[a.at-(a.ms-r[0]),...r.slice(1,5).map(v=>cellValue(v,r[13],10)),...[r[9],r[10]].map(v=>Number.isFinite(v)?v/10:null)]);
 return archive.filter(r=>!liveRows.length||r[0]<liveRows[0][0]).concat(liveRows).filter(r=>r[0]>=start&&r[0]<=end).sort((a,b)=>a[0]-b[0])
}
function draw(){
 if($('chartsPanel').hidden)return;
 const w=cv.clientWidth,h=cv.clientHeight;if(!w||!h)return;const dpr=Math.min(3,devicePixelRatio||1),ctx=cv.getContext('2d');cv.width=Math.round(w*dpr);cv.height=Math.round(h*dpr);ctx.scale(dpr,dpr);ctx.font=(w<480?'10':'12')+'px system-ui';ctx.textBaseline='middle';
 const now=Date.now(),duration=period*1000/zoom,end=pinnedEnd===null?now:Math.min(pinnedEnd,now),start=end-duration,rows=rowsForChart(start,end),ids=[...selected].sort((a,b)=>a-b),units=['°C','В','А','%','Вт'].filter(u=>ids.some(i=>series[i][1]===u));
 const axes=units.map((unit,j)=>{const own=ids.filter(i=>series[i][1]===unit),s=axisRange(rows,own,unit),str=v=>fmt(Math.abs(v)<1e-8?0:v,s.digits);let width=Math.ceil(Math.max(ctx.measureText(unit).width,...[s.lo,s.hi,(s.lo+s.hi)/2].map(v=>ctx.measureText(str(v)).width)))+10;return {unit,own,s,str,width,side:j%2?'right':'left',color:unit==='°C'?'#9db6be':series[own[0]][2]}});
 let lm=5,rm=5;for(const ax of axes){if(ax.side==='left'){ax.edge=lm;lm+=ax.width}else{ax.edge=rm;rm+=ax.width}}
 const left=lm,right=Math.max(lm+20,w-rm),top=22,bottom=h-28;plotWidth=Math.max(1,right-left);const span=plotWidth,x=t=>left+(t-start)/duration*span,y=(v,s)=>bottom-(v-s.lo)/(s.hi-s.lo)*(bottom-top);
 ctx.strokeStyle='#26363f';ctx.lineWidth=1;for(let k=0;k<=4;k++){const yy=top+(bottom-top)*k/4;ctx.beginPath();ctx.moveTo(left,yy);ctx.lineTo(right,yy);ctx.stroke()}
 for(const ax of axes){
  const at=ax.side==='left'?ax.edge+ax.width-4:w-ax.edge-ax.width+4;ctx.fillStyle=ax.color;ctx.textAlign=ax.side==='left'?'right':'left';ctx.fillText(ax.unit,at,9);const {s}=ax,n=Math.max(1,Math.round((s.hi-s.lo)/s.step));
  for(let k=0;k<=n;k++){const v=s.lo+k*s.step;ctx.fillText(ax.str(v),at,y(v,s))}
 }
 ctx.fillStyle='#9db6be';const nt=span<160?2:span<320?3:4;for(let k=0;k<=nt;k++){const t=start+duration*k/nt,xx=x(t);ctx.textAlign=k===0?'left':k===nt?'right':'center';const d=new Date(t),opts=duration>=86400000?{day:'2-digit',month:'2-digit'}:{hour:'2-digit',minute:'2-digit'};ctx.fillText(d.toLocaleString('ru-RU',opts),xx,h-12);ctx.strokeStyle='#26363f';ctx.beginPath();ctx.moveTo(xx,top);ctx.lineTo(xx,bottom);ctx.stroke()}
 ctx.save();ctx.beginPath();ctx.rect(left,top,span,bottom-top);ctx.clip();
 for(const ax of axes)for(const i of ax.own){ctx.strokeStyle=ctx.fillStyle=series[i][2];ctx.lineWidth=1.8;ctx.lineJoin='round';ctx.beginPath();let prev=null;for(const r of rows){const v=r[i+1];if(!Number.isFinite(v)){prev=null;continue}const xx=x(r[0]),yy=y(v,ax.s);if(prev!==null&&r[0]-prev<=45000)ctx.lineTo(xx,yy);else{ctx.moveTo(xx,yy);ctx.fillRect(xx-1.5,yy-1.5,3,3)}prev=r[0]}ctx.stroke()}
 let near=null;if(cursorX!==null){for(const r of rows)if(ids.some(i=>Number.isFinite(r[i+1]))&&(!near||Math.abs(x(r[0])-cursorX)<Math.abs(x(near[0])-cursorX)))near=r;if(near){ctx.strokeStyle='#a0b2bb';ctx.beginPath();ctx.moveTo(x(near[0]),top);ctx.lineTo(x(near[0]),bottom);ctx.stroke()}}
 ctx.restore();const has=rows.some(r=>ids.some(i=>Number.isFinite(r[i+1])));if(!has){ctx.fillStyle='#a0b2bb';ctx.textAlign='center';ctx.fillText(ids.length?'Нет измерений за период':'Выберите параметры',(left+right)/2,(top+bottom)/2,Math.max(20,span-8))}
 const last=rows.filter(r=>ids.some(i=>Number.isFinite(r[i+1]))).pop();put('chartStatus',near?new Date(near[0]).toLocaleString('ru-RU'):!last?'Нет данных':(pinnedEnd===null?'Последние · ':'История · ')+new Date(last[0]).toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit',second:'2-digit'}));
 $('chartReadout').replaceChildren();$('chartReadout').hidden=!near;if(near)for(const i of ids){const e=document.createElement('span');e.style.color=series[i][2];e.textContent=series[i][0]+': '+fmt(near[i+1],2,' '+series[i][1]);$('chartReadout').append(e)}
}
function eventX(e){return e.clientX-cv.getBoundingClientRect().left}
cv.onpointerdown=e=>{drag={id:e.pointerId,x:e.clientX,y:e.clientY,last:e.clientX,moved:false};cv.setPointerCapture(e.pointerId)};
cv.onpointermove=e=>{if(!drag||drag.id!==e.pointerId)return;if(Math.abs(e.clientX-drag.x)>7&&Math.abs(e.clientX-drag.x)>Math.abs(e.clientY-drag.y))drag.moved=true;if(drag.moved){const end=pinnedEnd===null?Date.now():pinnedEnd;pinnedEnd=Math.max(Date.now()-7*86400000,Math.min(Date.now(),end-(e.clientX-drag.last)*period*1000/zoom/plotWidth));cursorX=null;draw()}drag.last=e.clientX};
cv.onpointerup=e=>{if(drag&&!drag.moved){cursorX=eventX(e);draw()}drag=null};cv.onpointercancel=()=>{drag=null};cv.addEventListener('wheel',e=>{e.preventDefault();zoomBy(e.deltaY<0?1.25:.8)},{passive:false});window.addEventListener('resize',draw);
let monitorCursor=0,monitorBoot='',monitorBuffer='',monitorPaused=false,monitorBusy=false;
const consoleBox=$('monitorText');
function monitorRender(){if(monitorPaused)return;const start=consoleBox.selectionStart,end=consoleBox.selectionEnd;if(start!==end||consoleBox.value===monitorBuffer)return;consoleBox.value=monitorBuffer;consoleBox.scrollTop=consoleBox.scrollHeight}
consoleBox.addEventListener('blur',monitorRender);
$('monitorPause').onclick=()=>{monitorPaused=!monitorPaused;put('monitorPause',monitorPaused?'Продолжить':'Пауза');if(!monitorPaused)monitorRender()};
$('monitorClear').onclick=()=>{monitorBuffer='';consoleBox.value='';};
$('monitorEvents').onclick=async()=>{if(monitorBusy)return;monitorBusy=true;const c=new AbortController(),t=setTimeout(()=>c.abort(),12000);try{const r=await fetch('/api/diagnostics',{cache:'no-store',signal:c.signal});if(!r.ok)throw Error('HTTP '+r.status);const log=await r.text();monitorPaused=true;put('monitorPause','Продолжить');consoleBox.value=log;consoleBox.scrollTop=consoleBox.scrollHeight;put('monitorStatus','Журнал сбоев','good')}catch{put('monitorStatus','Журнал недоступен','warn')}finally{clearTimeout(t);monitorBusy=false}};

async function monitorRefresh(){
 if($('monitorPanel').hidden||monitorBusy)return;monitorBusy=true;
 const abort=new AbortController(),timeout=setTimeout(()=>abort.abort(),3500);
 try{
  const res=await fetch('/api/monitor?since='+monitorCursor+'&boot='+encodeURIComponent(monitorBoot),{cache:'no-store',signal:abort.signal});
  if(!res.ok)throw Error('HTTP '+res.status);const next=Number(res.headers.get('X-Magadan-Next')),boot=res.headers.get('X-Magadan-Boot'),dropped=res.headers.get('X-Magadan-Dropped')==='1';
  if(!Number.isSafeInteger(next)||next<0||boot===null)throw Error('bad monitor response');
  const data=await res.text();if(monitorBoot!==''&&boot!==monitorBoot)monitorBuffer+='\n--- Контроллер перезапущен ---\n';if(dropped)monitorBuffer+='\n--- Начало журнала перезаписано ---\n';monitorBoot=boot;monitorCursor=next;monitorBuffer=(monitorBuffer+data).slice(-60000);monitorRender();put('monitorStatus',monitorPaused?'Пауза':'Онлайн','good');
 }catch{put('monitorStatus','Нет связи','warn')}finally{clearTimeout(timeout);monitorBusy=false}
}
function selectedLogs(){const a=consoleBox.selectionStart,b=consoleBox.selectionEnd;return (a!==b?consoleBox.value.slice(a,b):consoleBox.value).trim()}
async function copyText(value,field,status){if(!value){put(status,'Нечего копировать');return}try{if(navigator.clipboard&&window.isSecureContext){await navigator.clipboard.writeText(value);put(status,'Скопировано');return}}catch{}const el=field||document.createElement('textarea');const temp=!field;if(temp){el.value=value;el.style.position='fixed';el.style.opacity='0';document.body.appendChild(el)}el.focus();if(temp||el.value===value)el.select();else if(el===consoleBox&&el.selectionStart!==el.selectionEnd){}else el.select();let ok=false;try{ok=document.execCommand('copy')}catch{}if(temp)el.remove();put(status,ok?'Скопировано':'Выделите и скопируйте вручную')}
$('monitorCopy').onclick=()=>copyText(selectedLogs(),consoleBox,'monitorStatus');
$('monitorSave').onclick=()=>{const text=selectedLogs();if(!text)return;const a=document.createElement('a'),url=URL.createObjectURL(new Blob([text],{type:'text/plain;charset=utf-8'}));a.href=url;a.download='MagadanBattery-monitor.txt';document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),2000)};
$('commandCopy').onclick=()=>copyText($('commandDraft').value,$('commandDraft'),'commandStatus');
const chatMessages=[];let chatBusy=false,chatUrl='',chatAuth='';
const chatInput=$('chatInput'),chatStream=$('chatStream');let chatEpoch=0,lastChatSelection='';
document.addEventListener('selectionchange',()=>{const sel=window.getSelection();if(sel&&sel.rangeCount&&chatStream.contains(sel.anchorNode)&&chatStream.contains(sel.focusNode)){lastChatSelection=sel.toString().trim()}});
try{$('chatEndpoint').value=localStorage.getItem('mb.chat.endpoint')||''}catch{}
function chatRender(){lastChatSelection='';chatStream.replaceChildren();if(!chatMessages.length){const p=document.createElement('small');p.textContent='Нажмите →, чтобы подготовить логи для анализа.';chatStream.append(p)}for(const m of chatMessages){const div=document.createElement('div'),label=document.createElement('small'),body=document.createElement('div');div.className='chat-msg';div.dataset.role=m.role;label.textContent=m.role==='user'?'Вы':'GPT';body.textContent=m.content;div.append(label,body);chatStream.append(div)}chatStream.scrollTop=chatStream.scrollHeight}
chatRender();
$('chatConfigure').onclick=()=>{try{const url=new URL($('chatEndpoint').value.trim());const token=$('chatToken').value.trim();if(url.protocol!=='https:'||url.username||url.password||url.hash||url.search||token.length<24)throw Error();chatUrl=url.href;chatAuth=token;try{localStorage.setItem('mb.chat.endpoint',chatUrl)}catch{}$('chatToken').value='';$('chatSetup').open=false;put('chatStatus','Настроен · готов к запросу','good')}catch{put('chatStatus','Нужен HTTPS-адрес и токен моста','warn')}};
$('toChat').onclick=()=>{const logs=selectedLogs().slice(-11000);if(!logs){put('chatStatus','Нет логов для передачи','warn');return}const intro=chatInput.value.trim();chatInput.value=(intro?intro+'\n\n':'Проанализируй диагностику MagadanBattery. Укажи только подтверждённые проблемы, отдели факты от предположений.\n\n')+'--- ЛОГ ESP32 ---\n'+logs;chatInput.focus();put('chatStatus','Логи в черновике','good')};
$('toMonitor').onclick=()=>{let value='';const sel=window.getSelection();if(sel&&sel.rangeCount&&chatStream.contains(sel.anchorNode)&&chatStream.contains(sel.focusNode))value=sel.toString().trim();if(!value)value=lastChatSelection;if(!value){const last=[...chatMessages].reverse().find(m=>m.role==='assistant');const blocks=last?[...last.content.matchAll(/\x60\x60\x60(?:powershell|pwsh|ps1|ps|bash|sh|text)?[ \t]*\r?\n([\s\S]*?)\x60\x60\x60/gi)]:[];value=blocks.length?blocks[0][1].trim():''}if(!value){put('commandStatus','Выделите команду в ответе GPT','warn');return}$('commandDraft').value=value;put('commandStatus','Команда в черновике · проверьте перед запуском','good')};
$('chatCopy').onclick=()=>copyText(chatInput.value,chatInput,'chatStatus');
$('chatReset').onclick=()=>{chatEpoch++;chatMessages.length=0;chatRender();put('chatStatus',chatUrl?'Настроен':'Не подключён')};
$('chatSend').onclick=async()=>{if(chatBusy)return;const value=chatInput.value.trim();if(!value)return;if(!chatUrl||!chatAuth){$('chatSetup').open=true;put('chatStatus','Сначала настройте мост GPT','warn');return}if(value.length>14000){put('chatStatus','Сообщение слишком большое — сократите лог','warn');return}
 chatBusy=true;$('chatSend').disabled=true;put('chatStatus','Запрос к GPT…');const generation=chatEpoch,abort=new AbortController(),timer=setTimeout(()=>abort.abort(),60000);
 try{const prior=chatMessages.slice(-6).map(m=>({role:m.role,content:m.content.slice(0,7000)}));let payload=JSON.stringify({messages:[...prior,{role:'user',content:value}]});while(new TextEncoder().encode(payload).length>92000&&prior.length){prior.shift();payload=JSON.stringify({messages:[...prior,{role:'user',content:value}]})}if(new TextEncoder().encode(payload).length>92000)throw Error('Message too large');const resp=await fetch(chatUrl,{method:'POST',headers:{'Content-Type':'application/json','Authorization':'Bearer '+chatAuth},body:payload,signal:abort.signal});if(!resp.ok)throw Error('HTTP '+resp.status);const out=await resp.json();if(typeof out.reply!=='string'||!out.reply.trim())throw Error('Пустой ответ');if(generation===chatEpoch){chatMessages.push({role:'user',content:value},{role:'assistant',content:out.reply});while(chatMessages.length>20)chatMessages.shift();if(chatInput.value.trim()===value)chatInput.value='';chatRender();put('chatStatus','GPT · ответ получен','good')}}
 catch(e){if(generation===chatEpoch)put('chatStatus','Нет ответа: проверьте интернет, токен и мост','warn')}finally{clearTimeout(timer);chatBusy=false;$('chatSend').disabled=false}
};
async function request(path,options={}){
 const abort=new AbortController(),timeout=setTimeout(()=>abort.abort(),4500);
 try{
  const res=await fetch('/api/'+path,{cache:'no-store',signal:abort.signal,...options});
  if(!res.ok){let detail='HTTP '+res.status;try{const d=await res.json();if(typeof d.error==='string')detail=d.error}catch{}throw Error(detail)}return res.status===204?null:await res.json();
 }finally{clearTimeout(timeout)}
}
function warn(text){$('offline').hidden=false;put('offline',text,'bad')}
async function refresh(){
 if(polling||busy)return;polling=true;const epoch=commandEpoch;
 try{
  const s=await request('state');if(busy||epoch!==commandEpoch)return;
  state=s;state.receivedAt=Date.now();render(s);capture(s);$('offline').hidden=true;
  if(!s.weekClock)try{await request('clock',{method:'POST',headers:{'X-Magadan-Token':s.token},body:new URLSearchParams({epoch:String(Math.floor(Date.now()/1000))})})}catch{}
  if(s.rev!==revision||s.boot!==historyData.boot){
   try{
    const archive=await request('history');
    if(archive.schema!==1||archive.boot!==s.boot||!Array.isArray(archive.events)||!Array.isArray(archive.samples))throw Error();
    showHistory(archive);revision=archive.rev;draw();
   }
   catch{revision=-1;}
  }
  await monitorRefresh();
 }catch(e){
  if(busy||epoch!==commandEpoch)return;
  if(!$("monitorPanel").hidden)put("monitorStatus","Нет связи","warn");
  state=null;revision=-1;disableCommands();manualOffline();$('confirm').close();
  warn('Нет новых данных контроллера ('+(e.message||'ошибка ответа')+'). Проверьте Wi-Fi; старые значения не являются текущими.');
  put('ble','BLE · нет данных','led muted');put('bms','BMS · нет данных','led muted');
 }finally{polling=false}
}
function disableCommands(){for(const id of ['toggle','emergencyStop','systemReset','manualStart','manualPowerApply'])$(id).disabled=true;lockManualControls(true,true);}
async function setEnabled(on){
 if(busy||!state)return;manualFeedbackError='';manualPowerError='';++commandEpoch;busy=true;disableCommands();
 let failed=false;
 try{await request('heat',{method:'POST',headers:{'X-Magadan-Token':state.token},body:new URLSearchParams({enabled:on?'1':'0'})})}
 catch{failed=true}
 finally{busy=false;revision=-1;await refresh();if(failed)warn('Команда не подтверждена. Проверьте состояние подогрева и не полагайтесь на сохранение остановки после перезапуска.')}
}
$('manualStart').onclick=async()=>{
 if(busy||powerBusy||!state||state.manualActive)return;
 const minutes=manualReadMinutes(),power=manualPowerSelected;
 if(!Number.isInteger(minutes)||minutes<10||minutes>60||!Number.isInteger(power)||power<0||power>100)return;
 manualFeedbackError='';manualPowerError='';++commandEpoch;busy=true;disableCommands();setManualButton('sending','Отправляем пуск…');put('manualFeedback','Отправляем запрос…','muted');let failed='';
 try{
  const fresh=await request('state');state=fresh;
  if(fresh.manualActive)throw Error('ALREADY_RUNNING');
  const ack=await request('manual-heat',{method:'POST',headers:{'X-Magadan-Token':fresh.token},body:new URLSearchParams({minutes:String(minutes),power:String(power)})});
  if(!ack||!ack.accepted||ack.power!==power)throw Error('ACK_MISSING');
  state.token=ack.token||fresh.token;state.manualActive=true;state.manualRemainingSec=ack.remainingSec;state.manualPower=ack.power;state.manualRequestedDuty=ack.requestedDuty;
  manualWasActive=true;manualPowerDirty=false;
  put('manualTime',minutes+':00','good');put('manualApplied','Фактический PWM · ожидаем данные');
  setManualButton('waiting','Таймер принят · ожидание');put('manualFeedback','Пуск принят · проверяем фактический PWM','warn');
 }catch(e){failed=e.message}
 finally{busy=false;revision=-1;if(failed){manualFeedbackError='Пуск: '+(reasons[failed]||failed);setManualButton('error','Пуск не подтверждён');put('manualFeedback',manualFeedbackError,'bad')}await refresh();}
};
$('manualPowerApply').onclick=async()=>{
 if(busy||powerBusy||!state||!state.manualActive||manualPowerSelected===state.manualPower)return;
 const power=manualPowerSelected;
 if(!Number.isInteger(power)||power<0||power>100)return;
 manualPowerError='';const epoch=++commandEpoch;powerBusy=true;
 // A power adjustment must not disable the emergency-stop button.
 lockManualControls(true,true);manualDrawPower();put('manualPowerApply','Отправляем…');
 try{
  const fresh=await request('state');
  if(busy||epoch!==commandEpoch)return;
  state=fresh;state.receivedAt=Date.now();
  if(!fresh.manualActive)throw Error('NO_MANUAL_SESSION');
  const ack=await request('manual-power',{method:'POST',headers:{'X-Magadan-Token':fresh.token},body:new URLSearchParams({power:String(power)})});
  if(busy||epoch!==commandEpoch)return;
  if(!ack||!ack.accepted||ack.power!==power)throw Error('ACK_MISSING');
  state.token=ack.token||fresh.token;state.manualPower=ack.power;state.manualRequestedDuty=ack.requestedDuty;manualPowerDirty=false;
  put('manualPowerApply','Мощность принята');
 }catch(e){if(!busy&&epoch===commandEpoch){manualPowerError='Мощность: '+(reasons[e.message]||'нет подтверждения');put('manualFeedback',manualPowerError,'bad')}}
 finally{powerBusy=false;if(!busy&&epoch===commandEpoch){revision=-1;await refresh();}}
};
$('emergencyStop').onclick=()=>setEnabled(false);
$('toggle').onclick=()=>{if(state&&!state.enabled)$('confirm').showModal()};
$('systemReset').onclick=async()=>{
 if(busy||!state||!window.confirm('Перезапустить контроллер? Подогрев будет отключён на время запуска. Ручная остановка сохранится.'))return;
 ++commandEpoch;busy=true;disableCommands();let failed=false;
 try{await request('fault-reset',{method:'POST',headers:{'X-Magadan-Token':state.token}})}
 catch{failed=true}
 finally{
  busy=false;state=null;revision=-1;disableCommands();
  warn(failed?'Перезапуск не подтверждён. Проверьте подключение.':'Контроллер перезапускается. Подключитесь снова к Wi-Fi Magadan Battery.');
 }
};
$('cancel').onclick=()=>$('confirm').close();
$('yes').onclick=()=>{$('confirm').close();setEnabled(true)};
refresh();const pollTimer=setInterval(refresh,2000);
setInterval(()=>{if(!busy&&state&&Number.isFinite(state.receivedAt)&&Date.now()-state.receivedAt>7000)manualOffline()},1000);
</script></body></html>)MB";
}
