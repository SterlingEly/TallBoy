// ============================================================
// Live preview for the settings page (2026-12-24, preview builds only)
//
// The settings page shows the face as the watch will draw it, and redraws it as the settings change. It doesn't
// redo TallBoy's layout in JavaScript: the face's own src/main.c is built for the browser (WebAssembly), with a small
// stand-in for the parts of the Pebble SDK it calls (tools/preview/shim.c), and the settings reach it through the
// face's own settings handler, the same way the phone sends them. So a layout change on the watch shows in the
// preview at the next build, with nothing to keep in step by hand. tools/preview/README.md says how to rebuild
// preview_faces.js, which holds one build per supported watch (base64) and the message key numbers.
//
// The sample data is fixed (10:08 on Wed, Sep 30; 6,234 steps; 72 F) and labelled on the page.
// Sterling, 2026-12-24: "I'd love to see the live preview". This first version is a test of whether the Pebble app's
// settings page can load it: only Time 2 and Round 2 carry a build, to keep the page small.
// ============================================================

var FACES = require('./preview_faces');

// The page parts for one watch, or null where there is no build for it (the page then shows no preview).
//   platform: the SDK platform name
// Returns { html, css, script }: html goes at the top of the page body, script at the end of the page script,
// after the page's own functions (it uses collect(), rad(), sel() and COLORS from there).
function previewParts(platform) {
  var face = FACES.builds[platform];
  if (!face) return null;
  var round = face.round ? 1 : 0;
  var html = '<div id="pvw"><div id="pvb"><canvas id="pv" width="' + face.w + '" height="' + face.h + '"></canvas></div>'
           + '<span class="note" id="pvn">Preview with sample data.</span></div>';
  // Sticky at the top, so the face stays in view while the settings below it change.
  var css = '#pvw{position:sticky;top:0;z-index:5;background:#808080;padding:8px 0 4px;margin:0 -16px 12px;text-align:center}'
          + '#pvb{display:inline-block;line-height:0}#pv{image-rendering:pixelated;image-rendering:crisp-edges}'
          + '#pvn{display:block;color:#222;margin:4px 0 0}';
  var script = ''
    + 'var PV_W=' + face.w + ',PV_H=' + face.h + ',PV_ROUND=' + round + ',PV_KEYS=' + JSON.stringify(FACES.keys) + ';'
    + 'var PV_WASM="' + face.wasm + '";'
    // Sample data: a typical mid-morning, the same as the face's QA base scenario.
    + 'var PV_DATA={when:[2026,9,30,10,8],steps:6234,expected:5400,typical_day:10850,distance_m:4870,cal_active:412,'
    +   'cal_resting:1380,hr:72,sleep_s:25920,temp_f:72,temp_c:22,wcode:2,uv:6,aqi:42,sunrise:[6,52],sunset:[18,41],battery:60};'
    + 'var pvX=null,pvBusy=false,pvAgain=false;'
    + 'function pvEpoch(y,mo,d,h,mi){return Date.UTC(y,mo-1,d,h,mi)/1000;}'
    // Boots the face once: the clock, health and battery, then the weather and sun times as the phone would send them.
    + 'function pvBoot(x){var d=PV_DATA,w=d.when;x.sh_set_time(pvEpoch(w[0],w[1],w[2],w[3],w[4]));'
    +   'x.sh_set_health(0,d.steps);x.sh_set_health(2,d.distance_m);x.sh_set_health(6,d.cal_active);x.sh_set_health(5,d.cal_resting);'
    +   'x.sh_set_health(7,d.hr);x.sh_set_health(3,d.sleep_s);x.sh_set_typical(d.expected,d.typical_day);x.sh_set_battery(d.battery);'
    +   'x.sh_boot();var day=pvEpoch(w[0],w[1],w[2],0,0),K=PV_KEYS;x.sh_dict_clear();'
    +   'x.sh_dict_int(K.WeatherTempF,d.temp_f);x.sh_dict_int(K.WeatherTempC,d.temp_c);x.sh_dict_int(K.WeatherCode,d.wcode);'
    +   'x.sh_dict_int(K.UvIndex,d.uv);x.sh_dict_int(K.AqiIndex,d.aqi);'
    +   'x.sh_dict_int(K.SunriseTime,day+d.sunrise[0]*3600+d.sunrise[1]*60);x.sh_dict_int(K.SunsetTime,day+d.sunset[0]*3600+d.sunset[1]*60);'
    +   'x.sh_dict_int(K.SunriseTomorrow,day+86400+d.sunrise[0]*3600+d.sunrise[1]*60);x.sh_dict_send();}'
    // A byte array into the face's dictionary (line colors, extras).
    + 'function pvBytes(x,key,a){var b=new Uint8Array(x.memory.buffer,x.sh_bytes_ptr(),16);for(var i=0;i<a.length&&i<16;i++)b[i]=a[i]||0;'
    +   'x.sh_dict_bytes(key,x.sh_bytes_ptr(),Math.min(a.length,16));}'
    // Sends the page's current settings (collect(), the same object Save returns) the way index.js sends them. The
    // info is shown whenever it is on at all (Shake and 1 min show it after a shake), so the lines can be seen.
    + 'function pvSend(x){var o=collect(),K=PV_KEYS,i;x.sh_dict_clear();'
    +   'x.sh_dict_int(K.CfgInfoMode,o.infoMode===1?1:2);x.sh_dict_int(K.CfgInfoLayout,o.infoMode===0?0:o.infoLayout);'
    +   'x.sh_dict_int(K.CfgTempUnit,o.tempUnit);x.sh_dict_int(K.CfgDistUnit,o.distUnit);x.sh_dict_int(K.CfgLeadingZero,o.leadingZero);'
    +   'x.sh_dict_int(K.CfgWideLarge,o.wideLarge||0);x.sh_dict_int(K.CfgColorMode,o.colorMode);'
    +   'var c={CfgColorBg:"colBg",CfgColorDigH:"colDigH",CfgColorDigM:"colDigM",CfgColorColon:"colColon",CfgColorShadow:"colShadow",'
    +   'CfgColorShColon:"colShColon",CfgColorShM:"colShM"};for(var k in c)if(o[c[k]]!==undefined)x.sh_dict_int(K[k],o[c[k]]);'
    +   'for(i=0;i<6;i++)x.sh_dict_int(K.CfgWide1+i,o.wide[i]);for(i=0;i<8;i++)x.sh_dict_int(K.CfgStack1+i,o.stack[i]);'
    +   'x.sh_dict_send();x.sh_dict_clear();pvBytes(x,K.CfgWideExtra,o.wideX||[]);x.sh_dict_send();'
    +   'x.sh_dict_clear();pvBytes(x,K.CfgColorLines,o.colLines||[]);x.sh_dict_send();}'
    // Draws the face's framebuffer (one GColor8 byte a pixel: 2 bits each of alpha, red, green, blue) on the canvas,
    // with grey outside the circle on a round watch.
    + 'function pvPaint(x){var fb=new Uint8Array(x.memory.buffer,x.sh_fb_ptr(),PV_W*PV_H),cv=document.getElementById("pv"),'
    +   'g=cv.getContext("2d"),img=g.createImageData(PV_W,PV_H),L=[0,85,170,255],r2=(PV_W/2)*(PV_W/2);'
    +   'for(var i=0;i<fb.length;i++){var v=fb[i],r=L[(v>>4)&3],gg=L[(v>>2)&3],b=L[v&3];'
    +   'if(PV_ROUND){var dx=i%PV_W+0.5-PV_W/2,dy=Math.floor(i/PV_W)+0.5-PV_H/2;if(dx*dx+dy*dy>r2){r=gg=b=128;}}'
    +   'img.data[i*4]=r;img.data[i*4+1]=gg;img.data[i*4+2]=b;img.data[i*4+3]=255;}g.putImageData(img,0,0);}'
    // Redraws: the settings go in, any animation they start runs to its end in simulated time, then one frame.
    + 'function pv(){if(!pvX){return;}if(pvBusy){pvAgain=true;return;}pvBusy=true;'
    +   'try{pvSend(pvX);for(var i=0;i<40&&pvX.sh_advance(500)>0;i++);pvX.sh_draw();pvPaint(pvX);}catch(e){pvFail(e);}'
    +   'pvBusy=false;if(pvAgain){pvAgain=false;pv();}}'
    + 'function pvFail(e){var n=document.getElementById("pvn");if(n)n.textContent="The preview can\'t run here ("+(e&&e.message?e.message:e)+").";'
    +   'var b=document.getElementById("pvb");if(b)b.style.display="none";}'
    // Start: decode the build, then redraw on every change. Color picks call onColors(), so the preview wraps it.
    + '(function(){if(typeof WebAssembly!=="object"){pvFail("no WebAssembly on this phone");return;}'
    +   'var s=atob(PV_WASM),u=new Uint8Array(s.length);for(var i=0;i<s.length;i++)u[i]=s.charCodeAt(i);'
    +   'WebAssembly.instantiate(u,{}).then(function(r){pvX=r.instance.exports;pvBoot(pvX);pv();},pvFail);'
    +   'document.addEventListener("change",function(){setTimeout(pv,0);});'
    +   'var oc=window.onColors;window.onColors=function(){if(oc)oc();pv();};})();';
  return { html: html, css: css, script: script };
}

module.exports = { previewParts: previewParts };
