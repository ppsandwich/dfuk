import '@fontsource/dm-sans/latin-400.css';
import '@fontsource/dm-sans/latin-500.css';
import '@fontsource/dm-sans/latin-600.css';
import '@fontsource/fraunces/latin-400.css';
import '@fontsource/fraunces/latin-400-italic.css';
import './style.css';
import {loadRelease, type Release} from './lib/release';
import {installFirmware} from './lib/flasher';

document.querySelector<HTMLDivElement>('#app')!.innerHTML=`
  <a class="skip" href="#installer">Skip to installer</a>
  <header class="masthead"><a class="wordmark" href="#" aria-label="DFUk home">DFU<span>k</span><i></i></a>
    <nav aria-label="Main"><a href="#how">How it works</a><a href="#hardware">Hardware</a><a href="#installer" class="nav-install">Install firmware <span aria-hidden="true">↗</span></a></nav></header>
  <main>
    <section class="hero" aria-labelledby="title">
      <div class="hero-copy"><p class="eyebrow"><span class="dot"></span> A workbench essential, in the making</p>
        <h1 id="title">A little key.<br>A <em>fresh start.</em></h1>
        <p class="intro">Turn a Spark Analyzer into an automatic DFU key for Macs. Install the firmware here, add a controlled power source, then connect to the Mac’s DFU port.</p>
        <a class="button primary" href="#installer">Prepare your key <span aria-hidden="true">↗</span></a>
        <p class="hero-note">Spark Analyzer · ESP32-C3 · USB-C Power Delivery</p>
      </div>
      <div class="illustration" role="img" aria-label="Concept illustration of a Spark Analyzer connected to an external 5 volt source adapter. Hardware modification required.">
        <span class="drawing-label">01 / The DFUk setup</span>
        <svg viewBox="0 0 520 390" aria-hidden="true">
          <defs><pattern id="grid" width="22" height="22" patternUnits="userSpaceOnUse"><circle cx="1" cy="1" r=".8" fill="#b5c5b5"/></pattern><filter id="shadow"><feDropShadow dx="0" dy="12" stdDeviation="12" flood-color="#153c32" flood-opacity=".13"/></filter></defs>
          <rect x="8" y="10" width="504" height="360" rx="28" fill="url(#grid)"/>
          <path d="M260 0v87M167 235h-37q-24 0-24 24v64q0 28 28 28h264q26 0 26-26v-10" stroke="#81968b" stroke-width="9" fill="none"/>
          <g transform="translate(152 81) rotate(-9 100 100)" filter="url(#shadow)">
            <rect x="0" y="0" width="216" height="211" rx="24" fill="#18483b"/>
            <rect x="9" y="9" width="198" height="193" rx="17" fill="none" stroke="#50725b"/>
            <path d="M25 40h35v35h27m104 9h-28v45h-30m-96 44h44v-32m106 46h-48v-36" stroke="#799574" stroke-width="2" fill="none"/>
            <g fill="#9daf78"><circle cx="23" cy="24" r="5"/><circle cx="192" cy="24" r="5"/><circle cx="23" cy="186" r="5"/><circle cx="192" cy="186" r="5"/></g>
            <rect x="78" y="-10" width="60" height="32" rx="9" fill="#c7cfbf"/><rect x="85" y="-5" width="46" height="15" rx="7" fill="#284c41"/>
            <rect x="74" y="65" width="68" height="67" rx="5" fill="#bdc8b5"/><rect x="81" y="72" width="54" height="53" rx="2" fill="#9dab99"/>
            <text x="108" y="104" text-anchor="middle" font-size="12" fill="#314f43" font-family="monospace">ESP32</text>
            <rect x="158" y="146" width="25" height="25" rx="3" fill="#172b25"/>
            <circle cx="41" cy="112" r="5" fill="#d8edaf"/><circle cx="41" cy="133" r="3" fill="#769772"/>
            <text x="79" y="166" font-size="25" fill="#e5ebd9" font-family="Georgia,serif">DFUk</text>
            <rect x="80" y="193" width="57" height="29" rx="4" fill="#9bb292"/><circle cx="94" cy="207" r="6" fill="#526c55"/><circle cx="123" cy="207" r="6" fill="#526c55"/>
          </g>
          <path d="M130 135H67v-29m291 86h66v-31" stroke="#718878" stroke-width="1" fill="none"/>
          <text x="27" y="94" fill="#355446" font-size="12" font-family="sans-serif">Spark Analyzer</text>
          <text x="372" y="143" fill="#355446" font-size="12" font-family="sans-serif">PD controller</text>
          <rect x="369" y="271" width="110" height="48" rx="12" fill="#f8f8ed" stroke="#afc0a8"/>
          <text x="424" y="292" text-anchor="middle" fill="#355446" font-size="11" font-family="sans-serif">SOURCE ADAPTER</text><text x="424" y="307" text-anchor="middle" fill="#355446" font-size="11" font-family="monospace">5 V / 500 mA</text>
        </svg>
        <span class="drawing-caption">Concept illustration · adapter required</span>
      </div>
    </section>
    <aside class="release-note"><span class="pill">Development release</span><p>The firmware is build-tested. Mac DFU entry and the source adapter still need bench validation. An unmodified Spark Analyzer cannot supply the required USB-C power.</p><a href="#hardware">See the hardware requirements <span aria-hidden="true">↗</span></a></aside>

    <section id="installer" class="installer section" aria-labelledby="install-title">
      <div class="section-intro"><p class="eyebrow">Make it yours</p><h2 id="install-title">Program your key.</h2><p>A direct USB connection. A few minutes.<br>Everything runs in your browser.</p>
        <div class="firmware-meta"><span class="mini-label">Selected firmware</span><strong>DFUk <span id="version">—</span></strong><span>Controlled source · Spark Analyzer</span><span id="release-state">Loading release…</span><a href="${import.meta.env.BASE_URL}firmware/dfuk-full.bin" download>Download full image <span aria-hidden="true">↓</span></a><a href="${import.meta.env.BASE_URL}firmware/manifest.json">Checksums &amp; release details ↗</a></div>
      </div>
      <div class="install-panel">
        <ol class="steps" aria-label="Installation progress"><li id="step-prepare" class="current"><span>1</span> Prepare</li><li id="step-install"><span>2</span> Install</li><li id="step-ready"><span>3</span> Use your key</li></ol>
        <div class="panel-content">
          <div id="prepare-content"><h3>Start with the board on its own.</h3><p>Disconnect the source adapter, target Mac and anything on the screw terminals. Use a USB data cable to connect the Spark Analyzer directly to this computer.</p>
            <div class="boot-tip"><span aria-hidden="true">↳</span><p>Hold <strong>SET / BOOT</strong> while plugging it in, then release. If it is already connected, hold SET, press RESET, then release SET.</p></div>
            <fieldset id="preflight"><legend class="sr-only">Before installing</legend>
              <label class="check"><input id="confirm-board" type="checkbox"><span>This is a Spark Analyzer with ESP32-C3 and 4 MB flash.</span></label>
              <label class="check"><input id="confirm-erase" type="checkbox"><span>I’m ready to replace its firmware and erase its saved settings.</span></label>
              <label class="check"><input id="confirm-adapter" type="checkbox"><span>The source adapter and target Mac are disconnected. I understand the powered adapter requirement.</span></label>
            </fieldset>
          </div>
          <div id="progress-content" hidden><div class="progress-top"><h3 id="progress-title">Connecting…</h3><span id="percent">0%</span></div><progress id="progress" max="100" value="0" aria-label="Firmware installation progress"></progress><p>Keep this tab open and the board connected until verification finishes.</p></div>
          <div id="success-content" hidden><span class="success-mark" aria-hidden="true">✓</span><h3>Your firmware is installed.</h3><p>Unplug the Spark Analyzer now. The installer leaves it in programming mode.</p><p>After validating the source adapter, connect the powered key to the Mac’s DFU port. The firmware will attempt one reboot/DFU sequence per connection.</p><a href="#hardware">Finish the hardware setup ↗</a></div>
          <div class="status-box" id="status" role="status" aria-live="polite">Loading firmware release…</div>
          <button class="button primary install-button" id="install" disabled>Choose device &amp; install <span aria-hidden="true">↗</span></button>
          <p class="privacy-note">No account. No uploads. The browser asks you to choose the USB device.</p>
          <details class="session"><summary>Installation log <span id="log-count">0 lines</span></summary><pre id="log" aria-label="Installation log"></pre><button id="save-log" class="text-button" disabled>Save log ↓</button></details>
        </div>
      </div>
    </section>

    <section id="how" class="how section" aria-labelledby="how-title"><div><p class="eyebrow">From plug-in to DFU</p><h2 id="how-title">Set up once.<br>Connect when needed.</h2></div><ol class="how-list"><li><span>01</span><div><h3>Power the key</h3><p>A validated adapter powers the Spark independently and provides a protected, switched 5 V source to the Mac.</p></div></li><li><span>02</span><div><h3>Connect to the DFU port</h3><p>The firmware negotiates power, checks Apple’s supported actions, then sends the reboot and DFU requests over the USB-C configuration channel.</p></div></li><li><span>03</span><div><h3>Confirm on a second Mac</h3><p>Remove the key and connect a suitable USB data cable to a servicing Mac. Confirm that it detects DFU before starting Apple’s revive or restore workflow.</p></div></li></ol></section>

    <section id="hardware" class="hardware section" aria-labelledby="hardware-title"><div class="hardware-heading"><p class="eyebrow">The power matters</p><h2 id="hardware-title">A source adapter.<br>Or a board modification.</h2><p>The stock board receives power. DFUk needs it to act as a source. Both hardware routes must implement the same controlled source interface.</p><a class="button outline" href="${import.meta.env.BASE_URL}adapter.md" download>Read the adapter specification ↓</a></div>
      <div class="hardware-details"><div><span class="mini-label">Required interface</span><dl><div><dt>Target supply</dt><dd>5 V, 500 mA · protected &amp; switched</dd></div><div><dt>Source enable</dt><dd>GPIO20 · default off</dd></div><div><dt>Adapter feedback</dt><dd>GPIO21 · 3.3 V interlock</dd></div><div><dt>Power separation</dt><dd>Independent Spark supply; isolated target VBUS</dd></div><div><dt>Communication</dt><dd>CC1 / CC2 pass-through; common ground</dd></div></dl></div><p class="hardware-footnote">This is an engineering interface specification, not a finished adapter PCB. A passive USB-C splitter or a wire from 5 V to target VBUS does not meet it.</p></div>
    </section>
    <section class="questions section" aria-labelledby="questions-title"><h2 id="questions-title">A few useful details.</h2><div>
      <details><summary>Which Macs will it work with?</summary><p>The development target is Apple silicon Macs that expose Apple’s reboot and DFU actions on their DFU port. No model has been physically validated with this build yet. T2 Macs and all newer models need separate testing. The firmware skips targets that do not report both required actions.</p></details>
      <details><summary>Does entering DFU erase a Mac?</summary><p>This firmware only requests a reboot and DFU entry. It does not perform a revive, restore or erase. The restart interrupts the running Mac, so save work first. Apple’s later restore operation erases the Mac; a revive is a separate option.</p></details>
      <details><summary>Will it keep restarting the same Mac?</summary><p>It saves an attempted flag before sending the reboot. A reset of the key preserves this flag. To rearm it, leave the adapter powered and disconnect the target for at least 15 seconds. A transport or interlock fault requires correcting the fault and restarting the key.</p></details>
      <details><summary>What if programming fails?</summary><p>Unplug the board. Hold SET / BOOT and reconnect it directly using a data cable, with the adapter removed. Release SET and retry. Close other serial monitors first. You can recover the original Spark firmware using its manufacturer’s PlatformIO project.</p><a href="https://github.com/tooyipjee/Spark-Analyzer/tree/master/PlatformIO/WebApp" target="_blank" rel="noreferrer">Original firmware source ↗</a></details>
      <details><summary>Where can I inspect the implementation?</summary><p>The DFUk project includes the ESP-IDF firmware, installer, protocol notes and test suite. Firmware files are checked before flashing, and device flash is verified after writing.</p><a href="${import.meta.env.BASE_URL}protocol.md" download>Protocol notes ↓</a> · <a href="${import.meta.env.BASE_URL}validation.md" download>Bench validation checklist ↓</a></details>
    </div></section>
  </main><footer><a class="wordmark" href="#">DFU<span>k</span></a><p>A small tool for the workbench.</p><a href="https://support.apple.com/en-au/108900" target="_blank" rel="noreferrer">Apple’s DFU guide ↗</a><a href="${import.meta.env.BASE_URL}THIRD_PARTY_NOTICES.txt">Open-source notices</a></footer>`;

const el=<T extends HTMLElement>(id:string)=>document.getElementById(id) as T;
const button=el<HTMLButtonElement>('install');
const checks=['confirm-board','confirm-erase','confirm-adapter'].map(id=>el<HTMLInputElement>(id));
const supported=window.isSecureContext && 'serial' in navigator;
let release:Release|null=null, busy=false, successful=false;
const lines:string[]=[];
const setStatus=(text:string,error=false)=>{el('status').textContent=text;el('status').classList.toggle('error',error);};
const sync=()=>{button.disabled=busy || !release || !supported || !checks.every(c=>c.checked);};
const log=(text:string)=>{
  for(const line of text.split(/[\r\n]+/).filter(Boolean)) lines.push(`${new Date().toLocaleTimeString('en-AU')}  ${line}`);
  if(lines.length>1200) lines.splice(0,lines.length-1200);
  el('log').textContent=lines.join('\n'); el('log-count').textContent=`${lines.length} lines`;
  el<HTMLButtonElement>('save-log').disabled=lines.length===0;
};
checks.forEach(c=>c.addEventListener('change',sync));
window.addEventListener('beforeunload',event=>{if(busy){event.preventDefault();event.returnValue='';}});
el('save-log').addEventListener('click',()=>{
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([lines.join('\n')],{type:'text/plain'}));a.download='dfuk-install-log.txt';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
});
function initialStatus(){
  if(!supported) setStatus(window.isSecureContext?'Use desktop Chrome or Edge for USB programming. Firmware downloads are still available.':'Open this app on localhost or HTTPS to enable USB programming.');
  else setStatus('Ready when you are. Complete the three checks to choose your board.');
}
loadRelease().then(r=>{
  release=r;el('version').textContent=`v${r.version}`;el('release-state').textContent='Built with ESP-IDF '+r.idf+' · bench test required';initialStatus();sync();
}).catch(e=>{el('release-state').textContent='Firmware unavailable';setStatus(`${e.message} Reload the page to try again.`,true);});

button.addEventListener('click',async()=>{
  if(successful && !busy){
    successful=false;el('success-content').hidden=true;el('prepare-content').hidden=false;
    button.textContent='Choose device & install ↗';
    el('step-prepare').className='current';el('step-install').className='';el('step-ready').className='';
    initialStatus();sync();return;
  }
  if(busy || !release || !supported || !checks.every(c=>c.checked)) return;
  busy=true;sync();el<HTMLFieldSetElement>('preflight').disabled=true;
  try {
    // Must be invoked in the user gesture, before downloads or dynamic imports.
    const port=await navigator.serial.requestPort({filters:[{usbVendorId:0x303a,usbProductId:0x1001}]});
    el('prepare-content').hidden=true;el('progress-content').hidden=false;
    el('step-prepare').className='done';el('step-install').className='current';el('step-ready').className='';
    el<HTMLProgressElement>('progress').value=0;el('percent').textContent='0%';
    setStatus('Programming in progress. Keep the board connected.');
    await installFirmware(port,release,{log,stage:text=>{el('progress-title').textContent=text;},progress:value=>{
      el<HTMLProgressElement>('progress').value=value;el('percent').textContent=value+'%';
    }});
    successful=true;el('progress-content').hidden=true;el('success-content').hidden=false;
    el('step-install').className='done';el('step-ready').className='current';
    setStatus('Verified on device. Unplug the board before setting up the powered key.');
    button.textContent='Program another board ↗';
  } catch(e) {
    const cancelled=e instanceof DOMException && e.name==='NotFoundError';
    const message=e instanceof Error?e.message:String(e);
    log(cancelled?'Device selection cancelled.':`ERROR: ${message}`);
    setStatus(cancelled?'No device selected. Choose your board when ready.':`${message} Reconnect in download mode to retry.`,!cancelled);
    el('progress-content').hidden=true;el('prepare-content').hidden=false;
    el('step-prepare').className='current';el('step-install').className='';el('step-ready').className='';
    button.textContent='Choose device & install ↗';
  } finally {
    busy=false;el<HTMLFieldSetElement>('preflight').disabled=false;
    if(successful){checks.forEach(c=>c.checked=false);button.textContent='Prepare another board ↗';button.disabled=false;}
    else sync();
  }
});
