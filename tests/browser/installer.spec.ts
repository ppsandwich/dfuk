import {test,expect,type Page} from '@playwright/test';
async function prepared(page:Page){
  await expect(page.locator('#version')).toHaveText('v0.1.0');
  for(const id of ['confirm-board','confirm-erase','confirm-adapter']) await page.locator('#'+id).check();
  await expect(page.locator('#install')).toBeEnabled();
}
test('desktop and mobile render without overflow or runtime errors',async({page})=>{
  const errors:string[]=[];page.on('pageerror',e=>errors.push(e.message));
  for(const width of [1440,390]){
    await page.setViewportSize({width,height:1000});await page.goto('/');
    await expect(page.locator('#version')).toHaveText('v0.1.0');
    expect(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth)).toBe(true);
    await expect(page.locator('#install')).toBeDisabled();
    await page.screenshot({path:`test-results/dfuk-${width}.png`,fullPage:true});
  }
  expect(errors).toEqual([]);
});
test('cancelled device chooser is recoverable',async({page})=>{
  await page.addInitScript(()=>Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>{throw new DOMException('Cancelled','NotFoundError');}}}));
  await page.goto('/');await prepared(page);await page.locator('#install').click();
  await expect(page.locator('#status')).toContainText('No device selected');await expect(page.locator('#install')).toBeEnabled();
});
test('unsupported browser keeps downloads available',async({page})=>{
  await page.addInitScript(()=>{delete (Navigator.prototype as {serial?:unknown}).serial;});
  await page.goto('/');await expect(page.locator('#status')).toContainText('desktop Chrome or Edge');
  for(const id of ['confirm-board','confirm-erase','confirm-adapter']) await page.locator('#'+id).check();
  await expect(page.locator('#install')).toBeDisabled();
  expect((await page.request.get('/firmware/dfuk-full.bin')).ok()).toBe(true);
});
test('release failure disables installation',async({page})=>{
  await page.route('**/firmware/manifest.json',route=>route.fulfill({status:503,body:'Unavailable'}));
  await page.goto('/');await expect(page.locator('#status')).toContainText('Could not load firmware');await expect(page.locator('#install')).toBeDisabled();
});
test('corrupted binary fails before serial transport opens',async({page})=>{
  await page.addInitScript(()=>Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>({})}}));
  await page.route('**/firmware/dfuk.bin',route=>route.fulfill({body:'corrupted'}));
  await page.goto('/');await prepared(page);await page.locator('#install').click();
  await expect(page.locator('#status')).toContainText('Integrity check failed');await expect(page.locator('#status')).toContainText('Nothing has been erased');
});
test('successful flow requires fresh preparation for another board',async({page})=>{
  await page.addInitScript(()=>Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>({})}}));
  // UI integration only; physical flashing and failure paths are separate tests.
  await page.route('**/src/lib/flasher.ts',route=>route.fulfill({contentType:'application/javascript',body:
    `export async function installFirmware(port,release,hooks){hooks.stage('Verifying');hooks.progress(100);hooks.log('Simulated transport completed');}` }));
  await page.goto('/');await prepared(page);await page.locator('#install').click();
  await expect(page.locator('#success-content')).toBeVisible();await expect(page.locator('#status')).toContainText('Verified on device');
  await page.locator('#install').click();await expect(page.locator('#prepare-content')).toBeVisible();await expect(page.locator('#install')).toBeDisabled();
  await expect(page.locator('#confirm-erase')).not.toBeChecked();
});
