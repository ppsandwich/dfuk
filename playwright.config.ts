import {defineConfig} from '@playwright/test';
export default defineConfig({testDir:'./tests/browser',workers:1,use:{baseURL:'http://127.0.0.1:5198',headless:true},
  webServer:{command:'npm run dev -- --port 5198 --strictPort',url:'http://127.0.0.1:5198',reuseExistingServer:false},
});
