#pragma once
#include <Arduino.h>

namespace Magadan {
static const char dashboardPage[] PROGMEM = R"MB(<!doctype html>
<html lang="ru" data-skin="magadan"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>MagadanBattery · Контроль батареи</title>
<link rel="stylesheet" href="/skin.css" id="activeSkin"></head>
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
<div class="manual-instrument">
 <div class="instrument-head"><div class="instrument-brand"><svg viewBox="0 0 40 32" fill="none" stroke="#66e3b2" stroke-width="2.6" stroke-linejoin="round" aria-hidden="true"><rect x="2" y="4" width="32" height="24" rx="6"/><path d="M37 12v8M6 22l8-12 5 8 4-6 7 10"/></svg><b>Magadan<span>Battery</span></b><small>2.0</small></div><span class="instrument-mode">Ручной подогрев</span></div>
 <div class="instrument-body">
  <div id="manualKnob" class="manual-knob" role="slider" tabindex="0" aria-label="Заданный PWM ручного нагрева, реальные проценты" aria-valuemin="0" aria-valuemax="100" aria-valuenow="25"><svg viewBox="0 0 360 360" font-family="system-ui, sans-serif" aria-hidden="true">
<defs>
 <radialGradient id="mbDialFace" cx=".49" cy=".35" r=".75"><stop stop-color="#122b3b"/><stop offset=".7" stop-color="#06121d"/><stop offset="1" stop-color="#02080e"/></radialGradient>
 <linearGradient id="mbMetal" x1="0" y1="0" x2=".8" y2="1"><stop stop-color="#f8ffff"/><stop offset=".15" stop-color="#526371"/><stop offset=".31" stop-color="#a8b8c2"/><stop offset=".49" stop-color="#24323e"/><stop offset=".76" stop-color="#e1e9ee"/><stop offset="1" stop-color="#43525e"/></linearGradient>
 <linearGradient id="mbRed" x1="0" y1="1" x2="1" y2="0"><stop stop-color="#a81922"/><stop offset=".5" stop-color="#ff494d"/><stop offset="1" stop-color="#ff7968"/></linearGradient>
 <filter id="mbBlueGlow" x="-35%" y="-35%" width="170%" height="170%"><feGaussianBlur stdDeviation="3" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
 <filter id="mbRedGlow" x="-35%" y="-35%" width="170%" height="170%"><feGaussianBlur stdDeviation="3" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
</defs>
<circle cx="180" cy="180" r="143" fill="#04111d" stroke="#15446c" stroke-width="4"/>
<circle cx="180" cy="180" r="143" fill="none" stroke="#51c5ff" stroke-width="1.5" filter="url(#mbBlueGlow)"/>
<line x1="263.56" y1="279.59" x2="271.92" y2="289.54" stroke="#cef4ff" stroke-width="2.3"/><text x="281.56" y="304.54" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">+15°</text><line x1="255.94" y1="291.62" x2="260.44" y2="298.23" stroke="#7ab1d1" stroke-width="1.1"/><line x1="244.34" y1="298.68" x2="248.15" y2="305.72" stroke="#7ab1d1" stroke-width="1.1"/><line x1="232.08" y1="304.55" x2="235.17" y2="311.93" stroke="#7ab1d1" stroke-width="1.1"/><line x1="217.84" y1="304.37" x2="221.63" y2="316.81" stroke="#cef4ff" stroke-width="2.3"/><text x="225.99" y="334.66" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">+10°</text><line x1="206.11" y1="312.45" x2="207.66" y2="320.30" stroke="#7ab1d1" stroke-width="1.1"/><line x1="192.67" y1="314.40" x2="193.42" y2="322.37" stroke="#7ab1d1" stroke-width="1.1"/><line x1="179.09" y1="315.00" x2="179.04" y2="323.00" stroke="#7ab1d1" stroke-width="1.1"/><line x1="166.06" y1="309.25" x2="164.67" y2="322.18" stroke="#cef4ff" stroke-width="2.3"/><text x="163.06" y="340.59" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">+5°</text><line x1="152.11" y1="312.09" x2="150.46" y2="319.91" stroke="#7ab1d1" stroke-width="1.1"/><line x1="138.97" y1="308.61" x2="136.54" y2="316.24" stroke="#7ab1d1" stroke-width="1.1"/><line x1="126.25" y1="303.84" x2="123.07" y2="311.18" stroke="#7ab1d1" stroke-width="1.1"/><line x1="116.52" y1="293.45" x2="110.17" y2="304.79" stroke="#cef4ff" stroke-width="2.3"/><text x="102.84" y="321.38" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">0°</text><line x1="102.57" y1="290.59" x2="97.98" y2="297.14" stroke="#7ab1d1" stroke-width="1.1"/><line x1="91.84" y1="282.24" x2="86.62" y2="288.30" stroke="#7ab1d1" stroke-width="1.1"/><line x1="82.01" y1="272.86" x2="76.21" y2="278.37" stroke="#7ab1d1" stroke-width="1.1"/><line x1="77.13" y1="259.48" x2="66.84" y2="267.43" stroke="#cef4ff" stroke-width="2.3"/><text x="54.97" y="280.10" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−5°</text><line x1="65.42" y1="251.39" x2="58.63" y2="255.62" stroke="#7ab1d1" stroke-width="1.1"/><line x1="58.82" y1="239.51" x2="51.64" y2="243.03" stroke="#7ab1d1" stroke-width="1.1"/><line x1="53.45" y1="227.02" x2="45.96" y2="229.81" stroke="#7ab1d1" stroke-width="1.1"/><line x1="54.21" y1="212.80" x2="41.63" y2="216.08" stroke="#cef4ff" stroke-width="2.3"/><text x="27.11" y="223.37" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−10°</text><line x1="46.61" y1="200.76" x2="38.70" y2="201.99" stroke="#7ab1d1" stroke-width="1.1"/><line x1="45.19" y1="187.25" x2="37.21" y2="187.68" stroke="#7ab1d1" stroke-width="1.1"/><line x1="45.15" y1="173.66" x2="37.16" y2="173.28" stroke="#7ab1d1" stroke-width="1.1"/><line x1="51.42" y1="160.87" x2="38.56" y2="158.96" stroke="#cef4ff" stroke-width="2.3"/><text x="23.72" y="160.25" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−15°</text><line x1="49.14" y1="146.81" x2="41.39" y2="144.85" stroke="#7ab1d1" stroke-width="1.1"/><line x1="53.14" y1="133.83" x2="45.62" y2="131.09" stroke="#7ab1d1" stroke-width="1.1"/><line x1="58.43" y1="121.31" x2="51.22" y2="117.83" stroke="#7ab1d1" stroke-width="1.1"/><line x1="69.20" y1="112.00" x2="58.12" y2="105.20" stroke="#cef4ff" stroke-width="2.3"/><text x="45.34" y="100.85" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−20°</text><line x1="72.62" y1="98.18" x2="66.26" y2="93.33" stroke="#7ab1d1" stroke-width="1.1"/><line x1="81.39" y1="87.80" x2="75.55" y2="82.33" stroke="#7ab1d1" stroke-width="1.1"/><line x1="91.16" y1="78.35" x2="85.89" y2="72.33" stroke="#7ab1d1" stroke-width="1.1"/><line x1="104.72" y1="74.01" x2="97.19" y2="63.41" stroke="#cef4ff" stroke-width="2.3"/><text x="88.51" y="54.69" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−25°</text><line x1="113.29" y1="62.64" x2="109.33" y2="55.68" stroke="#7ab1d1" stroke-width="1.1"/><line x1="125.42" y1="56.52" x2="122.19" y2="49.21" stroke="#7ab1d1" stroke-width="1.1"/><line x1="138.11" y1="51.66" x2="135.63" y2="44.06" stroke="#7ab1d1" stroke-width="1.1"/><line x1="152.29" y1="52.99" x2="149.52" y2="40.29" stroke="#cef4ff" stroke-width="2.3"/><text x="146.32" y="29.13" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−30°</text><line x1="164.63" y1="45.88" x2="163.72" y2="37.93" stroke="#7ab1d1" stroke-width="1.1"/><line x1="178.19" y1="45.01" x2="178.08" y2="37.01" stroke="#7ab1d1" stroke-width="1.1"/><line x1="191.77" y1="45.51" x2="192.46" y2="37.54" stroke="#7ab1d1" stroke-width="1.1"/><line x1="204.29" y1="52.29" x2="206.72" y2="39.52" stroke="#cef4ff" stroke-width="2.3"/><text x="209.52" y="28.28" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−35°</text><line x1="218.43" y1="50.59" x2="220.71" y2="42.92" stroke="#7ab1d1" stroke-width="1.1"/><line x1="231.24" y1="55.10" x2="234.28" y2="47.70" stroke="#7ab1d1" stroke-width="1.1"/><line x1="243.54" y1="60.89" x2="247.30" y2="53.83" stroke="#7ab1d1" stroke-width="1.1"/><line x1="252.41" y1="72.03" x2="259.65" y2="61.23" stroke="#cef4ff" stroke-width="2.3"/><text x="268.00" y="52.28" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−40°</text><line x1="266.08" y1="76.00" x2="271.18" y2="69.84" stroke="#7ab1d1" stroke-width="1.1"/><line x1="276.10" y1="85.18" x2="281.79" y2="79.56" stroke="#7ab1d1" stroke-width="1.1"/><line x1="285.14" y1="95.32" x2="291.37" y2="90.31" stroke="#7ab1d1" stroke-width="1.1"/><line x1="288.93" y1="109.05" x2="299.83" y2="101.96" stroke="#cef4ff" stroke-width="2.3"/><text x="312.39" y="97.27" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−45°</text><line x1="299.96" y1="118.07" x2="307.06" y2="114.40" stroke="#7ab1d1" stroke-width="1.1"/><line x1="305.57" y1="130.44" x2="313.01" y2="127.50" stroke="#7ab1d1" stroke-width="1.1"/><line x1="309.92" y1="143.31" x2="317.62" y2="141.14" stroke="#7ab1d1" stroke-width="1.1"/><line x1="308.03" y1="157.43" x2="320.83" y2="155.17" stroke="#cef4ff" stroke-width="2.3"/><text x="335.60" y="156.06" fill="#b9e8ff" font-size="12" font-weight="550" text-anchor="middle">−50°</text>
<circle cx="180" cy="180" r="119" fill="#09121b" stroke="#253749" stroke-width="4"/>
<path d="M101.51 258.49 A111 111 0 1 1 258.49 258.49" fill="none" stroke="#3b2226" stroke-width="16" stroke-linecap="round"/>
<path id="manualPowerArc" d="M101.51 258.49 A111 111 0 1 1 258.49 258.49" stroke-dasharray="130.769 523.075" fill="none" stroke="url(#mbRed)" stroke-width="8" stroke-linecap="round" filter="url(#mbRedGlow)"/>
<circle cx="180" cy="180" r="99" fill="url(#mbMetal)" stroke="#b9c9d2" stroke-width="1"/>
<circle cx="180" cy="180" r="95" fill="#253340"/>
<g><path d="M180.00 91.00 L180.00 84.00" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M184.37 91.11 L184.71 84.12" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M188.72 91.43 L189.41 84.46" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M193.06 91.96 L194.09 85.04" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M197.36 92.71 L198.73 85.84" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M201.63 93.67 L203.33 86.88" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M205.84 94.83 L207.87 88.13" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M209.98 96.20 L212.34 89.61" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M214.06 97.77 L216.74 91.31" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M218.05 99.54 L221.05 93.22" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M221.95 101.51 L225.25 95.34" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M225.76 103.66 L229.35 97.66" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M229.45 106.00 L233.33 100.18" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M233.02 108.51 L237.19 102.89" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M236.46 111.20 L240.90 105.79" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M239.77 114.06 L244.47 108.87" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M242.93 117.07 L247.88 112.12" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M245.94 120.23 L251.13 115.53" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M248.80 123.54 L254.21 119.10" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M251.49 126.98 L257.11 122.81" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M254.00 130.55 L259.82 126.67" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M256.34 134.24 L262.34 130.65" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M258.49 138.05 L264.66 134.75" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M260.46 141.95 L266.78 138.95" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M262.23 145.94 L268.69 143.26" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M263.80 150.02 L270.39 147.66" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M265.17 154.16 L271.87 152.13" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M266.33 158.37 L273.12 156.67" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M267.29 162.64 L274.16 161.27" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M268.04 166.94 L274.96 165.91" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M268.57 171.28 L275.54 170.59" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M268.89 175.63 L275.88 175.29" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M269.00 180.00 L276.00 180.00" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M268.89 184.37 L275.88 184.71" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M268.57 188.72 L275.54 189.41" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M268.04 193.06 L274.96 194.09" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M267.29 197.36 L274.16 198.73" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M266.33 201.63 L273.12 203.33" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M265.17 205.84 L271.87 207.87" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M263.80 209.98 L270.39 212.34" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M262.23 214.06 L268.69 216.74" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M260.46 218.05 L266.78 221.05" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M258.49 221.95 L264.66 225.25" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M256.34 225.76 L262.34 229.35" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M254.00 229.45 L259.82 233.33" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M251.49 233.02 L257.11 237.19" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M248.80 236.46 L254.21 240.90" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M245.94 239.77 L251.13 244.47" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M242.93 242.93 L247.88 247.88" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M239.77 245.94 L244.47 251.13" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M236.46 248.80 L240.90 254.21" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M233.02 251.49 L237.19 257.11" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M229.45 254.00 L233.33 259.82" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M225.76 256.34 L229.35 262.34" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M221.95 258.49 L225.25 264.66" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M218.05 260.46 L221.05 266.78" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M214.06 262.23 L216.74 268.69" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M209.98 263.80 L212.34 270.39" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M205.84 265.17 L207.87 271.87" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M201.63 266.33 L203.33 273.12" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M197.36 267.29 L198.73 274.16" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M193.06 268.04 L194.09 274.96" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M188.72 268.57 L189.41 275.54" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M184.37 268.89 L184.71 275.88" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M180.00 269.00 L180.00 276.00" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M175.63 268.89 L175.29 275.88" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M171.28 268.57 L170.59 275.54" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M166.94 268.04 L165.91 274.96" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M162.64 267.29 L161.27 274.16" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M158.37 266.33 L156.67 273.12" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M154.16 265.17 L152.13 271.87" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M150.02 263.80 L147.66 270.39" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M145.94 262.23 L143.26 268.69" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M141.95 260.46 L138.95 266.78" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M138.05 258.49 L134.75 264.66" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M134.24 256.34 L130.65 262.34" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M130.55 254.00 L126.67 259.82" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M126.98 251.49 L122.81 257.11" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M123.54 248.80 L119.10 254.21" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M120.23 245.94 L115.53 251.13" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M117.07 242.93 L112.12 247.88" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M114.06 239.77 L108.87 244.47" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M111.20 236.46 L105.79 240.90" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M108.51 233.02 L102.89 237.19" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M106.00 229.45 L100.18 233.33" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M103.66 225.76 L97.66 229.35" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M101.51 221.95 L95.34 225.25" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M99.54 218.05 L93.22 221.05" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M97.77 214.06 L91.31 216.74" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M96.20 209.98 L89.61 212.34" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M94.83 205.84 L88.13 207.87" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M93.67 201.63 L86.88 203.33" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M92.71 197.36 L85.84 198.73" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M91.96 193.06 L85.04 194.09" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M91.43 188.72 L84.46 189.41" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M91.11 184.37 L84.12 184.71" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M91.00 180.00 L84.00 180.00" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M91.11 175.63 L84.12 175.29" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M91.43 171.28 L84.46 170.59" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M91.96 166.94 L85.04 165.91" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M92.71 162.64 L85.84 161.27" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M93.67 158.37 L86.88 156.67" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M94.83 154.16 L88.13 152.13" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M96.20 150.02 L89.61 147.66" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M97.77 145.94 L91.31 143.26" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M99.54 141.95 L93.22 138.95" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M101.51 138.05 L95.34 134.75" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M103.66 134.24 L97.66 130.65" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M106.00 130.55 L100.18 126.67" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M108.51 126.98 L102.89 122.81" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M111.20 123.54 L105.79 119.10" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M114.06 120.23 L108.87 115.53" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M117.07 117.07 L112.12 112.12" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M120.23 114.06 L115.53 108.87" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M123.54 111.20 L119.10 105.79" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M126.98 108.51 L122.81 102.89" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M130.55 106.00 L126.67 100.18" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M134.24 103.66 L130.65 97.66" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M138.05 101.51 L134.75 95.34" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M141.95 99.54 L138.95 93.22" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M145.94 97.77 L143.26 91.31" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M150.02 96.20 L147.66 89.61" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M154.16 94.83 L152.13 88.13" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M158.37 93.67 L156.67 86.88" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M162.64 92.71 L161.27 85.84" stroke="#e4edf1" stroke-width="1.5" opacity=".8"/><path d="M166.94 91.96 L165.91 85.04" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M171.28 91.43 L170.59 84.46" stroke="#667985" stroke-width="1.5" opacity=".8"/><path d="M175.63 91.11 L175.29 84.12" stroke="#667985" stroke-width="1.5" opacity=".8"/></g>
<circle cx="180" cy="180" r="88" fill="url(#mbDialFace)" stroke="#d7e2e8" stroke-width="1.4"/>
<circle cx="180" cy="180" r="84.5" fill="none" stroke="#64818f" stroke-width=".7"/>
<g id="manualPowerThumb" transform="translate(77.45 137.52) rotate(-67.5)" filter="url(#mbRedGlow)"><rect x="-11" y="-6" width="22" height="12" rx="6" fill="#ff534c" stroke="#fff4e8" stroke-width="2.3"/></g>
<g id="manualTempMarker" visibility="hidden" filter="url(#mbBlueGlow)"><path d="M0 -139 L0 -150" stroke="#e5faff" stroke-width="4" stroke-linecap="round"/></g>
<path d="M166 114h6v-11h7v11h7v-11h7v11h5" fill="none" stroke="#d1efff" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/>
<text x="180" y="129" font-size="12" fill="#c1d9e8" text-anchor="middle">Частота ШИМ</text>
<text id="manualFrequency" x="180" y="149" font-size="19" font-weight="700" fill="#f3faff" text-anchor="middle">— Гц</text>
<path d="M118 160H242M118 211H242" stroke="#5b7687" stroke-width=".8"/>
<text id="manualCellTemp" x="180" y="190" font-size="34" font-weight="750" fill="#79d9ff" text-anchor="middle">— °C</text>
<text x="180" y="204" font-size="10" fill="#b6d5e7" text-anchor="middle">мин. температура ячеек</text>
<text x="180" y="225" font-size="11" fill="#d0e2ec" text-anchor="middle">PWM · задано</text>
<text id="manualPowerValue" x="180" y="255" font-size="31" font-weight="750" fill="#ff514d" text-anchor="middle">25%</text>
<text x="103" y="274" font-size="11" fill="#ffb5a9" text-anchor="middle">0%</text><text x="257" y="274" font-size="11" fill="#ffb5a9" text-anchor="middle">100%</text>
</svg></div>
  <button type="button" class="instrument-weather" id="instrumentWeather" aria-label="Погода, открыть прогноз" aria-controls="weatherPanel"><span class="iw-title">Погода</span><span class="iw-place" id="instrumentWeatherPlace">Магадан</span><span class="iw-current"><span class="iw-icon" id="instrumentWeatherIcon">🌡️</span><strong class="iw-temp" id="instrumentWeatherTemp">—</strong></span><span class="iw-detail" id="instrumentWeatherFeels">Ощущается —</span><span id="instrumentWeatherDesc">Нет данных</span><span class="iw-detail" id="instrumentWeatherWind">Ветер —</span><span class="iw-detail" id="instrumentWeatherHumidity">Влажность —</span><span class="iw-detail" id="instrumentWeatherPressure">Давление —</span><span class="iw-stale" id="instrumentWeatherAge"></span></button>
 </div>
 <div class="instrument-stats"><div><small>⚡ Мощность (расч.)</small><b id="instrumentHeaterW">— Вт</b></div><div><small>Диапазон ШИМ</small><b id="manualPowerTarget">0–100%</b></div><div><small>Плавный пуск/регулировка</small><b>Включены</b></div></div>
</div>
<button type="button" class="timer-open" id="timerOpen"><span><small>Таймеры подогрева</small><strong id="timerOpenLabel">10 мин</strong></span><span id="timerScheduleBadge">4 расписания ›</span></button>
<div id="timerWheelSource" hidden><div class="manual-wheel-wrap"><div id="manualMinutes" class="manual-wheel" role="spinbutton" tabindex="0" aria-label="Продолжительность в минутах" aria-valuemin="10" aria-valuemax="60" aria-valuenow="10" aria-valuetext="10 минут"><div class="manual-wheel-spacer" aria-hidden="true"></div></div></div></div>
</div>
<p class="muted manual-pwm-label" id="manualApplied">Фактический PWM —</p>
<button type="button" class="primary" id="manualPowerApply" hidden disabled>Применить мощность</button>
<button type="button" class="primary" id="manualStart" data-phase="offline" disabled><span class="manual-frost" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i><i></i></span><span class="manual-fire" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i><i></i></span><span class="manual-status-light" aria-hidden="true"></span><span class="manual-button-label"><span id="manualButtonText">Нет связи</span><small id="manualButtonSub" hidden></small></span><span class="manual-indicators" aria-hidden="true"><i id="manualLed0"></i><i id="manualLed1"></i><i id="manualLed2"></i></span></button>
<p id="manualFeedback" aria-live="polite" class="muted"></p>
<p class="muted" style="margin-top:6px">Резерв 60% при разряде. После таймера — стоп.</p></div>
<button type="button" class="stop" id="emergencyStop" disabled>Аварийная остановка</button>
<button type="button" class="primary" id="toggle" disabled>Возобновить автоматику</button>
<button type="button" id="systemReset" disabled>Сброс и перезапуск ESP32</button>
<p class="muted" id="note">Авто: внешнее питание от 13,6 В; SOC выше 20%; ENV ниже +15 °C. Действуют защиты ячеек.</p></section>
<section><div class="between"><h2>Климат</h2><span class="muted">Внутри корпуса</span></div>
<div class="list"><div class="row"><span class="muted">Воздух</span><span id="air">—</span></div><div class="row"><span class="muted">Влажность</span><span id="rh">—</span></div>
<div class="row"><span class="muted">Кристалл ESP32</span><span id="chipTemp">—</span></div><div class="row"><span class="muted">Первое измерение кристалла</span><span id="chipFirst">—</span></div><div class="row"><span class="muted">Точка росы</span><span id="dew">—</span></div><div class="row"><span class="muted">Риск конденсации</span><span id="risk">—</span></div>
<div class="row"><span class="muted">Запас до росы / инея</span><span id="margin">—</span></div>
<p class="muted">Риск по температуре ячеек.</p>
</div></section></div></div>
<div class="bottom">
<section><div class="between"><h2>События</h2><small>Запуск · время работы</small></div><div id="log"></div></section></div>
<section><div class="between"><h2>Прошивка</h2><a href="/update" style="color:#66e3b2">Обновление</a></div></section><footer class="between"><span>MagadanBattery 2.0</span><span id="skinSelector" hidden></span><span id="uptime">—</span></footer>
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
const reasons={POWER_SCALE:"Обновите страницу для реальной шкалы PWM",FAULT_LATCHED:"Авария сохранена · сброс после устранения",RECOVERY_CONFIRM:"Восстановление данных",FAULT_STORAGE:"Ошибка памяти защит",BOARD_FAULT:'Датчик электроники отсутствовал (архив)',BOARD_OK:'Датчик электроники восстановлен',ZONE_RESTORED:'Зона восстановлена',NONE:'Нет запрета',DISABLED:'Режим выключен',OTA:'Обновление программы',RESET_LOCK:'Выполняется перезапуск',BMS_OFFLINE:'Нет связи с BMS',BMS_STALE:'Данные BMS устарели',BMS_PROFILE:'Проверьте настройки BMS',CELL_LIMITS:'Проверьте температурные защиты батареи',MOS_LIMITS_UNVERIFIED:'Проверьте пороги защиты ключей BMS',MOS_HOT:'Перегрев ключей BMS',COLD_DISCHARGE:'Ниже −20 °C требуется подтверждённое питание без разряда',MANUAL_TEMPERATURE:'Достигнут предел температуры ручного режима',MANUAL_LOW_VOLTAGE:'Низкое или неподтверждённое напряжение ячеек',CELL_COUNT:'Проверьте состав батареи',BMS_TEMP_INVALID:'Нет достоверных показаний всех датчиков',TEMP_OFFSET_UNVERIFIED:'Поправка температуры не подтверждена',PROBE_ROM_UNVERIFIED:'Датчик не найден',PROBE_STALE:'Нет свежих измерений',PROBE_TEMP_INVALID:'Ошибка датчика',SOURCE_UNKNOWN:'Нет данных о питании',SOURCE_ABSENT:'Ожидание внешнего питания',DISCHARGE_MOS_OFF:'BMS запретила разряд',ENV_STALE:'Нет данных о климате',OVER_TEMPERATURE:'Перегрев ячейки',PWM_FAULT:'Сбой управления матами',BMS_DATA:'Неверные данные BMS',POWER_FAULT:'Напряжение вне безопасного диапазона или нет данных INA',SOC_LIMIT:'Достигнут предел заряда (авто 20%, разряд 60%)',CONFIRMING:'Проверка питания',NO_ZONES:'Нет доступных матов',MAT_HOT:'Перегрев мата',BOOT:'Контроллер запущен',BLE_ON:'BLE подключён',BLE_OFF:'Связь BLE потеряна',DATA_ON:'Данные BMS получены',DATA_OFF:'Данные BMS недоступны',ARM:'Автоматический режим',DISARM:'Подогрев приостановлен',PRESENT:'Питание подтверждено',ABSENT:'Питание не подтверждено',UNKNOWN:'Питание неизвестно',FAULT:'Ошибка питания',RESERVE:'Переход на батарею',COLD:'Запрос на подогрев',WARM:'Запрос на подогрев снят',START:'Начат нагрев',STOP:'Нагрев остановлен'};
Object.assign(reasons,{INVALID_POWER:'Выберите от 0 до 100%',NO_MANUAL_SESSION:'Таймер уже завершён или остановлен',CELL_VOLTAGE_UNKNOWN:'Ожидание свежих напряжений ячеек',SOC_UNKNOWN:'Ожидание достоверного SOC',INVALID_TIMER:'Выберите от 10 до 60 минут',ALREADY_RUNNING:'Таймер уже идёт',NVS_WRITE_FAILED:'Не удалось сохранить остановку автоматики',OPERATOR_STOP:'Остановлено вручную',SOC_LIMIT:'Достигнут предел заряда (авто 20%, разряд 60%)',MANUAL_LOW_VOLTAGE:'Низкое напряжение ячейки'});
const message=k=>reasons[k]||'Проверьте систему';
for(let i=0;i<4;i++)$('cells').insertAdjacentHTML('beforeend','<div class="cell"><small>'+labels[i]+'</small><b id="c'+i+'">—</b></div>');
for(let i=0;i<3;i++)$('zones').insertAdjacentHTML('beforeend','<div class="zone"><div class="row"><b>Обогрев '+(i+1)+' <small>· '+labels[4+i].toLowerCase()+'</small></b></div>'+(i===1?'<div class="row muted" style="margin-bottom:7px"><span>Зона BMS · силовые ключи</span><span id="mos">—</span></div>':'')+'<div class="row muted"><span id="z'+i+'">—</span><span id="p'+i+'">—</span></div><div class="track"><div id="bar'+i+'" style="width:0"></div></div></div>');
let state=null,historyData={samples:[],events:[]},weekly={week:0,rev:-1,samples:[]},revision=-1,busy=false,polling=false,manualFeedbackError='';
// Manual controls: local draft choices are independent of device acknowledgement.
const MANUAL_ROW=38;
let manualSelectedMinutes=10,manualPowerSelected=25,manualPowerDirty=false,manualWasActive=false,manualPointer=null,manualPowerError='',commandEpoch=0,powerBusy=false;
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
 if($('manualStart').dataset.phase==='idle')$('manualStart').setAttribute('aria-label','Включить подогрев на '+manualSelectedMinutes+' мин');
}
function manualReadMinutes(){
 if(manualWheel.offsetHeight===0)return manualSelectedMinutes;
 const n=manualMinutesFromScroll(manualWheel.scrollTop);
 if(manualSelectedMinutes!==n||!manualRows[n-10].classList.contains('selected')){
  manualSelectedMinutes=n;manualRows.forEach((row,i)=>row.classList.toggle('selected',i===n-10));
  manualWheel.setAttribute('aria-valuenow',String(n));manualWheel.setAttribute('aria-valuetext',n+' мин');manualIdleLabel();if(typeof window!=='undefined'&&window.MagadanTimers)window.MagadanTimers.durationChanged(n);
 }
 return n;
}
function manualSetMinutes(n){
 n=manualClamp(n,10,60);manualSelectedMinutes=n;
 manualRows.forEach((row,i)=>row.classList.toggle('selected',i===n-10));
 manualWheel.setAttribute('aria-valuenow',String(n));manualWheel.setAttribute('aria-valuetext',n+' мин');
 if(manualWheel.offsetHeight!==0)manualWheel.scrollTop=(n-10)*MANUAL_ROW;
 manualIdleLabel();if(typeof window!=='undefined'&&window.MagadanTimers)window.MagadanTimers.durationChanged(n);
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
// The manual request and displayed dial share the actual hardware PWM scale.
function manualDutyPercent(duty){return duty===255?100:duty*100/256}
function manualPercentLabel(p){return String(Math.round(p*10)/10)+'%'}
function manualDrawPower(){
 const p=manualPowerSelected,deg=(-135+270*p/100)*Math.PI/180;
 put('manualPowerValue',manualPercentLabel(p));put('manualPowerTarget','0–100%');
 manualKnob.setAttribute('aria-valuemax','100');manualKnob.setAttribute('aria-valuenow',String(p));manualKnob.setAttribute('aria-valuetext',p+'% заданного PWM');
 const arc=$('manualPowerArc'),thumb=$('manualPowerThumb');
 const arcLength=111*1.5*Math.PI;
 arc.setAttribute('stroke-dasharray',(arcLength*p/100).toFixed(3)+' '+arcLength.toFixed(3));arc.setAttribute('stroke-width',String(3+14*p/100));
 arc.setAttribute('stroke','url(#mbRed)');
 arc.style.visibility=p?'visible':'hidden';
 thumb.setAttribute('transform','translate('+(180+111*Math.sin(deg))+' '+(180-111*Math.cos(deg))+') rotate('+(-135+270*p/100)+')');
 const apply=$('manualPowerApply'),running=!!(state&&state.manualActive);
 apply.hidden=!running;
 const changed=running&&Number.isInteger(state.manualPower)&&p!==state.manualPower;
 apply.disabled=busy||powerBusy||!changed||!state.driver||state.otaActive;
 if(running)put('manualPowerApply',powerBusy?'Отправляем…':changed?'Применить '+p+'%':'Мощность задана');
}
function manualSetPower(p,user=false){
 manualPowerSelected=manualClamp(p,0,100);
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
 const radius=Math.hypot(dx,dy)/r.width;
 // The blue temperature scale is read-only. Drag the red/metal ring to set PWM.
 if(radius<.235||radius>.36)return;
 e.preventDefault();manualPointer=e.pointerId;manualKnob.setPointerCapture(e.pointerId);manualSetPower(manualPointerValue(e),true);
});
manualKnob.addEventListener('pointermove',e=>{if(manualPointer===e.pointerId)manualSetPower(manualPointerValue(e),true)});
for(const type of ['pointerup','pointercancel','lostpointercapture'])manualKnob.addEventListener(type,e=>{if(manualPointer===e.pointerId)manualPointer=null});
manualKnob.addEventListener('keydown',e=>{
 if(manualKnob.getAttribute('aria-disabled')==='true')return;
 const p=manualPowerSelected,next={ArrowRight:p+1,ArrowUp:p+1,ArrowLeft:p-1,ArrowDown:p-1,PageUp:p+10,PageDown:p-10,Home:0,End:100}[e.key];
 if(next!==undefined){e.preventDefault();manualSetPower(next,true)}
});
// Decorative temperature effect only. Use all four fresh raw cell readings,
// never outdoor weather, CPU temperature, inferred or last-known values.
function manualButtonTemperature(s){
 if(!s||s.fresh!==true||s.tempsFresh!==true||s.tempGrace||s.tempInvalidMask!==0||!Number.isFinite(s.tempAgeMs)||s.tempAgeMs>2500||!Array.isArray(s.t)||s.t.length<4||['BMS_OFFLINE','BMS_STALE','BMS_TEMP_INVALID'].includes(s.reason))return null;
 const cells=s.t.slice(0,4);return cells.every(v=>Number.isFinite(v)&&v>-55&&v<125&&v!==85)?Math.min(...cells):null;
}
function renderInstrument(s){
 const t=manualButtonTemperature(s),marker=$('manualTempMarker');
 put('manualCellTemp',Number.isFinite(t)?(t<0?'−':t>0?'+':'')+Math.abs(t).toFixed(1).replace('.',',')+'°C':'— °C');
 marker.setAttribute('visibility',Number.isFinite(t)?'visible':'hidden');
 if(Number.isFinite(t))marker.setAttribute('transform','translate(180 180) rotate('+(140+(15-Math.max(-50,Math.min(15,t)))*300/65)+')');
 put('manualFrequency',s&&s.driver?'1 000 Гц':'— Гц');
 put('instrumentHeaterW',s?fmt(s.heaterW,1,' Вт'):'— Вт');
}
function setManualButton(phase,label,pwm=[],temperature=null){
 const btn=$('manualStart'),stop=['heating','waiting','zero','stopping'].includes(phase);
 btn.dataset.phase=phase;btn.dataset.action=stop?'stop':'start';
 const known=phase==='heating'&&Number.isFinite(temperature);
 const warmth=known?Math.min(1,Math.max(0,temperature/10)):0;
 btn.dataset.thermal=known?'known':'unknown';btn.dataset.warm=String(warmth>=1);
 btn.style.setProperty('--warmth',String(warmth));
 put('manualButtonText',stop?'Выключить подогрев':label);
 const sub=$('manualButtonSub');sub.hidden=!stop;
 put('manualButtonSub',stop?label:'');
 btn.setAttribute('aria-label',stop?'Выключить подогрев — '+label:phase==='idle'?'Включить подогрев на '+manualSelectedMinutes+' мин':label);
 for(let i=0;i<3;i++)$('manualLed'+i).classList.toggle('on',phase==='heating'&&Number(pwm[i])>0);
}
function lockManualControls(wheelLocked,knobLocked){
 manualWheel.setAttribute('aria-disabled',String(wheelLocked));manualWheel.tabIndex=wheelLocked?-1:0;
 manualKnob.setAttribute('aria-disabled',String(knobLocked));manualKnob.tabIndex=knobLocked?-1:0;
 if(knobLocked)manualPointer=null;
}
function manualOffline(){
 renderInstrument(null);setManualButton('offline','Нет связи');put('manualApplied','Фактический PWM — нет данных');
 $('manualStart').disabled=true;$('manualPowerApply').disabled=true;
 lockManualControls(false,false);
}
function renderManual(s,active){
 renderInstrument(s);const running=!!s.manualActive;
 if(running&&Number.isInteger(s.manualPower)&&(!manualWasActive||(!manualPowerDirty&&manualPointer===null)))manualPowerSelected=manualClamp(s.manualPower,0,100);
 if(!running&&manualWasActive){manualPowerDirty=false;manualPowerError=''}
 manualWasActive=running;
 const disabled=busy||!s.driver||s.otaActive||s.reason==='RESET_LOCK';
 lockManualControls(busy||running,disabled||powerBusy);
 $('manualStart').disabled=(running||active)?busy:(disabled||powerBusy);
 if(running){
  manualFeedbackError='';
  const zero=s.manualPower===0;
  if(active)setManualButton('heating',zero?'плавное снижение PWM':'нагрев активен',s.pwm,manualButtonTemperature(s));
  else if(zero)setManualButton('zero','таймер · 0% мощности');
  else setManualButton('waiting','таймер идёт · ожидание');
  let feedback=active?'PWM '+s.pwm.map(v=>fmt(manualDutyPercent(v),1,'%')).join(' / '):zero?'Мощность задана 0%':s.reason==='NONE'?'Плавный пуск матов…':'Ожидание · '+message(s.reason);
  if(manualPowerError)feedback+=' · '+manualPowerError;
  put('manualFeedback',feedback,manualPowerError?'bad':active?'good':'warn');
 }else if(active){
  // If AUTO is physically heating, the same control offers STOP, not START.
  setManualButton('heating','нагрев активен',s.pwm,manualButtonTemperature(s));
  put('manualFeedback','','muted');
 }else{
  const blocked=disabled&&!busy;
  setManualButton(blocked?'blocked':manualFeedbackError?'error':'idle',blocked?'Пуск недоступен':manualFeedbackError?'Пуск не подтверждён · повторить':'Включить подогрев');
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
 const autoLabel=s.heatMode==='CHARGE_PREHEAT'?'Автоматический нагрев':'Ожидание питания';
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
 if(window.MagadanTimers)window.MagadanTimers.observe(s);
 put('note',s.manualActive?'Авто выключено на время ручного пуска и после таймера.':s.otaActive?'Автоматика временно приостановлена для обновления':s.enabled?'Авто: от 13,6 В, SOC выше 20%, ENV ниже +15 °C. Без внешнего питания авто выключено; защиты ячеек действуют.':'Остановка сохраняется после перезапуска. Возобновите вручную.');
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
async function setEnabled(on,scope='all'){
 if(busy||!state)return;manualFeedbackError='';manualPowerError='';++commandEpoch;busy=true;disableCommands();
 let failed=false;
 try{await request('heat',{method:'POST',headers:{'X-Magadan-Token':state.token},body:new URLSearchParams({enabled:on?'1':'0',scope})})}
 catch{failed=true}
 finally{busy=false;revision=-1;await refresh();if(failed)warn('Команда не подтверждена. Проверьте состояние подогрева и не полагайтесь на сохранение остановки после перезапуска.')}
}
$('manualStart').onclick=async()=>{
 if(busy||!state)return;
 // STOP must remain available during a power adjustment, including at 0%.
 if(state.manualActive||$('manualStart').dataset.action==='stop'){
  setManualButton('stopping','останавливаем…');
  await setEnabled(false,'session');return;
 }
 if(powerBusy)return;
 const minutes=manualReadMinutes(),power=manualPowerSelected;
 if(!Number.isInteger(minutes)||minutes<10||minutes>60||!Number.isInteger(power)||power<0||power>100)return;
 manualFeedbackError='';manualPowerError='';++commandEpoch;busy=true;disableCommands();setManualButton('sending','Отправляем пуск…');put('manualFeedback','Отправляем запрос…','muted');let failed='';
 try{
  const fresh=await request('state');state=fresh;
  if(fresh.manualActive)throw Error('ALREADY_RUNNING');
  const ack=await request('manual-heat',{method:'POST',headers:{'X-Magadan-Token':fresh.token},body:new URLSearchParams({minutes:String(minutes),power:String(power),scale:"absolute"})});
  if(!ack||!ack.accepted||ack.power!==power)throw Error('ACK_MISSING');
  state.token=ack.token||fresh.token;state.manualActive=true;state.manualRemainingSec=ack.remainingSec;state.manualPower=ack.power;state.manualRequestedDuty=ack.requestedDuty;
  manualWasActive=true;manualPowerDirty=false;
  put('manualTime',minutes+':00','good');put('manualApplied','Фактический PWM · ожидаем данные');
  setManualButton('waiting','таймер принят · ожидание');put('manualFeedback','Пуск принят · проверяем фактический PWM','warn');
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
  const ack=await request('manual-power',{method:'POST',headers:{'X-Magadan-Token':fresh.token},body:new URLSearchParams({power:String(power),scale:"absolute"})});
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
</script><script src="/timers.js"></script><script src="/skins.js"></script></body></html>)MB";
}
