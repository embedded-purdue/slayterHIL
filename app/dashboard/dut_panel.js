// Live DUT telemetry panel.
//
// Listens for the 'dut-telemetry' and 'dut-log' DOM events that script.js re-emits
// from the server WebSocket, so this file never touches the main dashboard class.
// Motor values are PWM duty in percent (0-100), same as set_led_intensity() on the DUT.

(() => {
    const STALE_MS = 2000;     // DUT prints ~2 Hz; no sample for 2 s = stale
    const MAX_LOG_LINES = 200;
    const MOTORS = ['FL', 'FR', 'BL', 'BR'];

    let lastSampleAt = 0;
    let readerEnabled = null;  // from /api/dut-telemetry/latest; null = unknown

    const $ = (id) => document.getElementById(id);

    function fmtDeg(v) {
        return (v >= 0 ? '+' : '') + v.toFixed(2) + '°';
    }

    function render(sample) {
        lastSampleAt = Date.now();

        $('dutPitch').textContent = fmtDeg(sample.pitch_deg);
        $('dutRoll').textContent = fmtDeg(sample.roll_deg);
        $('dutYaw').textContent = fmtDeg(sample.yaw_deg);
        $('dutPitchSp').textContent = 'sp ' + fmtDeg(sample.pitch_sp_deg);
        $('dutRollSp').textContent = 'sp ' + fmtDeg(sample.roll_sp_deg);

        $('dutAlt').textContent = sample.altitude_mm + ' mm';
        $('dutAltSp').textContent = 'sp ' + sample.altitude_sp_mm + ' mm';
        $('dutAltOff').style.display = sample.altitude_valid ? 'none' : 'inline-block';

        $('dutRcCount').textContent = sample.rc_rx_count;
        $('dutDutTime').textContent = sample.dut_time;

        MOTORS.forEach((m) => {
            const pct = Math.max(0, Math.min(100, sample.motors[m]));
            $('dutMotorFill' + m).style.height = pct + '%';
            $('dutMotorVal' + m).textContent = sample.motors[m] + '%';
        });

        updateStatus();
    }

    function updateStatus() {
        const dot = $('dutStatusDot');
        const text = $('dutStatusText');
        if (!dot) return;

        if (readerEnabled === false) {
            dot.className = 'dut-status-dot off';
            text.textContent = 'Reader off (set DUT_SERIAL_PORT on the server)';
            return;
        }
        if (!lastSampleAt) {
            dot.className = 'dut-status-dot waiting';
            text.textContent = 'Waiting for DUT telemetry…';
            return;
        }
        const age = Date.now() - lastSampleAt;
        if (age > STALE_MS) {
            dot.className = 'dut-status-dot stale';
            text.textContent = `No data for ${(age / 1000).toFixed(0)} s (unplugged, reset, or IMU not running)`;
        } else {
            dot.className = 'dut-status-dot live';
            text.textContent = 'Live';
        }
    }

    function appendLog(entry) {
        const box = $('dutLog');
        if (!box) return;
        const atBottom = box.scrollTop + box.clientHeight >= box.scrollHeight - 4;

        const row = document.createElement('div');
        row.className = 'dut-log-line' + (entry.step === 'dut-serial' ? ' serial' : '');
        const time = new Date().toLocaleTimeString('en-US', { hour12: false });
        row.textContent = `${time}  ${entry.message}`;
        box.appendChild(row);

        while (box.childElementCount > MAX_LOG_LINES) {
            box.removeChild(box.firstChild);
        }
        if (atBottom) box.scrollTop = box.scrollHeight;
    }

    async function loadInitial() {
        try {
            const res = await fetch('/api/dut-telemetry/latest', { cache: 'no-store' });
            if (!res.ok) return;
            const body = await res.json();
            readerEnabled = body.enabled;
            $('dutPort').textContent = body.port || '—';
            if (body.latest) render(body.latest);
        } catch (e) {
            // Page opened without the server (file://): leave status as "waiting".
        }
        updateStatus();
    }

    document.addEventListener('dut-telemetry', (e) => render(e.detail));
    document.addEventListener('dut-log', (e) => appendLog(e.detail));
    document.addEventListener('DOMContentLoaded', () => {
        const clearBtn = $('dutLogClear');
        if (clearBtn) clearBtn.addEventListener('click', () => { $('dutLog').innerHTML = ''; });
        loadInitial();
        setInterval(updateStatus, 1000);
    });
})();
