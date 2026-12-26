#pragma once
#include <Arduino.h>

namespace Magadan {
static const char timersScript[] PROGMEM = R"MBTIMER(
(function(){
'use strict';
const by=id=>document.getElementById(id);
const days=['Пн','Вт','Ср','Чт','Пт','Сб','Вс'];
const fmtTime=(h,m)=>String(h).padStart(2,'0')+':'+String(m).padStart(2,'0');
const clamp=(v,lo,hi)=>Math.min(hi,Math.max(lo,Math.round(v)));
const durationFromAngle=(dx,dy)=>clamp(10+(Math.atan2(dx,-dy)*180/Math.PI+135)*50/270,10,60);
const dayLabel=mask=>mask===0?'Один раз':mask===127?'Каждый день':days.filter((_,i)=>mask&(1<<i)).join(' ');
if(typeof module!=='undefined'&&module.exports){module.exports={fmtTime,durationFromAngle,dayLabel};return}
const sheet=document.createElement('dialog');
sheet.id='timerSheet';sheet.className='timer-sheet';
sheet.setAttribute('aria-labelledby','timerTitle');
sheet.innerHTML=`
 <div class="timer-sheet-header"><button type="button" id="timerClose" aria-label="Закрыть">✕</button><h2 id="timerTitle">Таймеры подогрева</h2><button type="button" id="timerDone" aria-label="Готово">✓</button></div>
 <div class="timer-tabs"><button type="button" id="timerTabNow" aria-selected="true">На время</button><button type="button" id="timerTabPlan" aria-selected="false">По расписанию</button></div>
 <div id="timerNowPane"><div class="timer-card"><div class="timer-row"><b>Продолжительность</b><span id="timerNowText">10 мин</span></div>
 <div class="timer-now-dial" id="timerNowDial" role="slider" tabindex="0" aria-label="Длительность, минуты" aria-valuemin="10" aria-valuemax="60" aria-valuenow="10"><svg viewBox="0 0 220 220" aria-hidden="true">
 <circle cx="110" cy="110" r="95" fill="#081e2c99" stroke="#6dd3ed" stroke-width="1.5"/>
 <path d="M56.26 163.74 A76 76 0 1 1 163.74 163.74" stroke="#385d72" stroke-width="8" fill="none" stroke-linecap="round"/>
 <path d="M50.60 169.40 L44.24 175.76" stroke="#8fd3e5" stroke-width="2" stroke-linecap="round"/><path d="M37.22 159.46 L33.08 162.27" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M29.24 144.95 L24.65 146.93" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M24.12 129.20 L19.24 130.29" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M22.04 112.76 L17.05 112.92" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M27.03 96.86 L18.14 95.45" stroke="#8fd3e5" stroke-width="2" stroke-linecap="round"/><path d="M27.20 80.19 L22.50 78.50" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M34.25 65.20 L29.95 62.66" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M43.99 51.80 L40.24 48.50" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M56.06 40.47 L53.00 36.52" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M71.86 35.16 L67.78 27.14" stroke="#8fd3e5" stroke-width="2" stroke-linecap="round"/><path d="M85.45 25.49 L84.05 20.69" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M101.72 22.39 L101.25 17.41" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M118.28 22.39 L118.75 17.41" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M134.55 25.49 L135.95 20.69" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M148.14 35.16 L152.22 27.14" stroke="#8fd3e5" stroke-width="2" stroke-linecap="round"/><path d="M163.94 40.47 L167.00 36.52" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M176.01 51.80 L179.76 48.50" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M185.75 65.20 L190.05 62.66" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M192.80 80.19 L197.50 78.50" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M192.97 96.86 L201.86 95.45" stroke="#8fd3e5" stroke-width="2" stroke-linecap="round"/><path d="M197.96 112.76 L202.95 112.92" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M195.88 129.20 L200.76 130.29" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M190.76 144.95 L195.35 146.93" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M182.78 159.46 L186.92 162.27" stroke="#8fd3e5" stroke-width="1" stroke-linecap="round"/><path d="M169.40 169.40 L175.76 175.76" stroke="#8fd3e5" stroke-width="2" stroke-linecap="round"/>
 <path id="timerDurationArc" d="M56.26 163.74 A76 76 0 1 1 163.74 163.74" stroke="#89ebf9" stroke-width="8" fill="none" stroke-linecap="round" stroke-dasharray="0 358.142"/>
 <g id="timerDurationHand"><path d="M110 110 V40" stroke="#93e9ff" stroke-width="3" stroke-linecap="round"/><circle cx="110" cy="34" r="7" fill="#c6f5ff" stroke="#5ed5ed" stroke-width="2"/></g>
 <circle cx="110" cy="110" r="40" fill="#102c3c" stroke="#426879"/>
 <text id="timerDialNumber" x="110" y="115" text-anchor="middle" fill="#e2fbff" font-size="32" font-weight="700">10</text><text x="110" y="132" text-anchor="middle" font-size="11" fill="#a5cbda">МИН</text>
 <text x="45" y="181" text-anchor="middle" fill="#c3e8f7" font-size="12">10</text><text x="175" y="181" text-anchor="middle" fill="#c3e8f7" font-size="12">60</text>
 </svg></div><div class="timer-row"><span class="muted">Или прокрутите минуты</span><div id="timerWheelTarget"></div></div></div>
 <div class="timer-actions"><button type="button" id="timerStartNow" class="primary">Включить подогрев</button><button type="button" id="timerSelectNow">Только выбрать время</button></div>
 <p class="muted" id="timerNowStatus">Мощность задаётся основным регулятором ШИМ.</p></div>
 <div id="timerPlanPane" hidden><div class="timer-row"><span>Магадан · UTC+11</span><strong id="timerClock">—</strong></div><div id="timerSlots"></div>
 <div class="timer-actions"><button type="button" id="timerArm" class="primary">Активировать расписание</button></div>
 <p class="muted" id="timerPlanStatus">Загрузка расписания…</p>
 <div class="timer-card" id="timerEditor" hidden><div class="timer-row"><b id="timerEditorTitle">Запуск</b><label><input id="timerEnabled" type="checkbox"> Включён</label></div>
 <div class="timer-clock-pickers"><div><label>Часы</label><div id="timerHours" class="timer-clock-picker" role="spinbutton" tabindex="0" aria-label="Часы" aria-valuemin="0" aria-valuemax="23"></div></div><div><label>Минуты</label><div id="timerMinutes" class="timer-clock-picker" role="spinbutton" tabindex="0" aria-label="Минуты" aria-valuemin="0" aria-valuemax="59"></div></div></div>
 <div class="timer-row"><b>Повтор</b><span id="timerRepeatLabel">Один раз</span></div><div class="timer-days" id="timerDays"></div>
 <div class="timer-row"><label for="timerDuration">Длительность</label><strong id="timerDurationLabel">10 мин</strong></div><input id="timerDuration" type="range" min="10" max="60" value="10" step="1">
 <div class="timer-row"><label for="timerPower">PWM запуска</label><strong id="timerPowerLabel">25%</strong></div><input id="timerPower" type="range" min="1" max="100" step="1" value="25">
 <div class="timer-actions"><button type="button" class="primary" id="timerSave">Сохранить запуск</button><button type="button" id="timerCancelEdit">Отмена</button></div></div>
 <p class="muted">После перезапуска активируйте расписание заново. Пропущенные и пересекающиеся запуски не догоняются. Аварийная остановка приостанавливает всё расписание.</p></div>`;
document.body.appendChild(sheet);
const wrap=by('timerWheelSource').firstElementChild;by('timerWheelTarget').appendChild(wrap);
let config=null,edit=-1,draft=null,loading=false,tab='now',device=null,pointer=null;
const put=(id,t)=>{by(id).textContent=t};
function durationChanged(n){
 n=clamp(n,10,60);put('timerOpenLabel',n+' мин');put('timerNowText',n+' мин');put('timerDialNumber',String(n));
 const p=(n-10)/50;by('timerDurationHand').setAttribute('transform','rotate('+(-135+270*p)+' 110 110)');
 by('timerDurationArc').setAttribute('stroke-dasharray',(358.142*p).toFixed(3)+' 358.142');
 by('timerNowDial').setAttribute('aria-valuenow',String(n));by('timerStartNow').textContent='Включить на '+n+' мин';
}
const dial=by('timerNowDial');
function dialValue(e){const r=dial.getBoundingClientRect();return durationFromAngle(e.clientX-r.left-r.width/2,e.clientY-r.top-r.height/2)}
dial.addEventListener('pointerdown',e=>{if(device?.manualActive)return;const r=dial.getBoundingClientRect();if(Math.hypot(e.clientX-r.left-r.width/2,e.clientY-r.top-r.height/2)<r.width*.18)return;e.preventDefault();pointer=e.pointerId;dial.setPointerCapture(pointer);manualSetMinutes(dialValue(e))});
dial.addEventListener('pointermove',e=>{if(e.pointerId===pointer)manualSetMinutes(dialValue(e))});
for(const type of ['pointerup','pointercancel','lostpointercapture'])dial.addEventListener(type,()=>{pointer=null});
dial.addEventListener('keydown',e=>{if(device?.manualActive)return;const next={ArrowUp:manualSelectedMinutes+1,ArrowRight:manualSelectedMinutes+1,ArrowDown:manualSelectedMinutes-1,ArrowLeft:manualSelectedMinutes-1,Home:10,End:60}[e.key];if(next!==undefined){e.preventDefault();manualSetMinutes(next)}});
function showTab(next){tab=next;by('timerNowPane').hidden=next!=='now';by('timerPlanPane').hidden=next!=='plan';by('timerTabNow').setAttribute('aria-selected',String(next==='now'));by('timerTabPlan').setAttribute('aria-selected',String(next==='plan'));if(next==='plan')load();else requestAnimationFrame(()=>manualSetMinutes(manualSelectedMinutes))}
function open(){if(!sheet.open)sheet.showModal();durationChanged(manualSelectedMinutes);showTab('now')}
function close(){sheet.close();edit=-1;draft=null;by('timerEditor').hidden=true}
by('timerOpen').onclick=open;by('timerClose').onclick=close;by('timerDone').onclick=async()=>{if(tab==='plan'&&draft){if(await saveEditor())close()}else close()};
by('timerTabNow').onclick=()=>showTab('now');by('timerTabPlan').onclick=()=>showTab('plan');
by('timerSelectNow').onclick=close;
by('timerStartNow').onclick=()=>{if(!state||busy||powerBusy||state.manualActive||by('manualStart').dataset.action!=='start'||by('manualStart').disabled)return;close();by('manualStart').click()};
function observe(s){device=s;put('timerScheduleBadge',s.scheduleArmed?'Расписание активно ›':'4 расписания ›');if(config&&config.armed!==!!s.scheduleArmed&&!loading){config.armed=!!s.scheduleArmed;config.status=config.armed?'ARMED':'PAUSED';by('timerArm').textContent=config.armed?'Приостановить расписание':'Активировать расписание';put('timerPlanStatus',statusText[config.status])}by('timerStartNow').disabled=!!(s.manualActive||!s.driver||s.otaActive||by('manualStart').dataset.action!=='start'||by('manualStart').disabled);dial.setAttribute('aria-disabled',String(!!s.manualActive));if(s.manualActive)put('timerNowStatus','Текущий таймер уже запущен. Для изменения длительности остановите его.');else put('timerNowStatus','Мощность задаётся основным регулятором ШИМ.')}
const statusText={DISABLED_BY_POLICY:'Автозапуск по расписанию отключён; обычный таймер доступен',PAUSED:'Расписание на паузе',ARMED:'Расписание активно',STARTED:'Запрос по расписанию принят · действуют защиты',SKIPPED:'Последний запуск пропущен',CLOCK_ERROR:'Часы не подтверждены',STORAGE_ERROR:'Не удалось сохранить расписание'};
function render(){
 if(!config)return;
 const box=by('timerSlots');box.replaceChildren();
 config.slots.forEach((v,i)=>{const b=document.createElement('button');b.type='button';b.className='timer-slot';b.dataset.enabled=String(v.enabled);const t=document.createElement('strong');t.textContent=fmtTime(v.hour,v.minute);const label=document.createElement('span');label.textContent='Запуск '+(i+1);const detail=document.createElement('small');detail.textContent=dayLabel(v.days)+' · '+v.duration+' мин · '+v.power+'%';label.appendChild(detail);const st=document.createElement('i');st.textContent=v.enabled?'Вкл ›':'Выкл ›';b.append(t,label,st);b.onclick=()=>editSlot(i);box.appendChild(b)});
 by('timerArm').disabled=config.status==='DISABLED_BY_POLICY';
 by('timerArm').textContent=config.status==='DISABLED_BY_POLICY'?'Автозапуск отключён':config.armed?'Приостановить расписание':'Активировать расписание';
 put('timerPlanStatus',statusText[config.status]||'—');
 if(Number.isFinite(config.epoch)){const d=new Date((config.epoch+39600)*1000);put('timerClock',fmtTime(d.getUTCHours(),d.getUTCMinutes()))}else put('timerClock','Часы не подтверждены');
}
async function load(){if(loading)return;loading=true;try{const data=await request('timers');if(!data||!Array.isArray(data.slots)||data.slots.length!==4)throw Error();config=data;render()}catch{put('timerPlanStatus','Нет подтверждённых данных расписания')}finally{loading=false}}
async function send(params){
 if(loading||busy||powerBusy)return false;
 loading=true;
 try{const fresh=await request('state');const data=await request('timers',{method:'POST',headers:{'X-Magadan-Token':fresh.token},body:new URLSearchParams(params)});if(!data||data.slots?.length!==4)throw Error();config=data;render();return true}
 catch(e){put('timerPlanStatus',e.message==='SCHEDULE_DISABLED'?'Автозапуск по расписанию отключён.':e.message==='CLOCK_ERROR'?'Время ESP32 не совпадает с телефоном. Проверьте часы.':'Изменения не подтверждены');return false}
 finally{loading=false}
}
function makeWheel(id,max,onSelect){
 const el=by(id);const add=(text,value)=>{const n=document.createElement('div');n.textContent=text;if(value!==null)n.dataset.value=value;el.appendChild(n)};
 add('',null);add('',null);for(let n=0;n<=max;n++)add(String(n).padStart(2,'0'),n);add('',null);add('',null);
 function value(){return clamp(el.scrollTop/36,0,max)}
 function update(n){for(const row of el.children)row.classList.toggle('selected',row.dataset.value===String(n));el.setAttribute('aria-valuenow',String(n));onSelect(n)}
 const set=n=>{n=clamp(n,0,max);el.scrollTop=n*36;update(n)};
 el.addEventListener('scroll',()=>{if(el.offsetHeight)update(value())},{passive:true});el.addEventListener('click',e=>{if(e.target.dataset.value!==undefined)set(Number(e.target.dataset.value))});
 el.addEventListener('keydown',e=>{const n=value(),v={ArrowUp:n-1,ArrowDown:n+1,Home:0,End:max}[e.key];if(v!==undefined){e.preventDefault();set(v)}});return set;
}
const setHour=makeWheel('timerHours',23,n=>{if(draft)draft.hour=n}),setMinute=makeWheel('timerMinutes',59,n=>{if(draft)draft.minute=n});
days.forEach((label,i)=>{const b=document.createElement('button');b.type='button';b.textContent=label;b.onclick=()=>{if(draft){draft.days^=1<<i;renderDays()}};by('timerDays').appendChild(b)});
function renderDays(){if(!draft)return;put('timerRepeatLabel',dayLabel(draft.days));[...by('timerDays').children].forEach((b,i)=>b.setAttribute('aria-pressed',String(!!(draft.days&(1<<i)))))}
function editSlot(i){if(!config)return;edit=i;draft={...config.slots[i]};by('timerEditor').hidden=false;put('timerEditorTitle','Запуск '+(i+1));by('timerEnabled').checked=draft.enabled;by('timerDuration').value=draft.duration;by('timerPower').value=Math.max(1,draft.power);put('timerDurationLabel',draft.duration+' мин');put('timerPowerLabel',Math.max(1,draft.power)+'%');renderDays();setHour(draft.hour);setMinute(draft.minute);by('timerEditor').scrollIntoView({block:'nearest'})}
by('timerDuration').oninput=e=>put('timerDurationLabel',e.target.value+' мин');by('timerPower').oninput=e=>put('timerPowerLabel',e.target.value+'%');
by('timerCancelEdit').onclick=()=>{edit=-1;draft=null;by('timerEditor').hidden=true};
async function saveEditor(){if(!draft||edit<0)return false;const p={action:'save',slot:String(edit),hour:String(draft.hour),minute:String(draft.minute),days:String(draft.days),duration:by('timerDuration').value,power:by('timerPower').value,enabled:by('timerEnabled').checked?'1':'0'};if(await send(p)){by('timerCancelEdit').click();return true}return false}
by('timerSave').onclick=saveEditor;
by('timerArm').onclick=()=>{if(config)send(config.armed?{action:'pause'}:{action:'arm',epoch:String(Math.floor(Date.now()/1000))})};
window.MagadanTimers={durationChanged,observe};durationChanged(manualSelectedMinutes);if(state)observe(state);
})();
)MBTIMER";
}
