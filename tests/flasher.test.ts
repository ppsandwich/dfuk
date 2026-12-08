import {beforeEach,describe,expect,it,vi} from 'vitest';
import type {Release} from '../src/lib/release';
const mock=vi.hoisted(()=>({main:vi.fn(),size:vi.fn(),write:vi.fn(),disconnect:vi.fn(),prepare:vi.fn(),after:vi.fn()}));
vi.mock('../src/lib/release',()=>({prepareFiles:mock.prepare}));
vi.mock('esptool-js',()=>({Transport:class {disconnect=mock.disconnect;},ESPLoader:class {
  main=mock.main;detectFlashSize=mock.size;writeFlash=mock.write;after=mock.after;IS_STUB=true;
}}));
import {installFirmware} from '../src/lib/flasher';
const port={readable:{}} as SerialPort;
const hooks={log:vi.fn(),stage:vi.fn(),progress:vi.fn()};
beforeEach(()=>{
  vi.clearAllMocks();mock.main.mockResolvedValue('ESP32-C3');mock.size.mockResolvedValue('4MB');mock.write.mockResolvedValue(undefined);mock.disconnect.mockResolvedValue(undefined);
  mock.prepare.mockResolvedValue([{data:new Uint8Array([1,2,3,4]),address:0}]);
});
describe('installer',()=>{
  it('verifies writes and leaves the board in the bootloader',async()=>{
    await installFirmware(port,{} as Release,hooks);
    const options=mock.write.mock.calls[0][0];expect(options.eraseAll).toBe(true);expect(options.calculateMD5Hash(new Uint8Array())).toBe('d41d8cd98f00b204e9800998ecf8427e');
    expect(mock.after).not.toHaveBeenCalled();expect(mock.disconnect).toHaveBeenCalledOnce();expect(hooks.progress).toHaveBeenLastCalledWith(100);
  });
  it.each(['ESP32-S3','ESP32','ESP32-C6'])('does not erase a %s',async chip=>{
    mock.main.mockResolvedValue(chip);await expect(installFirmware(port,{} as Release,hooks)).rejects.toThrow('requires ESP32-C3');
    expect(mock.write).not.toHaveBeenCalled();expect(mock.disconnect).toHaveBeenCalledOnce();
  });
  it('does not erase an unexpected flash size',async()=>{
    mock.size.mockResolvedValue('8MB');await expect(installFirmware(port,{} as Release,hooks)).rejects.toThrow('requires 4 MB');expect(mock.write).not.toHaveBeenCalled();
  });
  it('does not connect when release verification fails',async()=>{
    mock.prepare.mockRejectedValueOnce(Error('Hash mismatch'));await expect(installFirmware(port,{} as Release,hooks)).rejects.toThrow('Hash mismatch');expect(mock.main).not.toHaveBeenCalled();
  });
  it('closes the serial port after an interrupted write without reporting completion',async()=>{
    mock.write.mockRejectedValueOnce(Error('Disconnected'));await expect(installFirmware(port,{} as Release,hooks)).rejects.toThrow('Disconnected');
    expect(mock.disconnect).toHaveBeenCalledOnce();expect(hooks.progress).not.toHaveBeenCalledWith(100);
  });
});
