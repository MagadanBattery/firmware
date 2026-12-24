#pragma once
static const char smartOtaPage[] PROGMEM=R"OTA_PAGE(
<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MagadanBattery · Обновления</title><style>
*{box-sizing:border-box}body{margin:0;background:#0d1419;color:#e8f4f4;font:16px system-ui}main{max-width:660px;margin:auto;padding:20px}a{color:#66e3b2;text-decoration:none}h1{font-size:26px;margin:20px 0}section{border:1px solid #293943;border-radius:20px;padding:20px;background:#141f25;margin:14px 0}h2{font-size:20px;margin-top:0}.row{display:flex;justify-content:space-between;align-items:center;margin:10px 0;gap:12px}.muted{color:#a0b2bb}input,button{width:100%;margin:7px 0;padding:13px;border:1px solid #344852;border-radius:10px;background:#20313b;color:inherit;font:inherit}button{background:#66e3b2;color:#0d2621;font-weight:650;cursor:pointer}button:disabled{opacity:.35;cursor:default}#rollback{background:#283b46;color:#e8f4f4}progress{width:100%;accent-color:#66e3b2}pre{white-space:pre-wrap;overflow-wrap:anywhere;font:inherit}#message{color:#ffc078}
</style></head><body><main><a href="/">← MagadanBattery</a><h1>Обновление прошивки</h1>
<section><h2>Интернет</h2><div class="row"><span class="muted">Подключение</span><strong id="net">—</strong></div><form id="wifi"><label>Сеть Wi-Fi<input id="ssid" required maxlength="32" autocomplete="off"></label><label>Пароль<input id="password" maxlength="63" type="password" autocomplete="off"></label><button id="connect">Подключить</button></form></section>
<section><h2>SmartOTA</h2><div class="row"><span class="muted">Текущая сборка</span><strong id="version">—</strong></div><div class="row"><span class="muted">Новая сборка</span><strong id="next">—</strong></div>
<p id="status">Ожидание</p><pre id="notes" hidden></pre><progress id="progress" max="100" value="0" hidden></progress><button id="check" disabled>Проверить обновления</button><button id="install" disabled>Установить обновление</button><button id="rollback" disabled>Вернуть предыдущую прошивку</button><p class="muted">При установке подогрев остановится. После проверки контроллер вернётся в прежний режим; ручная остановка сохранится. Не отключайте питание.</p><p id="message" aria-live="polite"></p></section>
</main><script>
'use strict';
const $=id=>document.getElementById(id);let token='',data=null,busy=false,polling=false;
async function api(path,opts={}){
 const c=new AbortController(),t=setTimeout(()=>c.abort(),6000);
 try{const r=await fetch('/api/'+path,{cache:'no-store',signal:c.signal,...opts});if(!r.ok)throw Error(r.status);return r.status===204?null:await r.json()}finally{clearTimeout(t)}
}
async function refresh(){
 if(busy||polling)return;polling=true;
 try{const s=await api('state');token=s.token;data=await api('ota');
 $('net').textContent=data.wifi?(data.clock?'Подключено':'Синхронизация времени'):'Нет подключения';
 $('version').textContent=data.build;$('next').textContent=data.next??'—';
 $('status').textContent=!data.tls?'В этой сборке отсутствует TLS-хранилище сертификатов. Обновление отключено.':({IDLE:'Готово к проверке',CHECKING:'Проверяем GitHub…',AVAILABLE:'Доступно обновление',UP_TO_DATE:'Установлена актуальная версия',INSTALLING:'Загружаем и проверяем прошивку…',RESTART:'Перезапуск…',ERROR:'Ошибка: '+(data.error||'проверьте сеть и релиз'),TRIAL:'Проверка новой прошивки…',ROLLBACK:'Возвращаем прежнюю версию…'})[data.status]||'—';
 $('notes').hidden=!data.notes;$('notes').textContent=data.notes||'';
 $('progress').hidden=data.status!=='INSTALLING';$('progress').value=data.progress||0;
 const locked=['CHECKING','INSTALLING','TRIAL','RESTART','ROLLBACK'].includes(data.status);
 $('connect').disabled=locked;$('check').disabled=locked||!data.wifi||!data.clock||!data.tls;$('install').disabled=locked||data.status!=='AVAILABLE';$('rollback').disabled=locked||!data.rollback;
 }catch{$('status').textContent='Нет связи с контроллером';for(const id of ['connect','check','install','rollback'])$(id).disabled=true;}
 finally{polling=false}
}
async function post(path,params){
 if(busy||!token)return;busy=true;$('message').textContent='';
 try{await api(path,{method:'POST',headers:{'X-Magadan-Token':token},body:new URLSearchParams(params)});}
 catch{$('message').textContent='Команда не подтверждена. Проверьте связь и состояние контроллера.'}
 finally{busy=false;await refresh()}
}
$('wifi').onsubmit=e=>{e.preventDefault();const password=$('password').value;$('password').value='';post('ota/wifi',{ssid:$('ssid').value,password})};
$('check').onclick=()=>post('ota/action',{action:'check'});
$('install').onclick=()=>{if(data&&confirm('Установить сборку '+data.next+'? Подогрев будет остановлен.'))post('ota/action',{action:'install',build:data.next})};
$('rollback').onclick=()=>{if(confirm('Вернуть предыдущую прошивку?'))post('ota/action',{action:'rollback'})};
refresh();setInterval(refresh,2000);
</script></body></html>
)OTA_PAGE";
