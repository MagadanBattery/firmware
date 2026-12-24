#pragma once
static const char smartOtaPage[] PROGMEM=R"OTA_PAGE(
<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MagadanBattery · Обновления</title><style>
*{box-sizing:border-box}body{margin:0;background:#0d1419;color:#e8f4f4;font:16px system-ui}main{max-width:660px;margin:auto;padding:20px}a{color:#66e3b2;text-decoration:none}h1{font-size:26px;margin:20px 0}section{border:1px solid #293943;border-radius:20px;padding:20px;background:#141f25;margin:14px 0}h2{font-size:20px;margin-top:0}.row{display:flex;justify-content:space-between;align-items:center;margin:10px 0;gap:12px}.muted{color:#a0b2bb}input,button{width:100%;margin:7px 0;padding:13px;border:1px solid #344852;border-radius:10px;background:#20313b;color:inherit;font:inherit}button{background:#66e3b2;color:#0d2621;font-weight:650;cursor:pointer}button:disabled{opacity:.35;cursor:default}#rollback{background:#283b46;color:#e8f4f4}progress{width:100%;accent-color:#66e3b2}pre{white-space:pre-wrap;overflow-wrap:anywhere;font:inherit}#message{color:#ffc078}
</style></head><body><main><a href="/">← MagadanBattery</a><h1>Обновление прошивки</h1>
<section><h2>Обновление с телефона</h2><div class="row"><span class="muted">Текущая сборка</span><strong id="version">—</strong></div><div class="row"><span class="muted">Новая сборка</span><strong id="next">—</strong></div>
<p id="status">Ожидание</p><pre id="notes" hidden></pre><progress id="progress" max="100" value="0" hidden></progress><button id="check" disabled>Обновить через телефон</button>
<p class="muted">Телефон скачивает подписанный пакет через интернет и отправляет его по Wi-Fi аккумулятора. Внешняя Wi-Fi сеть аккумулятору не нужна.</p>
<details id="fallback"><summary>Загрузить файл вручную</summary><p>Если интернет на телефоне недоступен при подключении к аккумулятору, скачайте пакет в Safari через мобильную сеть, снова подключитесь к аккумулятору и выберите сохранённый файл.</p><a href="https://github.com/MagadanBattery/firmware/releases/latest/download/magadanbattery.mbota" target="_blank" rel="noopener noreferrer" download>Скачать пакет .mbota</a><input type="file" id="file" accept=".mbota,application/octet-stream"></details>
<button id="rollback" disabled>Вернуть предыдущую прошивку</button><button id="cancel" hidden>Отменить передачу</button><p class="muted">При установке подогрев временно остановится. Ручная остановка сохранится. Не отключайте питание.</p><p id="message" aria-live="polite"></p></section>
</main><script>
'use strict';
const $=id=>document.getElementById(id);
const feed='https://raw.githubusercontent.com/MagadanBattery/firmware/ota-phone/latest.mbota';
const maxPackage=0x640000+8204,chunkSize=8192;
let token='',data=null,busy=false,polling=false,cancelled=false;
async function api(path,opts={},ms=10000){
 const c=new AbortController(),t=setTimeout(()=>c.abort(),ms);
 try{const r=await fetch('/api/'+path,{cache:'no-store',...opts,signal:c.signal});if(!r.ok)throw Error('HTTP '+r.status);return r.status===204?null:await r.json()}finally{clearTimeout(t)}
}
function post(path,body,plain=false,ms=10000){
 return api(path,{method:'POST',headers:{'X-Magadan-Token':token,...(plain?{'Content-Type':'text/plain'}:{})},body:plain?body:new URLSearchParams(body)},ms);
}
function display(d){
 data=d;$('version').textContent=d.build;$('next').textContent=d.next??'—';
 $('status').textContent=({IDLE:'Готов к обновлению',AVAILABLE:'Подпись проверена',UP_TO_DATE:'Обновление не требуется',INSTALLING:'Передача прошивки с телефона…',RESTART:'Перезапуск…',ERROR:'Ошибка: '+d.error,TRIAL:'Проверка новой прошивки…',ROLLBACK:'Возвращаем прежнюю версию…'})[d.status]||'—';
 $('notes').hidden=!d.notes;$('notes').textContent=d.notes||'';
 $('progress').hidden=d.status!=='INSTALLING';$('progress').value=d.progress||0;
 const locked=['INSTALLING','TRIAL','RESTART','ROLLBACK'].includes(d.status);
 $('check').disabled=busy||locked;$('file').disabled=busy||locked;$('rollback').disabled=busy||locked||!d.rollback;
 $('cancel').hidden=d.status!=='INSTALLING';
}
async function refresh(){
 if(busy||polling)return;polling=true;
 try{const s=await api('state');token=s.token;display(await api('ota'))}
 catch{$('status').textContent='Нет связи с контроллером';for(const id of ['check','file','rollback'])$(id).disabled=true;}
 finally{polling=false}
}
function unpack(buf){
 if(buf.byteLength<13||buf.byteLength>maxPackage)throw Error('Размер пакета');
 const v=new Uint8Array(buf);if(String.fromCharCode(...v.subarray(0,8))!=='MBOTA1\r\n')throw Error('Неверный формат пакета');
 const len=new DataView(buf).getUint32(8,true);if(len<1||len>8192||12+len>=v.length)throw Error('Неверный заголовок');
 const manifest=new TextDecoder('utf-8',{fatal:true}).decode(v.subarray(12,12+len));
 const signed=JSON.parse(manifest),meta=JSON.parse(signed.payload),bin=v.subarray(12+len);
 if(!Number.isInteger(meta.size)||meta.size!==bin.length||bin.length<65536||bin.length>0x640000)throw Error('Неверный размер прошивки');
 return {manifest,bin};
}
async function download(){
 const c=new AbortController(),timer=setTimeout(()=>c.abort(),35000);
 try{
  const r=await fetch(feed+'?t='+Date.now(),{cache:'no-store',credentials:'omit',referrerPolicy:'no-referrer',signal:c.signal});
  if(!r.ok)throw Error('Сервер обновлений недоступен');
  if(Number(r.headers.get('Content-Length'))>maxPackage)throw Error('Слишком большой пакет');
  if(r.body&&r.body.getReader){
   const reader=r.body.getReader(),parts=[];let total=0;
   while(true){const {done,value}=await reader.read();if(done)break;total+=value.length;if(total>maxPackage){await reader.cancel();throw Error('Слишком большой пакет')}parts.push(value)}
   const out=new Uint8Array(total);let pos=0;for(const p of parts){out.set(p,pos);pos+=p.length}return out.buffer;
  }
  const b=await r.arrayBuffer();if(b.byteLength>maxPackage)throw Error('Слишком большой пакет');return b;
 }finally{clearTimeout(timer)}
}
async function transfer(load){
 if(busy||!token)return;
 busy=true;cancelled=false;$('message').textContent='';$('check').disabled=true;$('file').disabled=true;$('rollback').disabled=true;
 let session=0,finishing=false;
 try{
  $('status').textContent='Получение пакета на телефоне…';
  const {manifest,bin}=unpack(await load());
  $('status').textContent='Проверка подписи аккумулятором…';
  display(await post('ota/manifest',manifest,true));
  if(data.status==='UP_TO_DATE')return;
  if(data.status!=='AVAILABLE')throw Error('Подпись не подтверждена');
  if(!confirm('Установить сборку '+data.next+'? Подогрев будет временно остановлен.'))return;
  const start=await post('ota/action',{action:'install',build:String(data.next)},false,30000);
  if(start.status!=='INSTALLING'||start.size!==bin.length||!start.session)throw Error('Начало передачи не подтверждено');
  session=start.session;display(start);
  for(let offset=0;offset<bin.length;){
   if(cancelled)throw Error('Отменено');
   const end=Math.min(offset+chunkSize,bin.length);
   const payload=btoa(String.fromCharCode(...bin.subarray(offset,end)));
   let ok=false;
   for(let attempt=0;attempt<3&&!ok;attempt++){
    try{
     const d=await post('ota/chunk?session='+session+'&offset='+offset,payload,true,20000);
     if(d.session!==session||d.received!==end)throw Error('Смещение не подтверждено');
     display(d);ok=true;
    }catch{
     const d=await api('ota');
     if(d.status!=='INSTALLING'||d.session!==session)throw Error('Передача прервана');
     if(d.received===end){display(d);ok=true}
     else if(d.received!==offset)throw Error('Несовпадение смещения');
    }
   }
   if(!ok)throw Error('Передача прервана');
   offset=end;
  }
  if(cancelled)throw Error('Отменено');
  finishing=true;$('cancel').hidden=true;
  display(await post('ota/finish?session='+session,{},false,20000));
  $('message').textContent='Пакет принят. Дождитесь перезапуска и проверки новой сборки.';
 }catch(e){
  if(session&&!finishing){try{await post('ota/action',{action:'cancel'})}catch{}}
  $('message').textContent=finishing?'Ответ при перезапуске не получен. Проверьте номер сборки после восстановления связи.':('Не удалось обновить: '+e.message+'. При необходимости скачайте файл через мобильную сеть.');
  $('fallback').open=true;
 }finally{busy=false;await refresh()}
}
$('check').onclick=()=>transfer(download);
$('file').onchange=()=>{const f=$('file').files[0];$('file').value='';if(!f)return;transfer(()=>{if(f.size>maxPackage)throw Error('Слишком большой файл');return f.arrayBuffer()})};
$('cancel').onclick=async()=>{cancelled=true;if(!busy){try{await post('ota/action',{action:'cancel'})}catch{}await refresh()}};
$('rollback').onclick=async()=>{if(busy||!confirm('Вернуть предыдущую прошивку?'))return;busy=true;try{await post('ota/action',{action:'rollback'})}catch{$('message').textContent='Проверьте сборку после восстановления связи.'}finally{busy=false;await refresh()}};
refresh();setInterval(refresh,2000);
</script></body></html>
)OTA_PAGE";
