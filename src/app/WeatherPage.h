#pragma once
#include <Arduino.h>

namespace Magadan {
static const char weatherScript[] PROGMEM = R"MBWX(
(function(){
'use strict';
const DEFAULT={name:'Магадан',label:'Магадан, Россия',lat:59.566667,lon:150.8};
const LOCATION='mb.weather.place.v1', CACHE='mb.weather.cache.v1';
const MAX_AGE=7200, REFRESH=30*60*1000;
const weatherNumber=x=>Number.isFinite(x)&&x>=-90&&x<=65;
const bounded=(x,min,max)=>Number.isFinite(x)&&x>=min&&x<=max?x:null;
function weatherExtras(c,u){
 return {
  feels:u?.apparent_temperature==='°C'&&weatherNumber(c.apparent_temperature)?c.apparent_temperature:null,
  wind:u?.wind_speed_10m==='m/s'?bounded(c.wind_speed_10m,0,120):null,
  direction:u?.wind_direction_10m==='°'?bounded(c.wind_direction_10m,0,360):null,
  humidity:u?.relative_humidity_2m==='%'?bounded(c.relative_humidity_2m,0,100):null,
  pressure:u?.surface_pressure==='hPa'?bounded(c.surface_pressure,300,1100):null
 };
}
function weatherDirection(deg){return bounded(deg,0,360)===null?'':['С','СВ','В','ЮВ','Ю','ЮЗ','З','СЗ'][Math.round(deg/45)%8]}
function instrumentWeatherDetails(sample,expired){
 if(!sample||expired)return {feels:'Ощущается —',wind:'Ветер —',humidity:'Влажность —',pressure:'Давление —'};
 const x=sample.extra||{},w=bounded(x.wind,0,120),h=bounded(x.humidity,0,100),p=bounded(x.pressure,300,1100);
 const d=weatherDirection(x.direction);
 return {feels:'Ощущается '+(weatherNumber(x.feels)?Math.round(x.feels)+' °C':'—'),
  wind:w===null?'Ветер —':'≋ '+Math.round(w)+' м/с'+(d?' '+d:''),
  humidity:h===null?'Влажность —':'💧 '+Math.round(h)+'%',
  pressure:p===null?'Давление —':Math.round(p*0.750061683)+' мм рт. ст.'};
}
const validPlace=p=>p&&typeof p.name==='string'&&p.name.length>0&&p.name.length<=100&&
 typeof p.label==='string'&&p.label.length<=180&&Number.isFinite(p.lat)&&Math.abs(p.lat)<=90&&Number.isFinite(p.lon)&&Math.abs(p.lon)<=180;
const placeKey=p=>p.lat.toFixed(5)+','+p.lon.toFixed(5);
function tagOf(place,observed){
 let h=2166136261;
 for(const ch of placeKey(place)+':'+observed){h^=ch.charCodeAt(0);h=Math.imul(h,16777619)}
 return (h>>>0)||1;
}
function age(sample,now){return Math.max(0,Math.floor(now/1000-sample.observed))}
function decode(data,place,now){
 const c=data&&data.current,h=data&&data.hourly;
 const seconds=Math.floor(now/1000);
 if(!c||!h||data.current_units?.temperature_2m!=='°C'||data.hourly_units?.temperature_2m!=='°C'||
  !weatherNumber(c.temperature_2m)||!Number.isInteger(c.time)||c.time<seconds-MAX_AGE||c.time>seconds+900||
  !Number.isInteger(c.weather_code)||c.weather_code<0||c.weather_code>99||
  !Array.isArray(h.time)||!Array.isArray(h.temperature_2m)||h.time.length!==h.temperature_2m.length)throw Error('Неверные данные погоды');
 const hours=[];
 for(let i=0;i<h.time.length;i++){
  const t=h.time[i],v=h.temperature_2m[i];
  if(Number.isInteger(t)&&t>=seconds&&t<=seconds+21600&&weatherNumber(v)){
   if(hours.length&&t-hours[hours.length-1].time!==3600)throw Error('Неполный прогноз');
   hours.push({time:t,temp:v});
  }
 }
 if(hours.length<6||hours.length>7)throw Error('Неполный прогноз');
 return {key:placeKey(place),observed:c.time,fetched:now,temp:c.temperature_2m,code:c.weather_code,
  hours,minimum:Math.min(...hours.map(x=>x.temp)),tag:tagOf(place,c.time),extra:weatherExtras(c,data.current_units)};
}
function validCache(s,p,now){
 if(!s||s.key!==placeKey(p)||!Number.isInteger(s.observed)||!Number.isFinite(s.fetched)||
  s.observed>now/1000+900||now-s.fetched>48*3600000||s.fetched>now+900000||
  !weatherNumber(s.temp)||!weatherNumber(s.minimum)||!Number.isInteger(s.code)||s.code<0||s.code>99||
  s.tag!==tagOf(p,s.observed)||!Array.isArray(s.hours)||s.hours.length<6||s.hours.length>7)return false;
 return s.hours.every((x,i)=>x&&Number.isInteger(x.time)&&weatherNumber(x.temp)&&(!i||x.time-s.hours[i-1].time===3600))&&
  s.minimum===Math.min(...s.hours.map(x=>x.temp));
}
function icon(code){
 if(code===0)return ['☀️','Ясно'];
 if(code<=2)return ['⛅','Переменная облачность'];
 if(code===3)return ['☁️','Облачно'];
 if(code===45||code===48)return ['🌫️','Туман'];
 if([71,73,75,77,85,86].includes(code))return ['🌨️','Снег'];
 if([95,96,99].includes(code))return ['⛈️','Гроза'];
 if(code===56||code===57||code===66||code===67)return ['🌧️','Переохлаждённые осадки'];
 if([51,53,55,61,63,65,80,81,82].includes(code))return ['🌧️','Дождь'];
 return ['🌡️','Погода'];
}
const riskLabels={
 WEATHER_MISSING:'Ожидание прогноза',WEATHER_STALE:'Прогноз устарел',
 CELL_DATA_MISSING:'Нет достоверных температур ячеек',
 CELL_EXTREME_COLD:'Сильное охлаждение ячеек — проверьте безопасное питание',
 CELL_FROST:'По датчикам ячейки уже на морозе',
 RESERVE:'Резерв заряда — ранний прогрев не рекомендован',
 PREHEAT_ADVICE:'Рекомендуется проверить возможность раннего прогрева',
 WATCH:'Возможен риск охлаждения — наблюдение',
 NORMAL:'Нет основания для раннего прогрева по текущим данным'
};
if(typeof module!=='undefined'&&module.exports){
 module.exports={DEFAULT,decode,age,validCache,icon,tagOf,placeKey,instrumentWeatherDetails};return;
}
const el=id=>document.getElementById(id);
const put=(id,t)=>{const n=el(id);if(n)n.textContent=t};
const read=k=>{try{return JSON.parse(localStorage.getItem(k))}catch{return null}};
const save=(k,v)=>{try{localStorage.setItem(k,JSON.stringify(v))}catch{}};
let place=read(LOCATION);if(!validPlace(place))place=DEFAULT;
let sample=read(CACHE);if(!validCache(sample,place,Date.now()))sample=null;
let loading=false,lastAttempt=0,status='',searching=false,deviceState=null,lastSubmit=0,lastSent='';
const fmt=t=>Number.isFinite(t)?(t<0?'−':'')+Math.abs(t).toFixed(0)+' °C':'—';
const localTime=seconds=>new Date(seconds*1000).toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit'});
function render(){
 const old=!sample||age(sample,Date.now())>=MAX_AGE;
 const [glyph,description]=sample?icon(sample.code):['🌡️','Нет данных'];
 put('weatherIcon',glyph);put('weatherTemp',sample?fmt(sample.temp):'— °C');
 put('weatherPlace',place.name+(sample&&old?' · архив':''));
 const details=instrumentWeatherDetails(sample,old);
 put('instrumentWeatherPlace',place.name);
 put('instrumentWeatherIcon',old?'🌡️':glyph);
 put('instrumentWeatherTemp',old?'—':fmt(sample.temp));
 put('instrumentWeatherDesc',old?'Нет свежих данных':description);
 put('instrumentWeatherFeels',details.feels);
 put('instrumentWeatherWind',details.wind);
 put('instrumentWeatherHumidity',details.humidity);
 put('instrumentWeatherPressure',details.pressure);
 put('instrumentWeatherAge',sample&&old?'Прогноз устарел':'');
 el('weatherToggle').title=sample?description+' · '+place.label:'Погода · '+place.label;
 put('weatherCityLabel',place.label);
 put('weatherDetails',sample?description+' · '+fmt(sample.temp):'Нет данных о погоде');
 put('weatherForecast',sample?fmt(sample.minimum):'—');
 put('weatherUpdated',sample?new Date(sample.observed*1000).toLocaleString('ru-RU')+(old?' · устарело':''):'—');
 put('weatherStatus',status||(!sample?'Ожидание интернета телефона':old?'Архив · прогноз не используется':'Open-Meteo · модель погоды'));
 const validDevice=deviceState&&Date.now()-deviceState.receivedAt<7000;
 const risk=sample&&!old&&validDevice&&deviceState.weatherTag===sample.tag?riskLabels[deviceState.weatherRisk]:null;
 put('weatherRisk',risk||(!sample||old?'Нет свежего прогноза':validDevice?'Сопоставление с датчиками…':'Нет связи с аккумулятором'));
 const n=el('weatherHours');
 if(n){
  n.replaceChildren();
  if(sample&&!old)for(const h of sample.hours.filter(x=>x.time>=Math.floor(Date.now()/1000))){
   const d=document.createElement('div'), t=document.createElement('small'), v=document.createElement('b');
   t.textContent=localTime(h.time);v.textContent=fmt(h.temp);d.append(t,v);n.append(d);
  }
 }
}
async function requestJson(url){
 const ctl=new AbortController(),timer=setTimeout(()=>ctl.abort(),10000);
 try{
  // Never send the local authentication token or the dashboard URL to a weather service.
  const r=await fetch(url,{signal:ctl.signal,credentials:'omit',referrerPolicy:'no-referrer',cache:'no-store'});
  if(!r.ok)throw Error('HTTP '+r.status);return await r.json();
 }finally{clearTimeout(timer)}
}
async function refresh(force=false){
 if(loading||(!force&&Date.now()-lastAttempt<REFRESH))return;
 if(force&&Date.now()-lastAttempt<15000)return;
 loading=true;lastAttempt=Date.now();status='Получение прогноза…';render();
 const requested=place;
 try{
  const q=new URLSearchParams({latitude:String(requested.lat),longitude:String(requested.lon),
   current:'temperature_2m,weather_code,apparent_temperature,relative_humidity_2m,surface_pressure,wind_speed_10m,wind_direction_10m',wind_speed_unit:'ms',hourly:'temperature_2m',forecast_days:'2',timezone:'GMT',timeformat:'unixtime',temperature_unit:'celsius'});
  const data=await requestJson('https://api.open-meteo.com/v1/forecast?'+q);
  if(placeKey(requested)!==placeKey(place))return;
  sample=decode(data,place,Date.now());save(CACHE,sample);status='Open-Meteo · модель погоды';
  lastSent='';lastSubmit=0;sendReport();
 }catch(e){status='Интернет телефона недоступен или прогноз не получен'+(sample?' · сохранённые данные':'')}
 finally{loading=false;render();if(placeKey(requested)!==placeKey(place)){lastAttempt=0;refresh()}}
}
async function sendReport(){
 const s=deviceState, p=sample,now=Date.now();
 if(!s||!p||now-s.receivedAt>7000||!s.token||age(p,now)>=MAX_AGE)return;
 const key=s.boot+':'+p.tag;
 if(lastSent===key||now-lastSubmit<15000)return;
 lastSubmit=now;
 const ctl=new AbortController(),timer=setTimeout(()=>ctl.abort(),5000);
 try{
  const body=new URLSearchParams({outdoor:String(p.temp),minimum:String(p.minimum),age:String(age(p,now)),tag:String(p.tag)});
  const r=await fetch('/api/weather-report',{method:'POST',headers:{'X-Magadan-Token':s.token},body,cache:'no-store',signal:ctl.signal});
  if(r.ok)lastSent=key;
 }catch{}finally{clearTimeout(timer)}
}
function choose(next){
 if(!validPlace(next))return;
 place=next;save(LOCATION,place);sample=null;save(CACHE,null);
 lastAttempt=0;lastSubmit=0;lastSent='';status='';
 el('weatherMatches').replaceChildren();el('weatherSearch').value='';
 render();refresh();
}
async function findCity(){
 const input=el('weatherSearch'), query=input.value.trim();
 if(searching||query.length<2||query.length>100)return;
 searching=true;el('weatherFind').disabled=true;put('weatherSearchStatus','Поиск…');
 try{
  const q=new URLSearchParams({name:query,count:'5',language:'ru',format:'json'});
  const data=await requestJson('https://geocoding-api.open-meteo.com/v1/search?'+q);
  const list=el('weatherMatches');list.replaceChildren();
  for(const item of Array.isArray(data.results)?data.results.slice(0,5):[]){
   const next={name:item.name,label:[item.name,item.admin1,item.country].filter(Boolean).join(', '),lat:item.latitude,lon:item.longitude};
   if(!validPlace(next))continue;
   const b=document.createElement('button');b.type='button';b.textContent=next.label;b.onclick=()=>choose(next);list.append(b);
  }
  put('weatherSearchStatus',list.childElementCount?'Выберите город':'Город не найден');
 }catch{put('weatherSearchStatus','Поиск недоступен без интернета')}
 finally{searching=false;el('weatherFind').disabled=false}
}
el('weatherToggle').onclick=()=>{const p=el('weatherPanel');p.hidden=!p.hidden;el('weatherToggle').setAttribute('aria-expanded',String(!p.hidden));if(!p.hidden)render()};
const instrument=el('instrumentWeather');
if(instrument)instrument.onclick=()=>{const p=el('weatherPanel');p.hidden=false;el('weatherToggle').setAttribute('aria-expanded','true');render();p.scrollIntoView({block:'start',behavior:'smooth'})};
el('weatherRefresh').onclick=()=>refresh(true);
el('weatherFind').onclick=findCity;
el('weatherResetCity').onclick=()=>choose(DEFAULT);
window.MagadanWeather={observe(s){deviceState=s;sendReport();if(!el('weatherPanel').hidden)render()}};
render();refresh();
setInterval(()=>{refresh();render()},60000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden){refresh();render()}});
})();
)MBWX";
}
