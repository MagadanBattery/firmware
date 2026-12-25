#pragma once
#include <Arduino.h>

namespace Magadan {
// Default Magadan skin. Future themes are separate CSS assets, not control code.
static const char magadanSkin[] PROGMEM = R"MBSKIN(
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
/* Instrument layout based on the approved MagadanBattery design. */
.manual-control-grid{display:grid;gap:8px;margin:12px 0 6px}
.manual-control{min-width:0;background:#10191e;border:1px solid var(--line);border-radius:14px;padding:8px 6px;text-align:center}
.manual-control-label{display:block;color:var(--muted);font-size:12px;line-height:1.2}
.manual-instrument{min-width:0;container-type:inline-size;border:1px solid #26465a;border-radius:16px;background:radial-gradient(ellipse at 30% 40%,#102b3c 0%,#06131e 55%,#040c15 100%);padding:9px 5px 8px;box-shadow:inset 0 0 18px #09283880}
.instrument-head{display:flex;justify-content:space-between;align-items:center;padding:0 6px;gap:4px;font-size:12px;font-weight:650;color:#d9eef7}
.instrument-brand{display:flex;align-items:center;gap:4px;line-height:1;font-size:clamp(10px,3.55cqw,17px);white-space:nowrap;font-weight:750;letter-spacing:-.3px}.instrument-brand span{color:var(--mint)}.instrument-brand svg{width:clamp(17px,5.8cqw,26px);height:auto;flex:none}.instrument-brand small{color:#a7bac8;font-size:.73em;font-weight:550;letter-spacing:0}
.instrument-mode{font-size:clamp(8px,2.7cqw,12px);color:#ffd47e;border:1px solid #d5aa62;border-radius:20px;padding:4px 5px;line-height:1;white-space:nowrap}
.instrument-body{display:grid;grid-template-columns:minmax(0,73fr) minmax(0,27fr);align-items:start;gap:2px;margin:4px 0 6px}
.manual-knob{position:relative;width:100%;aspect-ratio:1;margin:0 auto;touch-action:none;user-select:none;-webkit-user-select:none;outline-offset:3px;border-radius:50%;cursor:grab}
.manual-knob:active{cursor:grabbing}.manual-knob[aria-disabled="true"]{cursor:default;opacity:.7}
.manual-knob svg{width:100%;height:100%;display:block;overflow:visible}
.instrument-weather{position:relative;display:grid;gap:4px;justify-items:center;min-width:0;width:100%;align-self:start;margin-top:8%;padding:7px 3px 26px;text-align:center;border:1px solid #91dfff;border-radius:11px;color:#e7f7ff;background:linear-gradient(180deg,#0d263b,#041424);box-shadow:0 0 7px #47b9fb99,inset 0 0 8px #2c83b066;overflow:hidden;font-size:clamp(8px,2.55cqw,13px);line-height:1.25}
.instrument-weather>*{position:relative;z-index:1;max-width:100%;overflow-wrap:anywhere}
.instrument-weather .iw-title{font-weight:700;color:#e3f6ff}.instrument-weather .iw-place{color:#a7d6ef;font-size:.86em}
.instrument-weather .iw-current{display:flex;gap:2px;align-items:center;justify-content:center;flex-wrap:wrap}
.instrument-weather .iw-icon{font-size:1.9em;line-height:1.1}.instrument-weather .iw-temp{font-size:1.6em;font-weight:750;white-space:nowrap}
.instrument-weather .iw-detail{font-size:.99em;color:#d6e4ef}.instrument-weather .iw-stale{color:#ffbd76;font-size:.8em}
.instrument-weather:after,.instrument-weather:before{content:"";position:absolute;bottom:0;left:0;right:0;height:27px;pointer-events:none;background:linear-gradient(165deg,#b2edff,#4e9acb 33%,#102d48 65%,#041424);clip-path:polygon(0 100%,0 82%,17% 48%,29% 62%,51% 6%,66% 46%,79% 63%,87% 45%,100% 83%,100% 100%);filter:drop-shadow(0 -2px 3px #a4dfff)}
.instrument-weather:after{height:20px;opacity:.85;background:linear-gradient(140deg,#7fc7ec,#0a2439 64%);clip-path:polygon(0 100%,0 75%,33% 44%,51% 0,68% 63%,85% 43%,100% 85%,100% 100%)}
.instrument-stats{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));border:1px solid #93d8ff;border-radius:10px;box-shadow:0 0 6px #4ccaff66,inset 0 0 10px #2872a844;padding:7px 3px;gap:2px;background:#061725}
.instrument-stats>div{min-width:0;display:grid;justify-items:center;align-content:center;gap:3px;padding:0 2px;text-align:center}
.instrument-stats>div+div{border-left:1px solid #456071}.instrument-stats small{font-size:clamp(8px,2.65cqw,12px);line-height:1.12;color:#d1e4ee}
.instrument-stats b{font-size:clamp(11px,3.8cqw,17px);line-height:1.1;color:#e8f7ff;white-space:nowrap}.instrument-stats>div:first-child b{color:#ffd27b}.instrument-stats>div:last-child b{color:var(--mint)}
@media(max-width:640px){.manual-instrument{margin-inline:-7px;padding-inline:4px}}
@container(max-width:270px){.instrument-body{grid-template-columns:1fr}.instrument-weather{grid-template-columns:repeat(2,minmax(0,1fr));align-items:center;margin-top:0;padding:7px}.instrument-weather .iw-current{grid-column:span 2}.instrument-weather:before,.instrument-weather:after{display:none}.instrument-weather .iw-stale{grid-column:span 2}}
.manual-timer-control{display:flex;align-items:center;justify-content:space-between;gap:8px;padding:6px 12px;text-align:left}
.manual-timer-control .manual-wheel-wrap{margin:0;width:100px;flex:none}
.manual-wheel-wrap{position:relative;width:min(100%,112px);height:114px;margin:7px auto 0}
.manual-wheel-wrap:before{content:"";position:absolute;inset:38px 0 38px;background:#1f363c;border:1px solid #40646b;border-radius:9px;pointer-events:none}
.manual-wheel{position:relative;height:114px;overflow-y:auto;scroll-snap-type:y mandatory;overscroll-behavior:contain;touch-action:pan-y;-webkit-overflow-scrolling:touch;scrollbar-width:none;user-select:none;-webkit-user-select:none;outline-offset:3px}
.manual-wheel::-webkit-scrollbar{display:none}.manual-wheel-spacer,.manual-wheel-item{height:38px;display:grid;place-items:center;flex:none}
.manual-wheel-item{scroll-snap-align:center;font-size:19px;color:#81939c;font-weight:450;line-height:1}
.manual-wheel-item.selected{color:var(--text);font-size:26px;font-weight:700}
.manual-wheel[aria-disabled="true"]{overflow:hidden;opacity:.65}.manual-wheel[aria-disabled="true"] .manual-wheel-item.selected{color:var(--text)}
 .manual-pwm-label{font-size:12px;margin:3px 0 6px;min-height:18px}
#manualPowerApply{width:100%;margin-top:5px;padding:9px 5px}
#manualStart{position:relative;display:flex;justify-content:center;align-items:center;gap:8px;min-height:52px;overflow:hidden;font-weight:700;touch-action:manipulation;transition:background .2s,border-color .2s}
.manual-button-label{display:flex;flex-direction:column;align-items:center;gap:3px;line-height:1.15}
#manualButtonSub[hidden]{display:none}
#manualStart[data-action="stop"],#manualStart[data-phase="idle"]{min-height:64px;color:#f5fbff}
#manualStart[data-action="stop"] #manualButtonText,#manualStart[data-phase="idle"] #manualButtonText{font-size:clamp(19px,5.5vw,25px);font-weight:800;letter-spacing:0}
#manualStart[data-action="stop"] #manualButtonSub{font-size:12px;font-weight:650;color:#ff7064}
#manualStart[data-action="stop"] .manual-status-light{background:#ff6554;box-shadow:0 0 9px #ff5948}
#manualStart:disabled{opacity:1}#manualStart[data-phase="offline"]:disabled,#manualStart[data-phase="blocked"]:disabled{opacity:.55}
#manualStart[data-phase="sending"],#manualStart[data-phase="waiting"]{background:#3e3423;border-color:#967344;color:#ffe1a3}
#manualStart[data-phase="idle"],#manualStart[data-phase="heating"]{color:#f5fbff;border-color:#72c6e9;background:linear-gradient(180deg,#1d4867,#14374e);isolation:isolate}
.manual-frost,.manual-fire{display:none;position:absolute;inset:0;overflow:hidden;border-radius:inherit;pointer-events:none;z-index:0;transition:opacity 1.5s ease}
.manual-frost{background:radial-gradient(ellipse at 3% 15%,#d1f6ffe0,transparent 49%),radial-gradient(ellipse at 100% 90%,#87dcffc0,transparent 54%),linear-gradient(155deg,#3b86ba,#164767 52%,#214d71);opacity:1}
.manual-frost:after{content:"";position:absolute;inset:0;background:linear-gradient(90deg,transparent 0%,#143c5e65 16%,#113449e3 37%,#113449e3 63%,#143c5e65 84%,transparent 100%);pointer-events:none}
.manual-frost i{position:absolute;font-style:normal;color:#d9f9ff;text-shadow:0 0 7px #c5f6ff;opacity:.8;transform:rotate(var(--angle,0deg));font-size:var(--size,23px)}
.manual-frost i:before{content:"❄"}
.manual-frost i:nth-child(1){left:1%;top:-10%;--size:34px;--angle:18deg}
.manual-frost i:nth-child(2){left:8%;bottom:-12%;--size:40px;--angle:-15deg}
.manual-frost i:nth-child(3){left:20%;top:12%;--size:18px;--angle:32deg}
.manual-frost i:nth-child(4){right:2%;top:-12%;--size:38px;--angle:-14deg}
.manual-frost i:nth-child(5){right:9%;bottom:-10%;--size:28px;--angle:28deg}
.manual-frost i:nth-child(6){right:22%;bottom:3%;--size:17px}
#manualStart[data-phase="idle"] .manual-frost,#manualStart[data-phase="heating"][data-thermal="known"] .manual-frost{display:block}
#manualStart[data-phase="heating"][data-thermal="known"] .manual-frost{opacity:calc(1 - var(--warmth,0))}
.manual-fire{opacity:var(--warmth,0);background:radial-gradient(ellipse at 50% 110%,#ffb53d 0%,#b32c0a 45%,transparent 75%),linear-gradient(180deg,#7b160e 0%,#b52e12 55%,#f35516 100%)}
#manualStart[data-phase="heating"][data-thermal="known"] .manual-fire{display:block}
#manualStart[data-phase="heating"][data-thermal="unknown"]{background:#30434d;border-color:#71858f}
#manualStart[data-phase="heating"][data-thermal="known"][data-warm="true"]{border-color:#ff8b38;animation:heatButtonGlow 2.2s ease-in-out infinite}
.manual-fire i{position:absolute;bottom:-38%;height:130%;width:26%;left:var(--x);opacity:.88;transform-origin:50% 100%;border-radius:72% 28% 56% 44% / 80% 75% 25% 20%;background:radial-gradient(ellipse at 45% 88%,#fff5b0 0%,#ffd04b 16%,#ff9b20 35%,#f64a13 58%,#b32111 80%,#8d150b 100%);filter:blur(1.7px);animation:manualFlame var(--speed) ease-in-out var(--delay) infinite alternate}
.manual-fire i:nth-child(1){--x:-8%;--speed:2.1s;--delay:-1.3s}
.manual-fire i:nth-child(2){--x:10%;--speed:2.9s;--delay:-.5s}
.manual-fire i:nth-child(3){--x:29%;--speed:2.4s;--delay:-1.7s}
.manual-fire i:nth-child(4){--x:48%;--speed:3.1s;--delay:-2.2s}
.manual-fire i:nth-child(5){--x:67%;--speed:2.6s;--delay:-.9s}
.manual-fire i:nth-child(6){--x:85%;--speed:2.2s;--delay:-1.9s}
.manual-fire:after{content:"";position:absolute;inset:0;background:linear-gradient(90deg,transparent 0%,#65100670 16%,#54100bd9 35%,#54100bd9 65%,#65100670 84%,transparent 100%);pointer-events:none}
#manualStart .manual-button-label,#manualStart .manual-status-light{position:relative;z-index:1}
#manualStart[data-phase="heating"] .manual-button-label,#manualStart[data-phase="idle"] .manual-button-label{padding:3px 6px;border-radius:12px;background:radial-gradient(ellipse,#152631b0 10%,#15263100 85%);text-shadow:0 1px 5px #102633}
#manualStart[data-phase="heating"][data-warm="true"] .manual-button-label{text-shadow:0 1px 5px #370c06}
#manualStart[data-phase="heating"] #manualButtonSub{color:#ff9384}
#manualStart .manual-indicators{z-index:1}
@keyframes manualFlame{0%{transform:translate(-5%,8%) rotate(-12deg) scale(.8,.82)}50%{transform:translate(4%,-5%) rotate(9deg) scale(1.14,1.05)}100%{transform:translate(-3%,-12%) rotate(-7deg) scale(.92,1.2)}}
#manualStart[data-phase="error"]{background:#452a2a;border-color:#87443f;color:#ffd2ce}
#manualStart[data-phase="zero"]{background:#203039;border-color:#40515b;color:#d4e4e9}
.manual-status-light{width:10px;height:10px;flex:none;border-radius:50%;background:#687b85}
#manualStart[data-phase="idle"] .manual-status-light{background:#a2e8ff;box-shadow:0 0 8px #65c9f3}
#manualStart[data-phase="waiting"] .manual-status-light,#manualStart[data-phase="sending"] .manual-status-light{background:#f7b755;animation:manualPulse 1.8s ease-in-out infinite}
#manualStart[data-phase="heating"] .manual-status-light{background:#ff754a;box-shadow:0 0 9px #ff683a}
#manualStart[data-phase="error"] .manual-status-light{background:#ff8f85}
.manual-indicators{display:flex;gap:4px;position:absolute;right:9px;bottom:5px}
.manual-indicators i{background:currentColor;opacity:.19;width:5px;height:5px;border-radius:100%}
.manual-indicators i.on{background:#ff9b64;opacity:1;box-shadow:0 0 5px #ff7b37;animation:manualPulse 1.8s ease-in-out infinite}
.manual-indicators i:nth-child(2){animation-delay:.2s}.manual-indicators i:nth-child(3){animation-delay:.4s}
@keyframes heatButtonGlow{0%,100%{box-shadow:inset 0 0 8px #f26c3530,0 0 4px #f26c3520}50%{box-shadow:inset 0 0 25px #f26c3550,0 0 14px #f26c3540}}
@keyframes manualPulse{0%,100%{opacity:.65}50%{opacity:1}}
@media(prefers-reduced-motion:reduce){#manualStart,.manual-status-light,.manual-indicators i,.manual-fire i{animation:none!important}.manual-fire,.manual-frost{transition:none!important}}

/* Timers skin — independent of the calendar and controller API. */
.timer-open{width:100%;display:flex;align-items:center;justify-content:space-between;gap:12px;padding:12px;border-color:#427488;background:linear-gradient(135deg,#203f50,#172a34);text-align:left}
.timer-open small{display:block;color:#a8d7e9}.timer-open strong{font-size:20px;color:#edfbff}
.timer-sheet{position:fixed;inset:auto 0 0;margin:0 auto;width:min(100%,560px);max-width:100%;max-height:100vh;max-height:100dvh;height:100vh;height:100dvh;padding:18px 16px max(20px,env(safe-area-inset-bottom));border:1px solid #6394a577;border-radius:26px 26px 0 0;background:linear-gradient(155deg,#173b4cd9,#11242bdc 55%,#0b202ae8);box-shadow:0 -8px 36px #0007;color:#e8faff;backdrop-filter:blur(19px) saturate(130%);-webkit-backdrop-filter:blur(19px) saturate(130%);overflow-y:auto;overscroll-behavior:contain}
.timer-sheet::backdrop{background:#07172255;backdrop-filter:blur(3px);-webkit-backdrop-filter:blur(3px)}
.timer-sheet[open]{animation:timerReveal .23s ease-out}@keyframes timerReveal{from{transform:translateY(25px);opacity:.2}to{transform:translateY(0);opacity:1}}
.timer-sheet-header{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:16px}
.timer-sheet-header h2{flex:1;text-align:center;font-size:23px;font-weight:720}
.timer-sheet-header button{min-width:44px;min-height:44px;border-radius:14px;background:#d4f4ff18;color:#d9f9ff;border:1px solid #b1e6ff55}
.timer-tabs{display:grid;grid-template-columns:1fr 1fr;gap:7px;margin:6px 0 14px}
.timer-tabs button[aria-selected="true"]{background:#b4f1ff22;color:#a8eaff;border-color:#72d4ed}
.timer-card{margin:12px 0;padding:13px;border:1px solid #8fc5d044;border-radius:17px;background:#a9dfff0c}
.timer-row{display:flex;align-items:center;justify-content:space-between;gap:8px;margin:7px 0}
.timer-now-dial{position:relative;width:min(100%,260px);aspect-ratio:1;margin:8px auto;touch-action:none;user-select:none;outline-offset:3px}
.timer-now-dial svg{width:100%;height:100%;display:block}
.timer-clock-pickers{display:grid;grid-template-columns:1fr 1fr;gap:12px;max-width:300px;margin:14px auto}
.timer-clock-picker{height:180px;overflow:auto;scrollbar-width:none;scroll-snap-type:y mandatory;overscroll-behavior:contain;touch-action:pan-y;text-align:center;background:#08182277;border:1px solid #8dc8e23d;border-radius:14px;-webkit-overflow-scrolling:touch}
.timer-clock-picker::-webkit-scrollbar{display:none}.timer-clock-picker div{height:36px;display:grid;place-items:center;scroll-snap-align:center;font-size:23px;color:#7796a7}
.timer-clock-picker div.selected{font-size:30px;font-weight:750;color:#ecfcff;background:#66d7ee26;border-radius:9px}
.timer-days{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:4px;margin:10px 0}
.timer-days button{padding:9px 0;font-size:12px;border-radius:11px;background:#142b36}
.timer-days button[aria-pressed="true"]{background:#84e4e6;color:#102c32;border-color:#a8ecf1}
.timer-slot{display:flex;align-items:center;gap:10px;width:100%;padding:12px;margin:6px 0;border-radius:13px;text-align:left;background:#0d2430aa;border:1px solid #527b9166}
.timer-slot strong{font-size:24px;color:#e8fbff;font-weight:600}.timer-slot span{flex:1}.timer-slot small{display:block}.timer-slot i{font-style:normal;color:#82aabd}.timer-slot[data-enabled="true"] i{color:#7decc0}
.timer-sheet input[type=range]{width:100%;accent-color:#79dfe8}.timer-sheet label{font-size:13px;color:#c5e3eb}
.timer-actions{display:grid;grid-template-columns:1fr;gap:8px;margin:12px 0}
.timer-actions button{width:100%;font-weight:650}.timer-sheet .muted{color:#b1c9d3}
@media(prefers-reduced-motion:reduce){.timer-sheet[open]{animation:none}}
)MBSKIN";
// Registry is intentionally one theme for now. Add CSS routes and entries
// here for future skins; never attach heater operations to a skin.
static const char skinCatalog[] PROGMEM = R"MBJSON({"default":"magadan","skins":[{"id":"magadan","name":"Magadan","css":"/skin.css"}]})MBJSON";
static const char skinScript[] PROGMEM = R"MBSCRIPT(
(function(){
'use strict';
let link=document.getElementById('activeSkin');
if(!link)return;
let catalog=[],active='magadan',generation=0;
function find(id){return catalog.find(x=>x.id===id)}
function saved(){try{return localStorage.getItem('mb.skin.v1')}catch{return null}}
function store(id){try{localStorage.setItem('mb.skin.v1',id)}catch{}}
function select(id){
 const item=find(id);if(!item)return false;
 const ticket=++generation;
 if(link.getAttribute('href')===item.css){active=id;document.documentElement.dataset.skin=id;store(id);return true;}
 // Keep the current stylesheet active until the replacement has loaded.
 const next=document.createElement('link');next.rel='stylesheet';next.href=item.css;
 next.onload=()=>{if(ticket!==generation){next.remove();return}const old=link;next.id='activeSkin';link=next;old.remove();active=id;document.documentElement.dataset.skin=id;store(id);};
 next.onerror=()=>next.remove();
 document.head.appendChild(next);return true;
}
async function load(){
 try{const r=await fetch('/api/skins',{credentials:'same-origin',cache:'no-store'});if(!r.ok)return;const data=await r.json();
 catalog=(Array.isArray(data.skins)?data.skins:[]).filter(x=>x&&typeof x.id==='string'&&/^[a-z0-9-]+$/.test(x.id)&&typeof x.name==='string'&&typeof x.css==='string'&&(/^(?:\/skin\.css|\/skins\/[a-z0-9-]+\.css)$/.test(x.css)));
 if(!catalog.length)return;
 select(find(saved())?saved():find(data.default)?data.default:catalog[0].id);
 const holder=document.getElementById('skinSelector');if(!holder||catalog.length<2)return;
 const dropdown=document.createElement('select');dropdown.setAttribute('aria-label','Оформление');
 for(const item of catalog){const option=document.createElement('option');option.value=item.id;option.textContent=item.name;dropdown.appendChild(option)}
 dropdown.value=active;dropdown.onchange=()=>select(dropdown.value);holder.replaceChildren(dropdown);holder.hidden=false;
 }catch{}
}
window.MagadanSkins={select};load();
})();
)MBSCRIPT";
}
