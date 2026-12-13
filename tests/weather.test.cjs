// TallBoy -- tests/weather.test.cjs
// Node test for the weather and AQI parsing in src/pkjs/index.js.
// It loads index.js in a vm sandbox with fake Pebble, geolocation and
// XMLHttpRequest objects, feeds it canned API responses, and checks which
// message keys are sent: missing fields are left out rather than sent as 0,
// and real zero values still go through. Run with: node tests/weather.test.cjs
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
