// Run the real HomeNode scripts with a simulated status API and command route.
const { JSDOM } = require('jsdom');
const fs = require('fs');
const assert = require('node:assert/strict');

const card = fs.readFileSync('include/blind_controls.h', 'utf8')
  .split('R"html(')[1].split(')html"')[0];
const script = fs.readFileSync('lib/HomeNode/src/WebAssets.cpp', 'utf8')
  .split('R"rawliteral(')[2].split(')rawliteral"')[0];

const commands = [];
let status = ['61% open', 'Stopped', 'Connected', '1600 / 1600'];
const dom = new JSDOM(card + '<script>' + script + '</script>', {
  runScripts: 'dangerously',
  beforeParse(window) {
    window.confirm = () => true;
    window.fetch = async (url, options) => {
      if (url === '/api/status') return { ok: true, json: async () => ({ values: status }) };
      assert.equal(url, '/control');
      assert.equal(options.method, 'POST');
      commands.push(options.body.get('command'));
      return { ok: true, text: async () => 'OK' };
    };
  }
});

async function test() {
  const page = dom.window;
  const slider = page.document.querySelector('#lift');
  await page.refreshStatus();
  assert.equal(slider.value, '61');
  assert.equal(slider.disabled, false);

  // A refresh while dragging must not override the requested position.
  slider.value = '62';
  slider.dispatchEvent(new page.Event('input'));
  await page.refreshStatus();
  assert.equal(slider.value, '62');
  slider.dispatchEvent(new page.Event('change'));
  for (const button of page.document.querySelectorAll('button')) button.click();
  assert.deepEqual(commands, ['62', '0', 'stop', '100', 'home', 'pair']);

  // Disable the slider without a reference position.
  status = ['Unknown', 'Homing'];
  await page.refreshStatus();
  assert.equal(slider.disabled, true);
  console.log('HomeNode controls passed');
}

test().finally(() => dom.window.close());
