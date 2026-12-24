// TallBoy -- tests/weather.test.cjs
// Node test for the weather and AQI parsing in src/pkjs/index.js.
// It loads index.js in a vm sandbox with fake Pebble, geolocation and
// XMLHttpRequest objects, feeds it canned API responses, and checks which
// message keys are sent: missing fields are left out rather than sent as 0,
// and real zero values still go through. Later cases cover the start (a recent refresh is resent, not
// refetched), the age limit on the last known position, and range checks on saved slots. Run with:
// node tests/weather.test.cjs
const assert = require('node:assert/strict'), vm = require('node:vm');
const fs = require('node:fs');
const path = require('node:path');
const { test: runCase } = require('node:test');
const src = fs.readFileSync(path.join(__dirname, '../src/pkjs/index.js'), 'utf8');
// Runs fn (fetchEnvironment by default) against a fake XHR that answers every request (forecast and air quality)
// with the same payload and status, and returns the messages sent to the watch. Each parser ignores the other
// API's fields, so one payload tests one side. Pass status 'timeout' to have the request time out instead of answering.
// Every requested URL is pushed onto urls, if given.
function test(source, payload, status=200, fn='fetchEnvironment', urls=[]) {
  const messages=[];
  function XHR() { this.status=status; this.responseText=JSON.stringify(payload); }
  XHR.prototype.open=function(method, url){ urls.push(url); };
  XHR.prototype.send=function(){ if (status === 'timeout') this.ontimeout(); else this.onload(); };
  // A quiet console: the face logs every failure, which would clutter the test output.
  const quiet={log(){}, warn(){}, error(){}};
  const context={Pebble:{addEventListener(){},sendAppMessage(msg){messages.push(JSON.parse(JSON.stringify(msg)));}}, console:quiet, navigator:{geolocation:{getCurrentPosition(ok){ok({coords:{latitude:0,longitude:0}});}}}, XMLHttpRequest:XHR, require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
  vm.createContext(context); vm.runInContext(source,context); vm.runInContext(fn+'()',context);
  return messages;
}
runCase('weather omits missing fields and preserves real zeroes', () => {
  assert.deepEqual(test(src, {current: {temperature_2m: null, weather_code: 0, uv_index: null}}), []);
  assert.deepEqual(test(src, {current: {temperature_2m: 0, weather_code: 0, uv_index: 0}}),
    [{WeatherTempC: 0, WeatherTempF: 32, WeatherCode: 0, UvIndex: 0}]);
});
runCase('weather ignores failed HTTP response and invalid solar pair', () => {
  assert.deepEqual(test(src, {current: {uv_index: 5}}, 500), []);
  assert.deepEqual(test(src, {
    current: {temperature_2m: 1.49, weather_code: 0, uv_index: 3.2},
    daily: {sunrise: ['bad'], sunset: [null]}
  }), [{WeatherTempC: 1, WeatherTempF: 35, WeatherCode: 0, UvIndex: 3}]);
});
runCase('valid UV and solar can arrive without temperature', () => {
  assert.deepEqual(test(src, {
    current: {uv_index: 5},
    daily: {sunrise: ['2000-01-01T07:00:00Z'], sunset: ['2000-01-01T17:00:00Z']}
  }), [{UvIndex: 5, SunriseTime: 946710000, SunsetTime: 946746000}]);
});
runCase('AQI ignores invalid values and HTTP failures but preserves zero', () => {
  assert.deepEqual(test(src, {current: {us_aqi: null}}, 200, 'fetchEnvironment'), []);
  assert.deepEqual(test(src, {current: {us_aqi: 0}}, 200, 'fetchEnvironment'), [{AqiIndex: 0}]);
  assert.deepEqual(test(src, {current: {us_aqi: 5}}, 429, 'fetchEnvironment'), []);
});
runCase('weather asks for Unix times and reads them as given', () => {
  const urls=[];
  // 2000-01-01 07:00 and 17:00 UTC, then 2000-01-02 07:00 UTC, as plain seconds.
  assert.deepEqual(test(src, {
    current: {uv_index: 5},
    daily: {sunrise: [946710000, 946796400], sunset: [946746000]}
  }, 200, 'fetchEnvironment', urls), [{UvIndex: 5, SunriseTime: 946710000, SunsetTime: 946746000, SunriseTomorrow: 946796400}]);
  assert.match(urls[0], /timeformat=unixtime/);
});
runCase('solar is sent only as a coherent set', () => {
  // Sunset before sunrise: neither goes.
  assert.deepEqual(test(src, {current: {uv_index: 1}, daily: {sunrise: [946746000], sunset: [946710000]}}),
    [{UvIndex: 1}]);
  // Tomorrow's sunrise alone (today's missing): not sent.
  assert.deepEqual(test(src, {current: {uv_index: 1}, daily: {sunrise: [null, 946796400], sunset: [null]}}),
    [{UvIndex: 1}]);
  // Tomorrow's sunrise not after today's sunset: today's pair goes, tomorrow's is dropped.
  assert.deepEqual(test(src, {current: {uv_index: 1}, daily: {sunrise: [946710000, 946740000], sunset: [946746000]}}),
    [{UvIndex: 1, SunriseTime: 946710000, SunsetTime: 946746000}]);
});
runCase('forecast and AQI arrive as one message', () => {
  assert.deepEqual(test(src, {current: {temperature_2m: 10, weather_code: 1, us_aqi: 42}}),
    [{WeatherTempC: 10, WeatherTempF: 50, WeatherCode: 1, AqiIndex: 42}]);
});
runCase('a timed-out request sends nothing and does not throw', () => {
  assert.deepEqual(test(src, {current: {uv_index: 5}}, 'timeout'), []);
  assert.deepEqual(test(src, {current: {us_aqi: 5}}, 'timeout', 'fetchEnvironment'), []);
});
runCase('a failed location fix falls back to the last known position', () => {
  // One shared phone storage; the first run gets a fix, the second can't.
  const store={}, urls=[], localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
  const quiet={log(){}, warn(){}, error(){}};
  function run(geo) {
    const messages=[];
    function XHR() { this.status=200; this.responseText=JSON.stringify({current:{uv_index:2}}); }
    XHR.prototype.open=function(method, url){ urls.push(url); };
    XHR.prototype.send=function(){ this.onload(); };
    const context={Pebble:{addEventListener(){},sendAppMessage(msg){messages.push(msg);}}, console:quiet,
      navigator:{geolocation:{getCurrentPosition:geo}}, XMLHttpRequest:XHR, localStorage,
      require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
    vm.createContext(context); vm.runInContext(src,context); vm.runInContext('fetchEnvironment()',context);
    return messages.length;
  }
  // No fix and nothing remembered yet: nothing is fetched.
  assert.equal(run((ok, fail) => fail({message: 'no fix'})), 0);
  assert.equal(urls.length, 0);
  // A fix is remembered, rounded to about 1 km.
  assert.equal(run((ok) => ok({coords: {latitude: 40.71234, longitude: -74.00567}})), 1);
  // The next failed fix uses it.
  assert.equal(run((ok, fail) => fail(undefined)), 1);
  // Each refresh makes two requests (forecast, air quality): the third run's are urls[2] and urls[3].
  assert.match(urls[2], /latitude=40\.71&longitude=-74\.01/);
  assert.match(urls[3], /latitude=40\.71&longitude=-74\.01/);
});
runCase('an old last position is not used (round 2: TB-LUM2-02)', () => {
  const urls=[], quiet={log(){}, warn(){}, error(){}};
  // A fix from four hours ago, and one saved before positions carried a time: neither is used.
  for (const saved of [{lat: 40.71, lon: -74.01, at: Date.now() - 4 * 3600 * 1000}, {lat: 40.71, lon: -74.01}]) {
    const store={tallboy_last_position: JSON.stringify(saved)};
    const localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
    function XHR() { this.status=200; this.responseText='{}'; }
    XHR.prototype.open=function(method, url){ urls.push(url); };
    XHR.prototype.send=function(){ this.onload(); };
    const context={Pebble:{addEventListener(){},sendAppMessage(){}}, console:quiet, localStorage, XMLHttpRequest:XHR,
      navigator:{geolocation:{getCurrentPosition(ok, fail){ fail({message: 'no fix'}); }}},
      require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
    vm.createContext(context); vm.runInContext(src,context); vm.runInContext('fetchEnvironment()',context);
  }
  assert.equal(urls.length, 0);
});
runCase('a start soon after a refresh resends it instead of fetching (round 2: TB-CDU-04)', () => {
  const quiet={log(){}, warn(){}, error(){}};
  // Runs one start ('ready') with the given phone storage; returns the messages sent, the URLs fetched and the
  // delays of any timers the start set (none fire here).
  function start(store) {
    const messages=[], urls=[], timers=[];
    const localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
    function XHR() { this.status=200; this.responseText=JSON.stringify({current:{uv_index:4}}); }
    XHR.prototype.open=function(method, url){ urls.push(url); };
    XHR.prototype.send=function(){ this.onload(); };
    let ready=null;
    const context={Pebble:{addEventListener(name, fn){ if (name === 'ready') ready = fn; },
                           sendAppMessage(msg, ok){ messages.push(JSON.parse(JSON.stringify(msg))); if (ok) ok(); }},
      console:quiet, localStorage, XMLHttpRequest:XHR,
      setTimeout(fn, ms){ timers.push(ms); }, setInterval(fn, ms){ timers.push(ms); },
      navigator:{geolocation:{getCurrentPosition(ok){ ok({coords:{latitude:1,longitude:2}}); }}},
      require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
    vm.createContext(context); vm.runInContext(src,context); ready();
    return {messages, urls, timers};
  }
  const store={};
  // First start: nothing remembered, so it fetches, sends and remembers what it sent.
  let r = start(store);
  assert.equal(r.urls.length, 2);
  assert.deepEqual(r.messages.at(-1), {UvIndex: 4});
  // Ten minutes later: the same message again, no fetch, and the next refresh due in about twenty minutes.
  const last = JSON.parse(store.tallboy_last_weather); last.at -= 10 * 60 * 1000;
  store.tallboy_last_weather = JSON.stringify(last);
  r = start(store);
  assert.equal(r.urls.length, 0);
  assert.deepEqual(r.messages.at(-1), {UvIndex: 4});
  assert.ok(r.timers.length === 1 && r.timers[0] > 19 * 60 * 1000 && r.timers[0] <= 20 * 60 * 1000);
  // Forty minutes after the last refresh: a fresh fetch.
  last.at -= 30 * 60 * 1000; store.tallboy_last_weather = JSON.stringify(last);
  r = start(store);
  assert.equal(r.urls.length, 2);
});
runCase('an unknown saved slot ID takes the default instead of None (round 2: AR2-TAL-06)', () => {
  const store={}, localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
  const context={Pebble:{addEventListener(){},sendAppMessage(){}}, console:{log(){}}, localStorage,
    require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
  vm.createContext(context); vm.runInContext(src,context);
  const d = JSON.parse(vm.runInContext('JSON.stringify(defaultSettings())',context));
  // v: 3, so the main-plus-extra move (next case) leaves the combo alone and this checks only the bounds.
  store[vm.runInContext('STORAGE_KEY',context)] = JSON.stringify({v: 3, wide: [99, 35, -1], colLines: [64, 63]});
  const s = JSON.parse(vm.runInContext('JSON.stringify(loadSettings())',context));
  assert.equal(s.wide[0], d.wide[0]);       // 99: past the last ID
  assert.equal(s.wide[1], 35);              // the last ID is kept
  assert.equal(s.wide[2], d.wide[2]);       // negative
  assert.equal(s.colLines[0], d.colLines[0]);
  assert.equal(s.colLines[1], 63);
});
runCase('main plus extra: saved combos become a main value and an extra, and the extras reach the watch', () => {
  const store={}, sent=[], localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
  const context={Pebble:{addEventListener(){},sendAppMessage(m){ sent.push(m); },getActiveWatchInfo(){ return {platform:'emery'}; }},
    console:{log(){}}, localStorage, require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
  vm.createContext(context); vm.runInContext(src,context);
  // A v2 save: steps · pace, sunrise · sunset (stays one option), typical · pace, temp · UV.
  store[vm.runInContext('STORAGE_KEY',context)] = JSON.stringify({v: 2, wide: [35, 17, 19, 25, 0, 0]});
  const s = JSON.parse(vm.runInContext('JSON.stringify(loadSettings())',context));
  assert.deepEqual(s.wide,  [6, 17, 9, 4, 0, 0]);
  assert.deepEqual(s.wideX, [9, 0, 8, 22, 0, 0]);   // typical · pace keeps the pace as its main value
  vm.runInContext('sendSettings(loadSettings())',context);
  assert.deepEqual(Array.from(sent[0].CfgWideExtra), [9, 0, 8, 22, 0, 0]);
  // Two-way pairs: steps offers distance, and distance offers steps; weather is never an extra.
  const K = require(path.join(__dirname,'../src/pkjs/settings_kit.js'));
  assert.ok(K.extrasFor(6,'emery').some(o => o.v === 7) && K.extrasFor(7,'emery').some(o => o.v === 6));
  assert.ok(!K.extrasFor(22,'emery').some(o => o.v === 5));
  // A Classic watch keeps its combos (it draws no extras).
  const c2={...context, Pebble:{...context.Pebble, getActiveWatchInfo(){ return {platform:'aplite'}; }}};
  vm.createContext(c2); vm.runInContext(src,c2);
  const s2 = JSON.parse(vm.runInContext('JSON.stringify(loadSettings())',c2));
  assert.deepEqual(s2.wide, [35, 17, 19, 25, 0, 0]);
});
runCase('Info set to Off fetches nothing; turning it on fetches at once (round 2: TB-LUM2-01)', () => {
  const store={}, urls=[], handlers={};
  const localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
  function XHR() { this.status=200; this.responseText='{"current":{"uv_index":1}}'; }
  XHR.prototype.open=function(method, url){ urls.push(url); };
  XHR.prototype.send=function(){ this.onload(); };
  const context={Pebble:{addEventListener(n, fn){ handlers[n]=fn; }, sendAppMessage(){}}, console:{log(){}}, localStorage,
    XMLHttpRequest:XHR, setInterval(){}, setTimeout(){},
    navigator:{geolocation:{getCurrentPosition(ok){ ok({coords:{latitude:1,longitude:2}}); }}},
    require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
  vm.createContext(context); vm.runInContext(src,context);
  store[vm.runInContext('STORAGE_KEY',context)] = JSON.stringify({infoMode: 1});
  handlers.ready();
  assert.equal(urls.length, 0);
  handlers.webviewclosed({response: encodeURIComponent(JSON.stringify({infoMode: 3}))});
  assert.equal(urls.length, 2);
});
runCase('large wide lines: saved, read back and sent as CfgWideLarge; the settings page offers them where drawn', () => {
  const store={}, sent=[];
  const localStorage={getItem:(k)=>(k in store ? store[k] : null), setItem:(k,v)=>{store[k]=String(v);}};
  const context={Pebble:{addEventListener(){}, sendAppMessage(m){ sent.push(m); }}, console:{log(){}}, localStorage,
    require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
  vm.createContext(context); vm.runInContext(src,context);
  const key = vm.runInContext('STORAGE_KEY',context);
  const load = () => JSON.parse(vm.runInContext('JSON.stringify(loadSettings())',context));
  assert.equal(load().wideLarge, 0);                          // first run: small lines on both sides
  store[key] = JSON.stringify({wideLarge: 2}); assert.equal(load().wideLarge, 2);   // large below only
  store[key] = JSON.stringify({wideLarge: 7}); assert.equal(load().wideLarge, 3);   // only the two side bits
  vm.runInContext('sendSettings(loadSettings())',context);
  assert.equal(sent[0].CfgWideLarge, 3);
  // The page: a Small/Large switch per side on the watches that draw large lines (HAS_LARGE in src/main.c), and the
  // inline page script still parses.
  const config = require(path.join(__dirname, '../src/pkjs/config.js'));
  for (const [plat, has] of [['basalt', true], ['emery', true], ['gabbro', true], ['aplite', false], ['chalk', false]]) {
    const html = decodeURIComponent(config.buildUrl(load(), plat, false).replace(/^data:text\/html[^,]*,/, ''));
    assert.equal(html.includes('id="lg00"') && html.includes('id="lg10"'), has, plat);
    for (const m of html.matchAll(/<script>([\s\S]*?)<\/script>/g)) new Function(m[1]);
  }
});
