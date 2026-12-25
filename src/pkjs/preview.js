// ============================================================
// Live preview for the settings page (2026-12-24)
//
// The settings page shows the face as the watch will draw it, and redraws it as the settings change. It doesn't
// redo the face's layout in JavaScript: the face's own C source is built for the browser (WebAssembly), with a small
// stand-in for the parts of the Pebble SDK it calls (tools/preview/shim.c), and the settings reach it through the
// face's own inbox handler, as the message index.js would send (message.js, copied into the page as source). So a
// layout change on the watch shows in the preview at the next build, with nothing to keep in step by hand.
// tools/preview/README.md says how to rebuild preview_faces.js, which holds one build per watch (base64) and the
// message key numbers. This file is the same in every face's repo; message.js and preview_faces.js are each face's.
//
// Sterling, 2026-12-24: "I'd love to see the live preview"; on the phone, "Wow, the live configurator is awesome!";
// then "we should roll out live config to all faces". The sample data is fixed (8:40 on Wed, Sep 30; 6,234 steps;
// 72 F) and labelled on the page.
// ============================================================

var FACES = require('./preview_faces');
var Msg = require('./message');

// The page parts for one watch, or null where there is no build for it (the page then shows no preview).
//   platform: the SDK platform name
// Returns { html, css, script }: html goes at the top of the page body, css into the page's style, and script at
// the end of the page script, after the page's own functions (it calls collect(), which returns what Save sends,
// and wraps onColors() where the page has one).
function previewParts(platform) {
  var face = FACES.builds[platform];
  if (!face) return null;
  var round = face.round ? 1 : 0;
  // The button at its bottom left switches between 1:1 pixels and half size (Sterling, 2026-12-24: "a lil button
  // on bottom left to swap between 1:1 pixels and a smaller size", "1:1 pixels vs either half size and/or a fixed
  // (smaller) height").
  var html = '<div id="pvw"><div id="pvb"><canvas id="pv" width="' + face.w + '" height="' + face.h + '"></canvas></div>'
           + '<button type="button" id="pvz" onclick="pvZoom()" aria-label="Preview size">Half size</button></div>'
           + '<span class="note" id="pvn">Preview with sample data.</span>';
  // Pinned at the top, so the face stays in view while the settings below it change. It takes as little room as it
  // can: no padding, on black, with its note below it rather than inside (Sterling, 2026-12-24: "zero internal
  // margin/padding and move disclaimer out of pinned box", "black background on pinned box").
  var css = '#pvw{position:sticky;top:0;z-index:5;background:#000;padding:0;margin:0 -16px;text-align:center;line-height:0}'
          + '#pvb{display:inline-block}#pv{image-rendering:pixelated;image-rendering:crisp-edges}'
          + '#pvn{display:block;text-align:center;padding:4px 0 0}'
          // Half size, smoothed: dropping every other pixel would garble the text. The box is half as tall too.
          + '#pvw.sm #pv{width:' + Math.round(face.w / 2) + 'px;height:' + Math.round(face.h / 2) + 'px;image-rendering:auto}'
          + '#pvz{position:absolute;left:6px;bottom:6px;margin:0;width:auto;padding:3px 8px;font-size:11px;line-height:1.2;'
          +   'background:#222;color:#aaa;border:1px solid #444;border-radius:6px}';
  var script = ''
    + 'var PV_W=' + face.w + ',PV_H=' + face.h + ',PV_ROUND=' + round + ',PV_KEYS=' + JSON.stringify(FACES.keys) + ';'
    + 'var PV_WASM="' + face.wasm + '",PV_GZ=' + (face.gz ? 1 : 0) + ';'
    // The face's own settings-to-message functions (message.js), as source.
    + 'var pvSettingsMessage=' + Msg.settingsMessage.toString() + ';'
    + 'var pvPreviewMessage=' + Msg.previewMessage.toString() + ';'
    // Sample data: a typical morning. The weather goes in as the phone would send it, to the keys this face has.
    // Clear (weather code 0) so the Weather line's longest form, "72 F, clear", is short enough to show where a line
    // has room and drop to "72 F" where it hasn't, as on the watch; "partly cloudy" never fit a stacked line, so
    // Weather looked the same as Temperature there (Sterling, 2026-12-25: "Can the live preview use the same
    // truncation rules as the face?").
    + 'var PV_DATA={when:[2026,9,30,8,40],steps:6234,expected:5400,typical_day:10850,distance_m:4870,cal_active:412,'
    +   'cal_resting:1380,hr:72,sleep_s:25920,battery:60};'
    + 'var pvX=null,pvBusy=false,pvAgain=false;'
    + 'function pvEpoch(y,mo,d,h,mi){return Date.UTC(y,mo-1,d,h,mi)/1000;}'
    // One message into the face's inbox: numbers and true/false as integers, an array as a byte array. The SDK
    // stand-in holds one byte array at a time, so each array goes in a message of its own after the rest.
    + 'function pvDeliver(x,m){var K=PV_KEYS,arrs=[],k;x.sh_dict_clear();'
    +   'for(k in m){if(!(k in K)||m[k]===undefined||m[k]===null)continue;var v=m[k];'
    +   'if(Object.prototype.toString.call(v)==="[object Array]")arrs.push(k);'
    +   'else x.sh_dict_int(K[k],typeof v==="boolean"?(v?1:0):(v|0));}'
    +   'x.sh_dict_send();'
    +   'for(var i=0;i<arrs.length;i++){var a=m[arrs[i]],b=new Uint8Array(x.memory.buffer,x.sh_bytes_ptr(),16),n=Math.min(a.length,16);'
    +   'for(var j=0;j<n;j++)b[j]=a[j]||0;x.sh_dict_clear();x.sh_dict_bytes(K[arrs[i]],x.sh_bytes_ptr(),n);x.sh_dict_send();}}'
    // Boots the face once: the clock, health and battery, then the weather and sun times.
    + 'function pvBoot(x){var d=PV_DATA,w=d.when;x.sh_set_time(pvEpoch(w[0],w[1],w[2],w[3],w[4]));'
    +   'if(x.sh_set_health){x.sh_set_health(0,d.steps);x.sh_set_health(2,d.distance_m);x.sh_set_health(6,d.cal_active);'
    +   'x.sh_set_health(5,d.cal_resting);x.sh_set_health(7,d.hr);x.sh_set_health(3,d.sleep_s);x.sh_set_typical(d.expected,d.typical_day);}'
    +   'x.sh_set_battery(d.battery);x.sh_boot();var day=pvEpoch(w[0],w[1],w[2],0,0);'
    +   'pvDeliver(x,{WeatherTempF:72,WeatherTempC:22,WeatherCode:0,UvIndex:6,AqiIndex:42,SunriseTime:day+6*3600+52*60,'
    +   'SunsetTime:day+18*3600+41*60,SunriseTomorrow:day+86400+6*3600+53*60});}'
    // Draws the face's framebuffer (one GColor8 byte a pixel: 2 bits each of alpha, red, green, blue) on the canvas.
    // On a round watch the corners outside the circle are left clear, so the black behind them shows, as the bezel.
    + 'function pvPaint(x){var fb=new Uint8Array(x.memory.buffer,x.sh_fb_ptr(),PV_W*PV_H),cv=document.getElementById("pv"),'
    +   'g=cv.getContext("2d"),img=g.createImageData(PV_W,PV_H),L=[0,85,170,255],r2=(PV_W/2)*(PV_W/2);'
    +   'for(var i=0;i<fb.length;i++){var v=fb[i],r=L[(v>>4)&3],gg=L[(v>>2)&3],b=L[v&3];'
    +   'var out=false;if(PV_ROUND){var dx=i%PV_W+0.5-PV_W/2,dy=Math.floor(i/PV_W)+0.5-PV_H/2;out=dx*dx+dy*dy>r2;}'
    +   'img.data[i*4]=r;img.data[i*4+1]=gg;img.data[i*4+2]=b;img.data[i*4+3]=out?0:255;}g.putImageData(img,0,0);}'
    // Redraws: the page's settings go in, any animation they start runs to its end in simulated time, then a frame.
    + 'function pv(){if(!pvX){return;}if(pvBusy){pvAgain=true;return;}pvBusy=true;'
    +   'try{pvDeliver(pvX,pvPreviewMessage(pvSettingsMessage(collect())));for(var i=0;i<40&&pvX.sh_advance(500)>0;i++);'
    +   'pvX.sh_draw();pvPaint(pvX);}catch(e){pvFail(e);}'
    +   'pvBusy=false;if(pvAgain){pvAgain=false;pv();}}'
    // The size button; the choice is kept for next time where the page may store it.
    + 'function pvZoom(set){var w=document.getElementById("pvw"),sm=set===undefined?!w.classList.contains("sm"):set;'
    +   'w.classList.toggle("sm",sm);document.getElementById("pvz").textContent=sm?"1:1":"Half size";'
    +   'if(set===undefined){try{localStorage.setItem("pvSmall",sm?"1":"0");}catch(e){}}}'
    + 'try{if(localStorage.getItem("pvSmall")==="1")pvZoom(true);}catch(e){}'
    + 'function pvFail(e){var n=document.getElementById("pvn");if(n)n.textContent="The preview can\'t run here ("+(e&&e.message?e.message:e)+").";'
    +   'var b=document.getElementById("pvb");if(b)b.style.display="none";b=document.getElementById("pvz");if(b)b.style.display="none";}'
    // Start: decode the build (base64, then gzip, which the browser undoes), then redraw on every change. Color
    // picks call onColors(), so the preview wraps it.
    + '(function(){if(typeof WebAssembly!=="object"){pvFail("no WebAssembly on this phone");return;}'
    +   'var s=atob(PV_WASM),u=new Uint8Array(s.length);for(var i=0;i<s.length;i++)u[i]=s.charCodeAt(i);'
    +   'var bytes;if(!PV_GZ)bytes=Promise.resolve(u);'
    +   'else if(typeof DecompressionStream!=="function"){pvFail("this phone\'s browser is too old for it");return;}'
    +   'else bytes=new Response(new Blob([u]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer();'
    +   'bytes.then(function(b){return WebAssembly.instantiate(b,{});}).then(function(r){pvX=r.instance.exports;pvBoot(pvX);pv();},pvFail);'
    +   'document.addEventListener("change",function(){setTimeout(pv,0);});'
    +   'var oc=window.onColors;window.onColors=function(){if(oc)oc();pv();};})();';
  return { html: html, css: css, script: script };
}

module.exports = { previewParts: previewParts };
