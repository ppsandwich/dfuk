import {ESPLoader, Transport} from 'esptool-js';
import {md5} from '@noble/hashes/legacy';
import {bytesToHex} from '@noble/hashes/utils';
import {prepareFiles, type Release} from './release';
export interface FlashHooks { log: (text:string)=>void; stage:(text:string)=>void; progress:(percent:number)=>void }
export async function installFirmware(port:SerialPort, release:Release, hooks:FlashHooks):Promise<void> {
  hooks.stage('Checking firmware files');
  const files=await prepareFiles(release); // all files are checked against the manifest before any device writes
  hooks.log('All three firmware SHA-256 checks passed.');
  const transport=new Transport(port,false);
  let connected=false;
  try {
    hooks.stage('Identifying the Spark Analyzer');
    const loader=new ESPLoader({transport,baudrate:115200,debugLogging:false,
      terminal:{clean(){},write:hooks.log,writeLine:hooks.log}});
    const chip=await loader.main(); connected=true;
    if(!/^ESP32-C3(?:\s|$)/i.test(chip)) throw Error(`Found ${chip}. DFUk requires ESP32-C3. Flash was not erased.`);
    const flash=await loader.detectFlashSize();
    if(flash!=='4MB') throw Error(`Found ${flash || 'unknown'} flash. DFUk requires 4 MB. Flash was not erased.`);
    // Chip identification cannot identify the PCB or its adapter. The preparation step handles that.
    if(!loader.IS_STUB) throw Error('The flash stub did not start. Reconnect in download mode and try again.');
    hooks.log('ESP32-C3 / 4 MB confirmed. Erasing previous firmware and settings.');
    hooks.stage('Erasing and installing DFUk');
    await loader.writeFlash({fileArray:files.map(f=>({data:f.data,address:f.address})),
      flashMode:'keep',flashFreq:'keep',flashSize:'keep',eraseAll:true,compress:true,
      calculateMD5Hash:data=>bytesToHex(md5(data)),
      reportProgress:(index,written,total)=>hooks.progress(Math.min(99,Math.floor((index+written/total)/files.length*100)))});
    hooks.log('All image MD5 checks passed against device flash.');
    // Deliberately do not call after('hard_reset'). Leave the stub running until unplugged.
    hooks.progress(100); hooks.log('Programming complete. Unplug the board before connecting its powered adapter.');
  } finally {
    if(connected || port.readable) {
      try { await transport.disconnect(); } catch(e) { hooks.log(`Serial cleanup: ${e instanceof Error?e.message:String(e)}`); }
    }
  }
}
