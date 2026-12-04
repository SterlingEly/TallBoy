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
function test(source, payload, status=200, fn='fetchWeather') {
  const messages=[];
  function XHR() { this.status=status; this.responseText=JSON.stringify(payload); }
  XHR.prototype.open=function(){};
  XHR.prototype.send=function(){ this.onload(); };
  const context={Pebble:{addEventListener(){},sendAppMessage(msg){messages.push(JSON.parse(JSON.stringify(msg)));}}, console, navigator:{geolocation:{getCurrentPosition(ok){ok({coords:{latitude:0,longitude:0}});}}}, XMLHttpRequest:XHR, require:(m)=>require(path.join(__dirname,'../src/pkjs',m))};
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
  assert.deepEqual(test(src, {current: {us_aqi: null}}, 200, 'fetchAqi'), []);
  assert.deepEqual(test(src, {current: {us_aqi: 0}}, 200, 'fetchAqi'), [{AqiIndex: 0}]);
  assert.deepEqual(test(src, {current: {us_aqi: 5}}, 429, 'fetchAqi'), []);
});
