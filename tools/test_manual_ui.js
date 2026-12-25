const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync('src/app/DashboardPage.h', 'utf8');
const start = source.indexOf("$('manualStart').onclick=async()=>{");
const end = source.indexOf("$('emergencyStop').onclick", start);
assert(start >= 0 && end > start);
const script = source.slice(start, end);
async function run(reject) {
  const elements = { manualStart: {}, manualMinutes: { value: '10' } };
  const writes = [], requests = [];
  const ctx = vm.createContext({
    $: id => elements[id],
    busy: false, state: { manualActive: false, token: 'stale' }, revision: 1,
    manualFeedbackError: '',
    put: (id, value) => writes.push({id,value}),
    disableCommands: () => {},
    request: async (route, opts) => {
      requests.push(route);
      if (route === 'state') return { token: 'fresh', manualActive: false };
      assert.equal(route, 'manual-heat');
      assert.equal(opts.headers['X-Magadan-Token'], 'fresh');
      assert.equal(opts.body.get('minutes'), '10');
      if (reject) throw Error('NVS_WRITE_FAILED');
      return {accepted:true, remainingSec:600, token:'rotated'};
    },
    refresh: async () => {},
    message: k => k, reasons: { NVS_WRITE_FAILED: 'Ошибка памяти' },
    URLSearchParams
  });
  vm.runInContext(script, ctx);
  await elements.manualStart.onclick();
  assert.deepEqual(requests,['state','manual-heat']);
  assert.equal(ctx.busy,false);
  if(reject) {
    assert.equal(ctx.manualFeedbackError,'Пуск: Ошибка памяти');
    assert(writes.some(v=>v.value==='Пуск: Ошибка памяти'));
  }else{
    assert.equal(ctx.state.token,'rotated');
    assert.equal(ctx.state.manualRemainingSec,600);
    assert(writes.some(v=>v.value==='Пуск принят · проверяем фактический PWM'));
  }
}
(async()=>{ await run(false); await run(true); console.log('Manual UI: one click, renewed token, acknowledgement, visible rejection PASS'); })()
.catch(e=>{console.error(e);process.exit(1)});
