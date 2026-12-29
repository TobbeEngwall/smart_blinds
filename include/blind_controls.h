#pragma once

// Project-specific controls displayed above the standard HomeNode status card.
const char BLIND_CONTROLS[] = R"html(
<style>
#blind .position {display:flex;align-items:center;justify-content:space-between}
#blind output {font-size:32px;font-weight:650;color:var(--accent)}
#blind input {accent-color:var(--accent);padding:0;cursor:pointer;height:30px;margin:12px 0 0;width:100%}
#blind .ends {display:flex;justify-content:space-between;color:var(--text-muted);font-size:13px}
#blind .row {display:flex;gap:10px}
#blind button {flex:1;padding:12px 5px}
#blind .stop {background:var(--danger-soft);color:var(--danger)}
#blind small {display:block;margin-top:16px;color:var(--text-muted)}
#blind details {margin-top:20px;cursor:pointer}
#blind details button {width:100%}
@media(min-width:540px){form[action="/save"]{display:grid;grid-template-columns:1fr 1fr;gap:15px}
form[action="/save"] .form-group{margin:0}form[action="/save"] button{grid-column:1/-1}}
</style>
<section class="card" id="blind">
  <div class="position"><h2>Blind position</h2><output id="percent" for="lift">—</output></div>
  <input type="range" min="0" max="100" step="1" id="lift" aria-label="Percent open" disabled>
  <div class="ends"><span>Closed</span><span>Open</span></div>
  <div class="row">
    <button data-command="0">Close</button>
    <button class="stop" data-command="stop">Stop</button>
    <button data-command="100">Open</button>
  </div>
  <small id="result" role="status">Reading encoder…</small>
  <details><summary>Maintenance</summary>
    <button class="button-secondary" data-command="home">Home to upper magnet</button>
    <button class="button-secondary" data-command="pair">Reset Zigbee pairing</button>
  </details>
</section>
<script>
// Follow the measured position, except while dragging the slider.
const lift = document.getElementById('lift');
const percent = document.getElementById('percent');
const result = document.getElementById('result');
let dragging = false;
let lastUpdate = 0;
function showPosition(value) {
  percent.textContent = value + '%';
}
addEventListener('homenode-status', event => {
  const [position, motion] = event.detail;
  const actual = parseInt(position, 10);
  lastUpdate = Date.now();
  lift.disabled = !Number.isFinite(actual);
  if (!dragging) {
    lift.value = lift.disabled ? 0 : actual;
    if (lift.disabled) percent.textContent = '—';
    else showPosition(actual);
  }
  if (Date.now() > (Number(result.dataset.until) || 0)) result.textContent = motion;
});
setInterval(() => {
  if (Date.now() - lastUpdate > 4000) {
    lift.disabled = true;
    result.textContent = 'No response. Check Wi-Fi and the blind.';
  }
}, 1500);

// Send one command on release. The Stop button remains independent.
async function control(command) {
  try {
    const response = await fetch('/control', {
      method: 'POST', body: new URLSearchParams({command})
    });
    result.textContent = await response.text();
  } catch {
    result.textContent = 'Command not confirmed';
  }
  result.dataset.until = Date.now() + 1800;
}
lift.oninput = () => { dragging = true; showPosition(lift.value); };
lift.onchange = () => { dragging = false; control(lift.value); };
lift.onblur = lift.onpointercancel = () => { dragging = false; };
document.querySelectorAll('#blind button').forEach(button => {
  button.onclick = () => {
    const command = button.dataset.command;
    if (command === 'pair' && !confirm('Forget Zigbee network and restart? Homing will run.')) return;
    if (command === 'home' && !confirm('Move up towards the top magnet?')) return;
    control(command);
  };
});
</script>
)html";
