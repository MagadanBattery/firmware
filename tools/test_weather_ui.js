const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const header=fs.readFileSync('src/app/WeatherPage.h','utf8');
const code=header.split('R"MBWX(')[1].split(')MBWX"')[0];
const ctx={module:{exports:{}}};vm.runInNewContext(code,ctx);
const m=ctx.module.exports;
const now=Date.UTC(2026,11,25,0,30,0);
const sec=now/1000;
const fixture={
 current_units:{temperature_2m:'°C',apparent_temperature:'°C',relative_humidity_2m:'%',surface_pressure:'hPa',wind_speed_10m:'m/s',wind_direction_10m:'°'},hourly_units:{temperature_2m:'°C'},
 current:{temperature_2m:-37,weather_code:73,time:sec,apparent_temperature:-43,relative_humidity_2m:76,surface_pressure:992,wind_speed_10m:5,wind_direction_10m:45},
 hourly:{time:Array.from({length:48},(_,i)=>sec-1800+i*3600),temperature_2m:Array.from({length:48},(_,i)=>-37-i%5)}
};
const cache=m.decode(fixture,m.DEFAULT,now);
assert.equal(cache.temp,-37);
const details=m.instrumentWeatherDetails(cache,false);
assert.equal(details.feels,'Ощущается -43 °C');
assert.equal(details.wind,'≋ 5 м/с СВ');
assert.equal(details.humidity,'💧 76%');
assert.equal(details.pressure,'744 мм рт. ст.');
assert.equal(m.instrumentWeatherDetails(cache,true).pressure,'Давление —');
assert.equal(m.instrumentWeatherDetails({...cache,extra:{wind:null,pressure:-1,humidity:999,feels:'-43'}},false).wind,'Ветер —');
assert.equal(m.instrumentWeatherDetails({...cache,extra:undefined},false).pressure,'Давление —');
assert.equal(cache.minimum,-41);
assert.equal(cache.hours.length,6);
assert.equal(m.age(cache,now+60000),60);
assert(m.validCache(cache,m.DEFAULT,now));
assert(!m.validCache(cache,{...m.DEFAULT,lat:50},now));
assert(!m.validCache(cache,m.DEFAULT,now+49*3600000));
assert(!m.validCache({...cache,minimum:-80},m.DEFAULT,now));
assert.equal(m.icon(73)[1],'Снег');
assert.throws(()=>m.decode({...fixture,current:{...fixture.current,temperature_2m:null}},m.DEFAULT,now));
assert.throws(()=>m.decode({...fixture,current:{...fixture.current,time:sec-8000}},m.DEFAULT,now));
assert.throws(()=>m.decode({...fixture,hourly:{time:fixture.hourly.time,temperature_2m:Array(48).fill(null)}},m.DEFAULT,now));
assert.throws(()=>m.decode({...fixture,hourly_units:{temperature_2m:'°F'}},m.DEFAULT,now));
assert.throws(()=>m.decode({...fixture,hourly:{...fixture.hourly,temperature_2m:fixture.hourly.temperature_2m.map((v,i)=>i===2?null:v)}},m.DEFAULT,now));
const page=fs.readFileSync('src/app/DashboardPage.h','utf8');
for(const id of ['weatherToggle','weatherPanel','weatherIcon','weatherTemp','weatherPlace','weatherRisk','weatherMatches','weatherFind'])assert(page.includes('id="'+id+'"'));
for(const id of ['instrumentWeather','instrumentWeatherTemp','instrumentWeatherFeels','instrumentWeatherWind','instrumentWeatherHumidity','instrumentWeatherPressure'])assert(page.includes('id="'+id+'"'));
assert(page.includes('<script src="/weather.js"></script>'));
assert(page.includes('window.MagadanWeather.observe(s)'));
assert(code.includes("credentials:'omit',referrerPolicy:'no-referrer'"));
assert(!code.includes('/api/heat'));
console.log('Weather UI: current, six-hour forecast, cache, city mismatch, stale/invalid data PASS');
