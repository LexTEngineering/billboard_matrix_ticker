#pragma once
#include <Arduino.h>

static const char WEB_CONFIG_PAGE[] PROGMEM = R"HTML(
  <!doctype html>
    <html lang="en">
      <head>
        <meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
          <title>Billboard Setup</title>
            <style>
              :root{color-scheme:dark;font-family:system-ui,sans-serif;background:#13111c;color:#efeff7}
body{box-sizing:border-box;width:100%;max-width:560px;margin:0 auto;padding:24px 22px 112px}
#pageContent{transition:opacity .4s ease,filter .4s ease}
#pageContent.exitAccepted,#exit.exitAccepted{opacity:.5;filter:grayscale(.55);pointer-events:none;user-select:none}
h1{font-size:1.55rem;margin-bottom:4px}
label{display:block;font-weight:600;margin:26px 0 12px}
input,select,textarea{box-sizing:border-box;width:100%;padding:14px;border:1px solid #504c65;border-radius:10px;background:#201d30;color:#efeff7;font:inherit}
textarea{min-height:7em;line-height:1.4;resize:vertical}
input[type=range]{height:44px;padding:0;border:0;background:transparent;touch-action:pan-y}
input[type=range]::-webkit-slider-runnable-track{height:8px;border-radius:8px;background:#4c4861}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:28px;height:28px;margin-top:-10px;border:0;border-radius:50%;background:#fff}
input[type=range]::-moz-range-track{height:8px;border-radius:8px;background:#4c4861}
input[type=range]::-moz-range-thumb{width:28px;height:28px;border:0;border-radius:50%;background:#fff}
.rangeRow{display:flex;align-items:center;gap:14px;min-height:48px}.rangeRow input{flex:1}.rangeRow output{min-width:2.5em;text-align:right}
.colorControls{display:grid;grid-template-columns:64px minmax(0,1fr);gap:12px;align-items:center}
#customColor{width:64px;height:48px;padding:4px;cursor:pointer;touch-action:manipulation}
#customHex{min-width:0;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;letter-spacing:.04em;text-transform:uppercase}
@media(max-width:360px){body{padding-left:18px;padding-right:18px}.colorControls{grid-template-columns:56px minmax(0,1fr);gap:9px}#customColor{width:56px}}
button{border:0;border-radius:10px;padding:14px 16px;font:inherit;font-weight:700;cursor:pointer}
.primary{width:100%;margin-top:28px;background:#9cd116;color:#20240e}
.exit{width:100%;margin-top:26px;background:#af440f;color:#fff;touch-action:manipulation;-webkit-user-select:none;user-select:none}
#status{box-sizing:border-box;min-height:72px;display:flex;align-items:center;justify-content:center;padding:14px 12px;margin:10px 0 0;border:1px solid #728f21;border-radius:14px;color:#9cd116;text-align:center}
.ok{color:#9cd116!important}.bad{color:#ff8989!important}
</style></head><body>
  <div id="pageContent">
  <h1>Billboard Setup</h1>
    <form id="settings">
      <label for="message">Message</label><textarea id="message" name="message" rows="4" maxlength="512" required></textarea>
        <label for="color">Color</label><select id="color" name="color"><option>RAINBOW</option><option>RANDOM</option><option>REDS</option><option>GREENS</option><option>BLUES</option><option value="CUSTOM">Custom color…</option></select>
          <div id="customWrap" hidden>
            <label for="customColor">Custom color</label>
              <div class="colorControls">
                <input id="customColor" type="color" value="#84ff84" aria-label="Open color picker">
                  <input id="customHex" type="text" value="#84FF84" maxlength="7" inputmode="text" autocapitalize="characters" spellcheck="false" autocomplete="off" aria-label="Hex color value" placeholder="#84FF84">
                    </div>
                        </div>
                          <label for="speed">Scroll speed</label><div class="rangeRow"><input id="speed" name="speed" type="range" min="1" max="10"><output id="speedValue"></output></div>
                            <label for="brightness">Brightness</label><div class="rangeRow"><input id="brightness" name="brightness" type="range" min="0" max="100"><output id="brightnessValue"></output></div>
                              <label for="fontId">Font</label>
                                <select id="fontId" name="fontId">
                                  <option value="1">1 - PicopixelLex.h</option>
                                  <option value="2">2 - lexdigital_6pT.h</option>
                                  <option value="3">3 - TeachersPet_7px.h</option>
                                  <option value="4">4 - Org_01_mod.h</option>
                                  <option value="5">5 - FixedBold_8px.h</option>
                                  <option value="6">6 - FixedV01_8px.h</option>
                                  <option value="7">7 - FixedV03_8px.h</option>
                                  <option value="8">8 - Kharon4aBold_5px.h</option>
                                  <option value="9">9 - Kharon4aV01_5px.h</option>
                                  <option value="10">10 - SwfitSlmFw_7px.h</option>
                                  <option value="11">11 - SwfitSlmFw_8px.h</option>
                                  <option value="12">12 - SwfitV01_7px.h</option>
                                  <option value="13">13 - SwfitV01_8px.h</option>
                                  <option value="14">14 - SwfitV02_7px.h</option>
                                  <option value="15">15 - SwfitV02_8px.h</option>    
                                  <option value="16">16 - TeachersPetBold_7px.h</option>
                                </select>
                                      
                                <label for="matrixRotation">Matrix rotation</label>
                                <select id="matrixRotation" name="matrixRotation">
                                  <option value="2">0</option>
                                  <option value="3">1</option>
                                  <option value="0">2</option>
                                  <option value="1">3</option>
                                </select>

                                <button class="primary" type="submit">Apply changes</button>
                                  </form>
  </div>
  <div id="status" role="status" aria-live="polite">Loading current settings…</div>
  <button class="exit" id="exit">Exit and disconnect</button>
                                        <script>
                                          const $=id=>document.getElementById(id), form=$('settings'), status=$('status');
function message(text,kind=''){status.textContent=text;status.className=kind;}
function showDisconnectState(text,kind='ok'){
  const exitButton=$('exit');
  $('pageContent').classList.add('exitAccepted');
  exitButton.classList.add('exitAccepted');
  exitButton.disabled=true;
  message(text,kind);
}
const isHexColor=value=>/^#[0-9a-fA-F]{6}$/.test(value);
function setCustomColor(value){
  const normalized=value.toUpperCase();
  $('customHex').value=normalized;
  if(isHexColor(value))$('customColor').value=value;
}
function setColor(value){
  if(value.startsWith('#')){
    $('color').value='CUSTOM';
    $('customWrap').hidden=false;
    setCustomColor(value);
  }else{
    $('color').value=value;
    $('customWrap').hidden=true;
  }
}
$('color').addEventListener('change',()=>{
  $('customWrap').hidden=$('color').value!=='CUSTOM';
});
$('customColor').addEventListener('input',()=>{
  $('customHex').value=$('customColor').value.toUpperCase();
});
$('customHex').addEventListener('input',()=>{
  const value=$('customHex').value.trim();
  if(isHexColor(value))$('customColor').value=value;
});
['speed','brightness'].forEach(id=>$(id).addEventListener('input',()=>$(id+'Value').value=$(id).value));
async function loadSettings(){try{const r=await fetch('/api/settings',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);const s=await r.json();$('message').value=s.message;setColor(s.color);$('speed').value=s.speed;$('brightness').value=s.brightness;$('fontId').value=s.fontId;$('matrixRotation').value=s.matrixRotation;$('speedValue').value=s.speed;$('brightnessValue').value=s.brightness;message('Current settings loaded.','ok');}catch(e){message('Could not load settings: '+e.message,'bad');}}
form.addEventListener('submit',async e=>{
  e.preventDefault();
  let color=$('color').value;
  if(color==='CUSTOM'){
    color=$('customHex').value.trim();
    if(!isHexColor(color)){
      message('Enter a valid hex color in #RRGGBB format.','bad');
      $('customHex').focus();
      return;
    }
    color=color.toUpperCase();
  }
  const data=new URLSearchParams({message:$('message').value,color,speed:$('speed').value,brightness:$('brightness').value,fontId:$('fontId').value,matrixRotation:$('matrixRotation').value});
  message('Applying settings…');
  try{
    const r=await fetch('/api/apply',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:data});
    const j=await r.json();
    if(!r.ok)throw Error(j.message||('HTTP '+r.status));
    message('Applied and saved. Keep adjusting or exit when finished.','ok');
  }catch(err){message('Apply failed: '+err.message,'bad');}
});
$('exit').addEventListener('click',async()=>{
  const exitButton=$('exit');
  if(exitButton.disabled||!confirm('Disconnect from the billboard setup network?'))return;

  exitButton.disabled=true;
  exitButton.textContent='Disconnecting…';
  message('Disconnecting…');

  const controller=new AbortController();
  const timeoutId=setTimeout(()=>controller.abort(),5000);

  try{
    const r=await fetch('/api/exit',{method:'POST',signal:controller.signal});
    if(!r.ok)throw Error('HTTP '+r.status);
    showDisconnectState('Exit accepted. You can close this page now.','ok');
  }catch(e){
    const detail=e.name==='AbortError'?'Request timed out.':e.message;
    message('Could not request exit: '+detail+' You can try again.','bad');
    exitButton.disabled=false;
    exitButton.textContent='Exit and disconnect';
  }finally{
    clearTimeout(timeoutId);
  }
});
const heartbeat=setInterval(async()=>{
  try{
    const r=await fetch('/api/heartbeat',{cache:'no-store'});
    if(!r.ok)throw Error('HTTP '+r.status);
  }catch(e){
    clearInterval(heartbeat);
    showDisconnectState('Connection lost. The billboard will leave setup mode automatically.','bad');
  }
},10000);
window.addEventListener('offline',()=>{
  clearInterval(heartbeat);
  showDisconnectState('Connection lost. The billboard will leave setup mode automatically.','bad');
});
loadSettings();
</script></body></html>
  )HTML";
