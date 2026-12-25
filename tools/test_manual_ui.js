const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync('src/app/DashboardPage.h', 'utf8');
const skin=fs.readFileSync('src/app/SkinPage.h','utf8');
const start = source.indexOf('// Manual controls: local draft choices');
const end = source.indexOf('function render(s){',start);
const controls=source.slice(start,end);
const handlerStart=source.indexOf("async function setEnabled(on,");
const handlerEnd=source.indexOf("$('emergencyStop').onclick",handlerStart);
assert(start>=0&&end>start&&handlerStart>=0&&handlerEnd>handlerStart);
const handlers=source.slice(handlerStart,handlerEnd);
class Element {
 constructor(){this.dataset={};this.style={setProperty(k,v){this[k]=v}};this.attrs={};this.children=[];this.scrollTop=0;this.disabled=false;this.hidden=false;this.listeners={};this.textContent='';const classes=new Set();this.classList={contains:k=>classes.has(k),toggle:(k,on)=>on?classes.add(k):classes.delete(k)};}
 append(n){this.children.push(n)}
 setAttribute(k,v){this.attrs[k]=v}
 getAttribute(k){return this.attrs[k]}
 addEventListener(k,v){this.listeners[k]=v}
}
function context(reject=false) {
 const elements=new Map(),requests=[],writes=[];
 const get=id=>{if(!elements.has(id))elements.set(id,new Element());return elements.get(id)};
 const status={manualActive:false,token:'fresh',manualPower:25,manualMaxDuty:255,fresh:true,tempsFresh:true,tempInvalidMask:0,tempAgeMs:200,t:[-1,2,3,4],driver:true,otaActive:false,pwm:[0,0,0],heaterW:79.3,reason:'NONE',manualStopReason:'NONE'};
 const ctx=vm.createContext({
  $:get,document:{createElement:()=>new Element()},
  state:{...status,token:'stale'},busy:false,revision:1,manualFeedbackError:'',
  fmt:(v,n,u)=>Number(v).toFixed(n)+u,
  put:(id,value)=>{get(id).textContent=value;writes.push({id,value})},
  disableCommands:()=>{},refresh:async()=>{},warn:()=>{},
  message:k=>k,reasons:{NVS_WRITE_FAILED:'Ошибка памяти'},
  request:async(route,opts)=>{
   requests.push({route,opts});
   if(route==='state')return {...status};
   if(route==='heat'){assert.equal(opts.body.get('enabled'),'0');status.manualActive=false;status.pwm=[0,0,0];return null;}
   if(route==='manual-heat'){
    assert.equal(opts.headers['X-Magadan-Token'],'fresh');
    assert.equal(opts.body.get('scale'),'absolute');
    if(reject)throw Error('NVS_WRITE_FAILED');
    const power=Number(opts.body.get('power'));status.manualActive=true;status.manualPower=power;
    return {accepted:true,power,requestedDuty:Math.min(255,Math.round(256*power/100)),remainingSec:Number(opts.body.get('minutes'))*60,token:'rotated'};
   }
   assert.equal(route,'manual-power');assert(status.manualActive);
   assert.equal(opts.body.get('scale'),'absolute');
   const power=Number(opts.body.get('power'));status.manualPower=power;
   return {accepted:true,power,requestedDuty:Math.min(255,Math.round(256*power/100)),token:'rotated2'};
  },
  URLSearchParams
 });
 vm.runInContext(controls+'\n'+handlers,ctx);
 return {ctx,get,requests,writes,status};
}
(async()=>{
 const {ctx,get,requests,status}=context();
 const run=s=>vm.runInContext(s,ctx);
 assert.equal(get('manualMinutes').children.length,52); // 51 choices + bottom spacer; top spacer in markup
 assert.equal(run('manualMinutesFromScroll(-500)'),10);
 assert.equal(run('manualMinutesFromScroll(99999)'),60);
 assert.equal(run('manualDialPercent(-1,1)'),0);
 assert.equal(run('manualDialPercent(0,-1)'),50);
 assert.equal(run('manualDialPercent(1,1)'),100);
 assert.equal(get('manualPowerValue').textContent,'25%');
 assert.equal(get('manualKnob').getAttribute('aria-valuemax'),'100');
 run('manualSetPower(100,true)');
 assert.equal(get('manualPowerValue').textContent,'100%');
 assert.equal(get('manualPowerArc').attrs['stroke-dasharray'],'523.075 523.075');
 run('manualSetMinutes(60);manualSetPower(50,true);renderManual(state,false)');
 assert.equal(get('manualMinutes').getAttribute('aria-valuenow'),'60');
 assert.equal(get('manualPowerValue').textContent,'50%');
 assert.match(get('manualPowerTarget').textContent,/100%/);
 assert.equal(get('manualPowerArc').attrs['stroke-dasharray'],'261.538 523.075');
 assert.equal(get('manualButtonText').textContent,'Включить подогрев');
 assert.equal(get('manualStart').getAttribute('aria-label'),'Включить подогрев на 60 мин');
 await get('manualStart').onclick();
 assert.deepEqual(requests.map(r=>r.route),['state','manual-heat']);
 assert.equal(requests[1].opts.body.get('minutes'),'60');
 assert.equal(requests[1].opts.body.get('power'),'50');
 assert.equal(ctx.state.manualRemainingSec,3600);
 assert.equal(ctx.state.manualRequestedDuty,128);
 assert.equal(get('manualStart').dataset.phase,'waiting');
 assert(!get('manualLed0').classList.contains('on'));
 run('state.pwm=[128,0,128];renderManual(state,true)');
 assert.equal(get('manualStart').dataset.phase,'heating');
 assert.equal(get('manualButtonText').textContent,'Выключить подогрев');
 assert.equal(get('manualButtonSub').textContent,'нагрев активен');
 assert.equal(get('manualStart').style['--warmth'],'0');
 assert.equal(get('manualCellTemp').textContent,'−1,0°C');
 assert.equal(get('manualTempMarker').attrs.visibility,'visible');
 assert.equal(get('instrumentHeaterW').textContent,'79.3 Вт');
 assert.equal(get('manualFrequency').textContent,'1 000 Гц');
 const markerCold=get('manualTempMarker').attrs.transform;
 run('state.t=[5,6,8,9];renderManual(state,true)');
 assert.equal(get('manualStart').style['--warmth'],'0.5');
 assert.equal(get('manualCellTemp').textContent,'+5,0°C');
 assert.notEqual(get('manualTempMarker').attrs.transform,markerCold);
 assert.equal(get('manualPowerValue').textContent,'50%');
 run('state.t=[10,11,12,13];renderManual(state,true)');
 assert.equal(get('manualStart').style['--warmth'],'1');
 assert.equal(get('manualStart').dataset.warm,'true');
 run('state.t=[10,null,12,13];renderManual(state,true)');
 assert.equal(get('manualStart').dataset.thermal,'unknown');
 assert.equal(get('manualCellTemp').textContent,'— °C');
 assert.equal(get('manualTempMarker').attrs.visibility,'hidden');
 assert.equal(get('manualStart').style['--warmth'],'0');
 run('state.t=[10,11,12,13];state.tempGrace=true;renderManual(state,true)');
 assert.equal(get('manualStart').dataset.thermal,'unknown');
 run('state.tempGrace=false;state.tempsFresh=false;renderManual(state,true)');
 assert.equal(get('manualStart').dataset.thermal,'unknown');
 run('state.tempsFresh=true;state.tempAgeMs=3000;renderManual(state,true)');
 assert.equal(get('manualStart').dataset.thermal,'unknown');
 run('state.tempAgeMs=200;state.tempInvalidMask=2;renderManual(state,true)');
 assert.equal(get('manualStart').dataset.thermal,'unknown');
 run('state.tempInvalidMask=0;renderManual(state,true)');
 assert.equal(get('manualStart').style['--warmth'],'1');
 assert.equal(get('manualButtonSub').hidden,false);
 assert.equal(get('manualStart').disabled,false);
 assert(get('manualLed0').classList.contains('on'));
 assert(!get('manualLed1').classList.contains('on'));
 run('manualSetPower(100,true)');
 await get('manualPowerApply').onclick();
 assert.equal(requests[3].opts.body.get('power'),'100');
 assert.equal(ctx.state.manualRequestedDuty,255);
 run('state.pwm=[255,255,255];renderManual(state,true)');
 assert.match(get('manualApplied').textContent,/100.0% \/ 100.0% \/ 100.0%/);
 run('manualSetPower(0,true)');
 assert.equal(get('manualPowerApply').disabled,false);
 await get('manualPowerApply').onclick();
 assert.deepEqual(requests.map(r=>r.route),['state','manual-heat','state','manual-power','state','manual-power']);
 assert.equal(requests[5].opts.body.get('power'),'0');
 assert.equal(status.manualActive,true);
 run('state.pwm=[0,0,0];renderManual(state,false)');
 assert.equal(get('manualStart').dataset.phase,'zero');
 assert.equal(get('manualButtonText').textContent,'Выключить подогрев');
 run('powerBusy=true;renderManual(state,false)');
 assert.equal(get('manualStart').disabled,false);
 await get('manualStart').onclick();
 assert.equal(requests[6].route,'heat');
 assert.equal(status.manualActive,false);
 run('powerBusy=false;renderManual({...state,manualActive:false,pwm:[0,0,0]},false)');
 assert.equal(get('manualStart').dataset.action,'start');
 assert.equal(get('manualButtonSub').hidden,true);
 assert.equal(get('manualStart').style['--warmth'],'0');
 // AUTO heating uses the same real stop action; no new manual start.
 run('state.manualActive=false;state.pwm=[64,64,64];renderManual(state,true)');
 assert.equal(get('manualStart').dataset.action,'stop');
 assert.equal(get('manualButtonText').textContent,'Выключить подогрев');
 await get('manualStart').onclick();
 assert.equal(requests[7].route,'heat');
 run('manualOffline()');
 assert.equal(get('manualStart').dataset.phase,'offline');
 assert.equal(get('manualFrequency').textContent,'— Гц');
 assert.equal(get('instrumentHeaterW').textContent,'— Вт');
 assert(!get('manualLed2').classList.contains('on'));
 const rejected=context(true);
 await rejected.get('manualStart').onclick();
 assert.equal(rejected.ctx.manualFeedbackError,'Пуск: Ошибка памяти');
 assert.equal(rejected.get('manualStart').dataset.phase,'error');
 assert(rejected.writes.some(v=>v.value==='Пуск: Ошибка памяти'));
 assert(!source.includes('id="manualMinutes" type="number"'));
 assert(skin.includes('.manual-frost,.manual-fire{display:none;'));
 assert(skin.includes('#manualStart[data-phase="heating"][data-thermal="known"] .manual-fire{display:block}'));
 assert(source.includes('class="manual-frost" aria-hidden="true"'));
 assert(skin.includes('.manual-fire i{animation:none!important}'));
 assert(source.includes('class="manual-fire" aria-hidden="true"'));
 console.log('Manual UI: bounded time wheel, absolute rotary PWM, actual-PWM indicators, start/adjust/stop/rejection/offline PASS');
})().catch(e=>{console.error(e);process.exit(1)});
