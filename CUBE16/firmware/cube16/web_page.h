#pragma once
#include <pgmspace.h>
static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width"><title>CUBE16</title>
<style>body{font:16px system-ui;background:#0b1420;color:#e6edf5;max-width:640px;margin:auto;padding:16px}button,input,textarea{font:inherit;color:inherit;background:#16283d;border:1px solid #2d4a6b;border-radius:8px;padding:8px 12px;margin:3px 0}textarea{width:100%;box-sizing:border-box;height:220px;font:14px ui-monospace,monospace}button{cursor:pointer}p{color:#9fb4cb}#e{color:#ff9d8a}</style>
<h1>CUBE16</h1><h2>Effects</h2><div id=fx></div>
<h2>Text</h2><input id=tx maxlength=60 value="HELLO"> <button onclick="set('text',tx.value)">Show</button>
<h2>Brightness</h2><input type=range max=255 value=255 onchange="set('brightness',this.value)" style="width:100%">
<h2>Your pattern</h2><p>Return 0 to 1 for the LED at x, y, z (0-15) at time t in seconds. z = 0 is the bottom. All Math functions work without the Math prefix, plus hash(a, b) and text("HELLO", x, y, z, t).</p>
<textarea id=code spellcheck=false>const h = 7.5 + 5*sin(hypot(x-7.5, y-7.5)*0.55 - t*3);
return max(0, 1 - abs(z-h)*0.8);</textarea>
<button onclick=run()>Run on cube</button> <button onclick=stop()>Stop</button> <span id=e></span>
<script>
const hash = (a, b = 0) => { const s = Math.sin(a * 127.1 + b * 311.7) * 43758.5453; return s - Math.floor(s); };
const FONT = '000000000000005f00000007000700147f147f14242a7f2a12231308646236495620500008070300001c2241000041221c002a1c7f1c2a08083e080800807030000808080808000060600020100804023e5149453e00427f400072494949462141494d331814127f1027454545393c4a49493141211109073649494936464949291e0000140000004034000000081422411414141414004122140802015909063e415d594e7c1211127c7f494949363e414141227f4141413e7f494949417f090909013e414151737f0808087f00417f41002040413f017f081422417f404040407f021c027f7f0408107f3e4141413e7f090909063e4151215e7f09192946264949493203017f01033f4040403f1f2040201f3f4038403f631408146303047804036159494d43';
const text = (s, x, y, z, t) => {
  const n = s.length * 12, c = Math.floor(t * 11) % (n + 16) + x - 16;
  if (c < 0 || c >= n || y < 6 || y > 8 || z < 1 || z > 14) return 0;
  let ch = s.toUpperCase().charCodeAt(Math.floor(c / 12)) - 32, k = c % 12 >> 1;
  if (ch < 0 || ch > 58) ch = 0;
  return k < 5 && parseInt(FONT.substr(ch * 10 + k * 2, 2), 16) >> (14 - z >> 1) & 1 ? (y == 8 ? 1 : 0.35) : 0;
};
const set=(k,v)=>fetch('/set?'+k+'='+encodeURIComponent(v));let live=0;
fetch('/effects').then(r=>r.json()).then(a=>a.forEach((n,i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>{live=0;set('effect',i)};fx.append(b,' ')}));
function stop(){live=0}
async function run(){const id=++live||1;live=id;e.textContent='';let f;try{f=new Function('hash','text','x','y','z','t','with(Math){'+code.value+'\n}').bind(null,hash,text)}catch(q){e.textContent=q.message;return}
const t0=performance.now();while(live===id){const t=(performance.now()-t0)/1000,a=new Array(4096);let i=0;
try{for(let z=0;z<16;z++)for(let y=0;y<16;y++)for(let x=0;x<16;x++)a[i++]=String.fromCharCode(48+Math.max(0,Math.min(63,Math.round((+f(x,y,z,t)||0)*63))))}catch(q){e.textContent=q.message;live=0;return}
try{await fetch('/frame',{method:'POST',headers:{'Content-Type':'text/plain'},body:a.join('')})}catch(q){await new Promise(r=>setTimeout(r,300))}}}
</script>)HTML";
