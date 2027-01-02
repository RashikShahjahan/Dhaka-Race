// Browser regression only. Read downloads in memory and discard on close.
const {chromium} = require('playwright');
const assert = require('node:assert/strict');
const {pathToFileURL} = require('node:url');
const path = require('node:path');
const fs = require('node:fs');
const url = name => pathToFileURL(path.resolve(__dirname, name)).href;
const keys = fs.readFileSync(path.join(__dirname,'pairs.csv'),'utf8').trim().split('\n').slice(1).map(line=>line.split(',').slice(4,6));
assert.equal(keys.length,16);
assert.equal(new Set(keys.flat()).size,32);
async function check(browser) {
  const page = await browser.newPage({viewport:{width:390,height:844}});
  const errors = [];
  page.on('pageerror',error=>errors.push(error.message));
  page.on('requestfailed',request=>{ if(!request.url().endsWith('.mp4')) errors.push(request.url()); });
  page.setDefaultTimeout(8000);
  async function download(selector) {
    const pending = page.waitForEvent('download');
    await page.click(selector);
    const file = await pending;
    const data = JSON.parse(fs.readFileSync(await file.path(),'utf8'));
    await file.delete();
    return data;
  }
  await page.goto(url('player/review.html'));
  await page.selectOption('#familiar',{index:1});
  await page.selectOption('#prior',{index:1});
  await page.click('#start');
  const first = await download('#save');
  const checkOrder = order => {
    assert.equal(order.length,39);
    assert.deepEqual(order.slice(32).sort(),Array.from('ABCDEFG'));
    for(const pair of keys) {
      const [a,b] = pair.map(id=>order.indexOf(id)).sort((a,b)=>a-b);
      assert(a>=0 && a<16 && b>=16 && b-a>=9);
    }
  };
  checkOrder(first.order);
  for(let i=0;i<39;i++) {
    const clip = i<32;
    assert(await page.isHidden('#area'));
    if(clip) {
      const info = await page.locator('video').evaluate(async v=>{
        v.playbackRate=6;
        await v.play();
        return [v.videoWidth,v.videoHeight,v.duration,v.currentSrc];
      });
      assert.deepEqual(info.slice(0,2),[1120,700]);
      assert(info[2]>=2.98 && info[2]<3.1);
      assert(info[3].endsWith('/'+first.order[i]+'.mp4'));
    } else {
      await page.waitForFunction(()=>Array.from(document.images).every(i=>i.naturalWidth>0));
      assert.equal(await page.locator('img').count(),first.order[i]==='B'?4:2);
    }
    await page.waitForFunction(()=>!document.getElementById('next').disabled);
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
    if(i===0 && process.env.QA_DIR) await page.screenshot({path:path.join(process.env.QA_DIR,'mobile.png')});
    if(i===1) await page.setViewportSize({width:1280,height:900});
    await page.click('#unsure');
    await page.fill('#use','QA only '+i);
    await page.click('#next');
    assert(await page.isHidden('#use'));
    assert(await page.isVisible('#area'));
    if(i===3) {
      await page.fill('#area','পরীক্ষা');
      const partial = await download('#save');
      assert.equal(partial.stage,2);
      await page.reload();
      await page.setInputFiles('#resume',{name:'qa.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(partial))});
      await page.waitForSelector('#area');
      assert.equal(await page.inputValue('#area'),'পরীক্ষা');
    }
    await page.click('#unsure');
    await page.click('#next');
  }
  await page.fill('#clothing','Browser check');
  const result = await download('#download');
  assert.equal(result.code,first.code);
  assert.equal(result.index,39);
  assert.equal(result.clothing,'Browser check');
  assert.deepEqual(result.order,first.order);
  result.order.forEach((id,i)=>{
    assert.equal(result.answers[id].use,'QA only '+i);
    assert.equal(result.answers[id].area,i===3?'পরীক্ষা':'Unsure');
  });
  await page.reload();
  await page.selectOption('#familiar',{index:2});
  await page.selectOption('#prior',{index:2});
  await page.click('#start');
  const second = await download('#save');
  checkOrder(second.order);
  assert.notEqual(first.code,second.code);
  assert.notDeepEqual(first.order,second.order);
  console.log('32 videos played, seven sets, randomized order, stage lock, partial resume and final export passed');
  await page.goto(url('../g46/review.html'));
  const seen = new Set();
  for(const profile of ['high','m4']) for(const weather of ['day','rain']) {
    await page.selectOption('#profile',profile);
    await page.selectOption('#weather',weather);
    for(let i=0;i<7;i++) {
      await page.waitForFunction(()=>Array.from(document.images).every(i=>i.naturalWidth>0));
      for(const src of await page.locator('img').evaluateAll(imgs=>imgs.map(img=>img.src))) seen.add(src);
      await page.fill('#use','QA only '+i);
      if(i!==6) await page.click('#next');
    }
    for(let i=0;i<6;i++) await page.click('#back');
  }
  const pilot = await download('#download');
  assert.equal(seen.size,64);
  assert.equal(pilot.responses.length,28);
  assert.equal(new Set(pilot.order).size,7);
  for(const item of pilot.responses) assert.equal(item.use,'QA only '+pilot.order.indexOf(item.set));
  console.log('Original G46 page, 64 images and 28 saved condition rows passed');
  for(const [id,n] of [['home',6],['turn',3],['s11',2]]) {
    await page.goto(url('observe.html'));
    await page.fill('[name=code]',first.code);
    await page.fill('[name=run]','1');
    for(const k of ['build','profile','weather','familiar']) await page.selectOption('[name='+k+']',{index:1});
    await page.selectOption('#route',id);
    for(const el of await page.locator('[name=outcome]').all()) await el.selectOption('Not attempted');
    await page.locator('[name=misses]').first().fill('0');
    await page.fill('[name=language]','QA only');
    const route = await download('.primary');
    assert.equal(route.legs.length,n);
    assert.equal(route.legs[0].misses,0);
    assert.equal(route.legs[0].hints,null);
    assert.equal(route.code,first.code);
    assert.equal(route.route,id);
    assert.equal(route.language,'QA only');
  }
  assert.deepEqual(errors,[]);
  console.log('Observer downloads passed. All browser inputs were disposable test values.');
}
(async()=>{
  const browser = await chromium.launch({executablePath:process.env.CHROME_BIN});
  try { await check(browser); } finally { await browser.close(); }
})().catch(error=>{ console.error(error); process.exitCode=1; });
