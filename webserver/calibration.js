// Calibration page logic for CO2 Gadget

(function () {
    var calPollInFlight = false;

    function minutes(seconds) {
        return Math.ceil(seconds / 60) + ' min';
    }

    var failReasons = {
        unstable: 'the CO\u2082 readings did not become stable. Leave the device longer in still, fresh air and try again.',
        noReadings: 'there were not enough sensor readings.',
        rejected: 'the sensor did not accept it.'
    };

    // Poll /getCalibrationStatus to show real progress
    function pollCalibrationStatus() {
        if (calPollInFlight) return;  // guard against overlapping polls
        calPollInFlight = true;
        var controller = new AbortController();
        var timeoutId = setTimeout(function () { controller.abort(); }, 5000);
        fetch('/getCalibrationStatus', { signal: controller.signal })
            .then(function (r) { return r.json(); })
            .then(function (s) {
                var noteEl = document.getElementById('pendingCalibrationNote');
                var text = '';
                var cls = 'status-pending';
                if (s.calibrationDurationSeconds) {
                    document.getElementById('calDurationNote').textContent = (s.calibrationAir === 'stable')
                        ? '\u2713 The last readings are stable: the calibration can be applied right away.'
                        : 'The calibration is applied once the readings have been stable for ' + minutes(s.calibrationDurationSeconds) +
                          (s.calibrationAir === 'unstable' ? ' (they are still changing)' : '') +
                          '. Keep the device in fresh air and do not touch it until it finishes.';
                }
                if (s.calibrationInProgress) {
                    var left = s.calibrationRemainingSeconds;
                    text = '\u23f3 Calibrating to ' + s.calibrationTargetPpm + ' ppm: ';
                    if (s.calibrationAir === 'unstable') {
                        text += 'waiting for the readings to become stable (they changed ' + s.calibrationSpreadPpm +
                            ' ppm). It will be cancelled if they do not within ' + minutes(s.calibrationMaxWaitSeconds) + ' of the request.';
                    } else {
                        text += 'at least ' + Math.floor(left / 60) + ':' + ('0' + (left % 60)).slice(-2) + ' left.';
                    }
                    text += ' Not applied yet.';
                } else if (s.pendingCalibration) {
                    text = '\u23f3 Calibration requested, starting on the next measurement cycle.';
                } else if (s.calibrationResult === 'ok') {
                    text = '\u2713 Calibration to ' + s.calibrationTargetPpm + ' ppm applied.';
                    cls = 'status-ok';
                } else if (s.calibrationResult === 'failed') {
                    text = '\u2717 Calibration to ' + s.calibrationTargetPpm + ' ppm not applied: ' +
                        (failReasons[s.calibrationFailReason] || 'it failed.');
                    cls = 'status-err';
                }
                // The reply to the button is superseded once there is progress to show
                if (text) document.getElementById('calibStatus').textContent = '';
                noteEl.textContent = text;
                noteEl.className = cls;
                noteEl.style.display = text ? '' : 'none';
            })
            .catch(function () { /* endpoint may not respond during deep sleep */ })
            .finally(function () { clearTimeout(timeoutId); calPollInFlight = false; });
    }

    // Live readings — use dedicated sensor endpoints (same as index page)
    function updateReadings() {
        Promise.all([
            readCO2Data().catch(() => null),
            readTemperatureData().catch(() => null),
            readHumidityData().catch(() => null)
        ]).then(([co2, temp, hum]) => {
            if (co2  !== null) document.getElementById('liveCO2').textContent  = Math.round(co2);
            if (temp !== null) document.getElementById('liveTemp').textContent = temp;
            if (hum  !== null) document.getElementById('liveHum').textContent  = hum;
        });
    }

    updateReadings();
    setInterval(updateReadings, 5000);
    setInterval(pollCalibrationStatus, 3000);  // countdown while calibrating
    pollCalibrationStatus();                   // immediate first poll

    // Calibrate button
    document.getElementById('btnCalibrate').addEventListener('click', function () {
        const val = parseInt(document.getElementById('calibValue').value, 10);
        const statusEl = document.getElementById('calibStatus');
        if (isNaN(val) || val < 400 || val > 2000) {
            statusEl.textContent = 'Error: value must be between 400 and 2000 ppm.';
            statusEl.className = 'status-err';
            return;
        }
        statusEl.textContent = 'Sending calibration command\u2026';
        statusEl.className = '';
        fetch('/settings?CalibrateCO2=' + val)
            .then(function (r) {
                if (r.ok) {
                    return r.text().then(function (t) {
                        statusEl.textContent = '\u2713 ' + t;
                        statusEl.className = 'status-ok';
                        pollCalibrationStatus();  // immediately show progress
                    });
                } else {
                    return r.text().then(function (t) {
                        statusEl.textContent = '\u2717 ' + t;
                        statusEl.className = 'status-err';
                    });
                }
            })
            .catch(function (err) {
                statusEl.textContent = '\u2717 Network error: ' + err;
                statusEl.className = 'status-err';
            });
    });
})();
