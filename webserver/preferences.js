/**
 * Loads WHO/ASHRAE recommended CO2 quality thresholds into the form fields.
 * Warning: 800 ppm, Danger: 1000 ppm
 */
let supportBTHomeBLE = false;
// [BTHOME-SENSEL] descriptor list + budget provided by the device for the sensor-selection UI.
let bthomeSensorDescriptors = [];
const displayValueIds = ["dispMain", "dispLeft", "dispCenter", "dispRight"];
let bthomeBudgetMax = 24;

function restoreBTHomeSensorSelection(descriptors, selection) {
    return descriptors.map((descriptor) => ({
        ...descriptor,
        selected: selection[descriptor.key] === true
    }));
}

function loadWHOPreset() {
    const orangeEl = document.getElementById('co2OrangeRange');
    const redEl    = document.getElementById('co2RedRange');
    if (orangeEl) orangeEl.value = 800;
    if (redEl)    redEl.value    = 1000;
    sanityCheckData();
}

/**
 * Fetches version information from the server and updates the version displayed
 */
function displayVersion() {

    fetchVersion()
        .then(versionInfo => {
            let versionText = `CO2 Gadget: v${versionInfo.firmVerMajor}.${versionInfo.firmVerMinor}.${versionInfo.firmRevision}`;
            if (versionInfo.firmBranch) {
                versionText += `-${versionInfo.firmBranch}`;
            }
            versionText += ` (Flavour: ${versionInfo.firmFlavour})`;
            if (versionInfo.firmBuildDate) versionText += ` - Built: ${versionInfo.firmBuildDate}`;
            if (versionInfo.firmBuildTime) versionText += ` at ${versionInfo.firmBuildTime}`;
            document.getElementById("co2GadgetVersion").innerText = versionText;

            // Adjust preferences.html for specific versions
            if (versionInfo.firmFlavour == 'T-Display S3') {
                const displayBrightInput = document.getElementById("DisplayBright");
                displayBrightInput.min = "1";
                displayBrightInput.max = "16";
                displayBrightInput.step = "1";
                const tooltipText = document.querySelector('#displayBrightDiv .tooltip-text');
                if (tooltipText) {
                    let currentText = tooltipText.textContent;
                    currentText += ' Valid brightness values: 1-16.';
                }

            } else {
                const displayBrightInput = document.getElementById("DisplayBright");
                let min = displayBrightInput.min;
                let max = displayBrightInput.max;
                const tooltipText = document.querySelector('#displayBrightDiv .tooltip-text');
                if (tooltipText) {
                    let currentText = tooltipText.textContent;
                    currentText += ' Valid brightness values: ' + min + ' to ' + max + '.';
                    tooltipText.textContent = currentText;
                }
            }

            // TO-DO: Change to use getFeaturesAsJson endpoint to check for "EINK" instead of firmFlavour to reduce complexity
            if (versionInfo.firmFlavour == 'GDEM0213B74' || versionInfo.firmFlavour == 'DEPG0213BN' || versionInfo.firmFlavour == 'GDEW0213M21' || versionInfo.firmFlavour == 'GDEM029T94' || versionInfo.firmFlavour == 'GDEH0154D67-WeAct' || versionInfo.firmFlavour == 'DEPG0213BN-WeAct' || versionInfo.firmFlavour == 'GDEW0213M21-WeAct' || versionInfo.firmFlavour == 'GDEMGxEPD2_290_BS-WeAct') {
                document.getElementById("displayBrightDiv").classList.add("hidden");
                document.getElementById("dispOffOnExPDiv").classList.add("hidden");
                document.getElementById("tToDispOffDiv").classList.add("hidden");
            }
        })
        .catch(error => {
            console.error('Error displaying version:', error);
        });

}

/**
 * Populates the preferences form with the provided preferences data.
 * @param {Object} preferences - The preferences data to populate the form with.
 */
function populateFormWithPreferences(preferences) {
    supportBTHomeBLE = preferences.supportBTHomeBLE === true;

    // Update relaxedSecurity if present in data
    if (preferences.relaxedSecurity !== undefined) {
        if (preferencesDebug) console.log(`Setting relaxedSecurity field to:`, preferences.relaxedSecurity);
        // If forcedRelaxedSecurity is set because the current URL does contains the "relaxedSecurity" parameter, do not overide the value with the one from the server
        if (!forcedRelaxedSecurity) {
            relaxedSecurity = preferences.relaxedSecurity;
        }
    }

    handlePasswordFields();

    // Helper function to set form values
    const setFormValue = (elementId, value) => {
        const element = document.getElementById(elementId);
        if (element) element.value = value;
        if (preferencesDebug) console.log(`Setting ${elementId} to:`, value);
    };

    // Helper function to set form checkbox
    const setFormCheckbox = (elementId, isChecked) => {
        const element = document.getElementById(elementId);
        if (element) element.checked = isChecked;
        if (preferencesDebug) console.log(`Setting ${elementId} to:`, isChecked);
    };

    setFormCheckbox("activeWIFI", preferences.activeWIFI);
    setFormValue("wifiSSID", preferences.wifiSSID);
    if (relaxedSecurity) setFormValue("wifiPass", preferences.wifiPass);
    setFormValue("hostName", preferences.hostName);
    setFormCheckbox("useStaticIP", preferences.useStaticIP);
    setFormValue("staticIP", preferences.staticIP);
    setFormValue("gateway", preferences.gateway);
    setFormValue("subnet", preferences.subnet);
    setFormValue("dns1", preferences.dns1);
    setFormValue("dns2", preferences.dns2);
    setFormValue("selCO2Sensor", preferences.selCO2Sensor);
    // Backups made up to 0.18 have it as autoSelfCalibration
    setFormCheckbox("autoSelfCal", preferences.autoSelfCal ?? preferences.autoSelfCalibration);
    setFormValue("customCalValue", preferences.customCalValue);
    setFormValue("co2OrangeRange", preferences.co2OrangeRange);
    setFormValue("co2RedRange", preferences.co2RedRange);
    setFormValue("tempOffset", preferences.tempOffset);
    setFormValue("tempOffsetLP", preferences.tempOffsetLP);
    setFormCheckbox("showFahrenheit", preferences.showFahrenheit);
    setFormValue("altitudeMeters", preferences.altitudeMeters);
    setFormValue("measurementInterval", preferences.measurementInterval);
    // Limits of the connected sensor. A backup does not have them
    if (preferences.measurementIntervalMin !== undefined) {
        const intervalInput = document.getElementById("measurementInterval");
        intervalInput.min = preferences.measurementIntervalMin;
        intervalInput.max = preferences.measurementIntervalMax;
    }
    setFormCheckbox("outModeRelay", preferences.outModeRelay);
    setFormValue("channelESPNow", preferences.channelESPNow);
    setFormValue("boardIdESPNow", preferences.boardIdESPNow);
    setFormValue("peerESPNowAddress", preferences.peerESPNowAddress);
    setFormValue("neopixBright", preferences.neopixBright);
    setFormValue("selNeopxType", preferences.selNeopxType);
    setFormCheckbox("activeBLE", preferences.activeBLE);
    if (isBTHomeSupported()) {
        setFormCheckbox("activeBTHome", preferences.activeBTHome);
        setFormCheckbox("bthomeEncryption", preferences.bthomeEncryption);
        const bindKeyInput = document.getElementById("bthomeBindKey");
        if (bindKeyInput) {
            if (typeof preferences.bthomeBindKey === 'string' && preferences.bthomeBindKey.trim()) {
                showBTHomeBindKey(preferences.bthomeBindKey, 'Bind key loaded from backup. Save to persist it.');
            } else {
                bindKeyInput.value = "";
                bindKeyInput.type = "password";
                bindKeyInput.placeholder = "Stored key hidden";
                setBTHomeKeyStatus('The stored key is not loaded into this page.');
            }
        }
        // [BTHOME-SENSEL] capture the per-sensor descriptor list and render the selection UI.
        if (Array.isArray(preferences.bthomeSensors)) {
            bthomeSensorDescriptors = preferences.bthomeSensors;
        } else if (preferences.bthomeSensors && typeof preferences.bthomeSensors === 'object') {
            // Preference backups contain the writable {key: bool} shape rather than
            // the read-only descriptor array returned by the device. Preserve the
            // current descriptors and restore only selections that are available.
            bthomeSensorDescriptors = restoreBTHomeSensorSelection(
                bthomeSensorDescriptors,
                preferences.bthomeSensors
            );
        }
        bthomeBudgetMax = (typeof preferences.bthomeBudgetMax === 'number') ? preferences.bthomeBudgetMax : 24;
        renderBTHomeSensors();
    }
    setFormCheckbox("activeMQTT", preferences.activeMQTT);
    setFormCheckbox("activeESPNOW", preferences.activeESPNOW);
    setFormValue("mqttClientId", preferences.mqttClientId);
    setFormCheckbox("mqttShowInCon", preferences.mqttShowInCon);
    setFormValue("rootTopic", preferences.rootTopic);
    setFormValue("mqttBroker", preferences.mqttBroker);
    setFormValue("mqttUser", preferences.mqttUser);
    if (relaxedSecurity) setFormValue("mqttPass", preferences.mqttPass);
    setFormCheckbox("hasBattery", preferences.hasBattery);
    setFormValue("batDischgd", preferences.batDischgd);
    setFormValue("batChargd", preferences.batChargd);
    setFormValue("vRef", preferences.vRef);
    setFormValue("tToDispOff", preferences.tToDispOff);
    setFormValue("tToPubMQTT", preferences.tToPubMQTT);
    setFormValue("tToPubESPNow", preferences.tToPubESPNow);
    setFormValue("tKeepAlMQTT", preferences.tKeepAlMQTT);
    setFormValue("tKeepAlESPNow", preferences.tKeepAlESPNow);
    // Only sent by boards whose display supports choosing the values
    if (preferences.dispMain !== undefined) {
        document.getElementById("displayValues").classList.remove("hidden");
        displayValueIds.forEach(id => setFormValue(id, preferences[id]));
    }
    if (preferences.dispScreen !== undefined) document.getElementById("screensSection").classList.remove("hidden");
    setFormCheckbox("showTemp", preferences.showTemp);
    setFormCheckbox("showHumidity", preferences.showHumidity);
    setFormCheckbox("showBattery", preferences.showBattery);
    setFormCheckbox("showStatusIcons", preferences.showStatusIcons);
    setFormCheckbox("wakeOnCO2Alert", preferences.wakeOnCO2Alert);
    setFormCheckbox("showCO2", preferences.showCO2);
    setFormCheckbox("dispOffOnExP", preferences.dispOffOnExP);
    setFormCheckbox("displayReverse", preferences.displayReverse);
    setFormValue("DisplayBright", preferences.DisplayBright);
    setFormCheckbox("debugSensors", preferences.debugSensors);
    setFormValue("toneBzrBeep", preferences.toneBzrBeep);
    setFormValue("durBzrBeep", preferences.durBzrBeep);
    setFormValue("timeBtwnBzr", preferences.timeBtwnBzr);

    // New fields for Captive Portal
    if (preferences.cpNoTimeout !== undefined) {
        setFormCheckbox("cpNoTimeout", preferences.cpNoTimeout);
    }
    if (preferences.cpRelaxedSec !== undefined) {
        setFormCheckbox("cpRelaxedSec", preferences.cpRelaxedSec);
    }
    if (preferences.cpDebug !== undefined) {
        setFormCheckbox("cpDebug", preferences.cpDebug);
    }
    if (preferences.cpWaitTime !== undefined) {
        setFormValue("cpWaitTime", preferences.cpWaitTime);
    }

    toggleVisibility('activeWIFI', 'wifiNetworks', (isChecked) => {
        document.getElementById('mqttConfig').style.display = isChecked ? 'block' : 'none';
    });
    toggleVisibility('activeMQTT', 'mqttConfig');
    toggleVisibility('activeESPNOW', 'espNowConfig', (isChecked) => setSectionVisibility('espNowConfig', isChecked));
    toggleVisibility('activeBTHome', 'bthomeConfig');
    toggleVisibility('useStaticIP', 'staticIPSettings');

    // Handle dependencies after form is populated
    handleWiFiMQTTDependency();
    applyFeatureVisibility();
}

/**
 * Fetches preferences data from the server and populates the form.
 */
function loadPreferencesFromServer() {
    return fetch('/getActualSettingsAsJson' + (relaxedSecurity ? '?relaxedSecurity=true' : ''))
        .then(response => response.json())
        .then(preferences => {
            if (preferencesDebug) console.log('Get preferences from server response:', preferences);
            populateFormWithPreferences(preferences);
        })
        .catch(error => console.error('Error retrieving preferences:', error));
}

/**
 * Collects preferences data from the form.
 * @returns {Object} - The collected preferences data.
 */
function setBTHomeSupportVisibility(isSupported) {
    setFormGroupVisibility("activeBTHome", isSupported);
    const activeBTHome = document.getElementById("activeBTHome");
    setSectionVisibility("bthomeConfig", isSupported && !!(activeBTHome && activeBTHome.checked));
    updateBTHomeControlsState();
}

function isBTHomeSupported() {
    return (!featuresLoaded || features.SUPPORT_BLE) &&
           (features.SUPPORT_BTHOME_BLE || supportBTHomeBLE);
}

function updateBTHomeControlsState() {
    const bthomeCheckbox = document.getElementById("activeBTHome");
    const encryptionCheckbox = document.getElementById("bthomeEncryption");
    const bindKeyInput = document.getElementById("bthomeBindKey");
    const revealButton = document.getElementById("bthomeKeyReveal");
    const copyButton = document.getElementById("bthomeKeyCopy");
    const regenerateButton = document.getElementById("bthomeKeyRegenerate");
    const bindKeyGroup = document.getElementById("bthomeBindKeyGroup");
    const bthomeSupported = isBTHomeSupported();
    const bthomeActive = bthomeSupported && !!(bthomeCheckbox && bthomeCheckbox.checked);
    const encryptionActive = bthomeActive && !!(encryptionCheckbox && encryptionCheckbox.checked);

    if (bthomeCheckbox) bthomeCheckbox.disabled = !bthomeSupported;
    if (encryptionCheckbox) encryptionCheckbox.disabled = !bthomeActive;
    if (bindKeyGroup) bindKeyGroup.classList.toggle("hidden", !encryptionActive);
    if (bindKeyInput) bindKeyInput.disabled = !encryptionActive;
    if (revealButton) revealButton.disabled = !encryptionActive;
    if (regenerateButton) regenerateButton.disabled = !encryptionActive;
    if (copyButton) copyButton.disabled = !encryptionActive || !bindKeyInput || !bindKeyInput.value;

    if (!encryptionActive && bindKeyInput) {
        bindKeyInput.value = "";
        bindKeyInput.type = "password";
        bindKeyInput.placeholder = "Stored key hidden";
        setBTHomeKeyStatus("Enable BTHome encryption to reveal or replace the bind key.");
    }

    // [BTHOME-SENSEL] show the sensor-selection list only while BTHome is active.
    const sensorsGroup = document.getElementById("bthomeSensorsGroup");
    if (sensorsGroup) sensorsGroup.classList.toggle("hidden", !bthomeActive);
    updateBTHomeBudgetHint();
}

// [BTHOME-SENSEL] ----- BTHome sensor-selection UI -----
// Mirrors the firmware budget logic: 24-byte service data minus framing overhead
// (3 plain: device-info + packet-id; 9 encrypted: device-info + counter + MIC).
function bthomeComputeFit(encrypted) {
    const budget = Math.max(0, bthomeBudgetMax - (encrypted ? 9 : 3));
    const checked = {};
    document.querySelectorAll('#bthomeSensorsList input[type=checkbox]').forEach((cb) => {
        checked[cb.dataset.key] = cb.checked;
    });
    const allSelected = bthomeSensorDescriptors.filter((d) => checked[d.key]);
    const items = allSelected
        .filter((d) => d.available && d.valid !== false)
        .slice()
        .sort((a, b) => a.prio - b.prio);
    let used = 0, fitted = 0;
    const dropped = [];
    items.forEach((d) => {
        if (used + d.bytes <= budget) {
            used += d.bytes;
            fitted++;
        } else {
            dropped.push(d);
        }
    });
    const unavailableAll = allSelected.filter((d) => !d.available);
    return {
        used,
        budget,
        fitted,
        selected: allSelected.length,
        eligible: items.length,
        // Split unavailable so the hint isn't ambiguous: "not detected" (no sensor)
        // vs "not advertised in low-power mode" (present, but blocked on wake).
        unavailable: unavailableAll.filter((d) => d.unavailableReason !== 'lowpower'),
        lowpower: unavailableAll.filter((d) => d.unavailableReason === 'lowpower'),
        invalid: allSelected.filter((d) => d.available && d.valid === false),
        dropped
    };
}

function updateBTHomeBudgetHint() {
    const hint = document.getElementById('bthomeBudgetHint');
    if (!hint) return;
    const enc = document.getElementById('bthomeEncryption');
    const encrypted = !!(enc && enc.checked);
    const fit = bthomeComputeFit(encrypted);
    let msg = 'Payload: ' + fit.used + '/' + fit.budget + ' bytes; ' + fit.fitted + ' of ' + fit.eligible +
              ' currently eligible values fit (' + (encrypted ? 'encrypted' : 'plain') + ').';
    if (fit.unavailable.length) msg += ' Not detected; selection retained: ' + fit.unavailable.map((d) => d.label).join(', ') + '.';
    if (fit.lowpower.length) msg += ' Not advertised in low-power mode; selection retained: ' + fit.lowpower.map((d) => d.label).join(', ') + '.';
    if (fit.invalid.length) msg += ' No valid reading: ' + fit.invalid.map((d) => d.label).join(', ') + '.';
    if (fit.dropped.length) msg += ' Selected but omitted by payload budget: ' + fit.dropped.map((d) => d.label).join(', ') + '.';
    hint.textContent = msg;
}

function enforceBTHomeBudget() {
    const enc = document.getElementById('bthomeEncryption');
    const encrypted = !!(enc && enc.checked);
    document.querySelectorAll('#bthomeSensorsList .bthome-sensor-item.dropped').forEach((item) => {
        item.classList.remove('dropped');
        const status = item.querySelector('.bthome-sensor-runtime-status');
        if (status && status.dataset.budgetStatus === 'true') {
            status.textContent = '';
            status.dataset.budgetStatus = 'false';
        }
    });

    const fit = bthomeComputeFit(encrypted);
    fit.dropped.forEach((d) => {
        const cb = document.getElementById('bthomeSel_' + d.key);
        if (cb) {
            const item = cb.closest('.bthome-sensor-item');
            if (item) {
                item.classList.add('dropped');
                const status = item.querySelector('.bthome-sensor-runtime-status');
                if (status) {
                    status.textContent = ' (selected; skipped because payload is full)';
                    status.dataset.budgetStatus = 'true';
                }
            }
        }
    });

    const hint = document.getElementById('bthomeBudgetHint');
    if (!hint) return;
    let msg = 'Payload: ' + fit.used + '/' + fit.budget + ' bytes; ' +
              fit.fitted + ' of ' + fit.eligible + ' currently eligible values fit (' +
              (encrypted ? 'encrypted' : 'plain') + ').';
    if (fit.unavailable.length) {
        msg += ' Not detected; selection retained: ' + fit.unavailable.map((d) => d.label).join(', ') + '.';
    }
    if (fit.lowpower.length) {
        msg += ' Not advertised in low-power mode; selection retained: ' + fit.lowpower.map((d) => d.label).join(', ') + '.';
    }
    if (fit.invalid.length) {
        msg += ' No valid reading; not currently sent: ' + fit.invalid.map((d) => d.label).join(', ') + '.';
    }
    if (fit.dropped.length) {
        msg += ' Selected but omitted by payload budget: ' +
               fit.dropped.map((d) => d.label).join(', ') + '.';
    }
    hint.textContent = msg;
}

function appendBTHomeTooltip(parent, text) {
    const icon = document.createElement('span');
    icon.className = 'tooltip-icon';
    icon.innerHTML = '<svg viewBox="0 0 512 512" width="14" height="14" fill="currentColor"><path d="M256 0a256 256 0 1 0 0 512A256 256 0 1 0 256 0zM216 336h24V272H216c-13.3 0-24-10.7-24-24s10.7-24 24-24h48c13.3 0 24 10.7 24 24v88h8c13.3 0 24 10.7 24 24s-10.7 24-24 24H216c-13.3 0-24-10.7-24-24s10.7-24 24-24zm40-208a32 32 0 1 1 0 64 32 32 0 1 1 0-64z"/></svg>';
    const tooltip = document.createElement('span');
    tooltip.className = 'tooltip-text';
    tooltip.textContent = text;
    parent.appendChild(icon);
    parent.appendChild(tooltip);
}

function renderBTHomeSensors() {
    const list = document.getElementById('bthomeSensorsList');
    if (!list) return;
    list.innerHTML = '';
    let lowPowerNote = false;    // show the "*" footnote only when something is low-power-blocked
    let notDetectedNote = false; // show the "†" footnote only when a sensor is absent
    const groups = [
        { key: 'core', label: 'Core', tip: 'Primary native BTHome measurements. These have the highest payload priority.' },
        { key: 'optional', label: 'Optional', tip: 'Additional native BTHome measurements. Temporarily unavailable selections are retained and resume automatically.' },
        { key: 'nonnative', label: 'No BTHome object', tip: 'PM1.0 and PM4.0 use non-standard IDs 0xEE/0xEF, are emitted last, and are not parsed by Home Assistant.' }
    ];
    if (bthomeSensorDescriptors.length === 0) {
        list.textContent = 'No BTHome sensor descriptors reported.';
    } else {
        groups.forEach((group) => {
            const descriptors = bthomeSensorDescriptors
                .filter((d) => d.group === group.key)
                // Hide a not-detected sensor unless it is low-power-blocked or was
                // previously selected: an absent, unselected sensor has nothing to
                // show or do, so it just clutters the list.
                .filter((d) => d.available || d.unavailableReason === 'lowpower' || d.selected)
                .sort((a, b) => a.prio - b.prio);
            if (descriptors.length === 0) return;  // skip groups left empty after hiding

            const section = document.createElement('section');
            section.className = 'bthome-sensor-group';
            const heading = document.createElement('div');
            heading.className = 'bthome-sensor-group-heading';
            heading.appendChild(document.createTextNode(group.label));
            appendBTHomeTooltip(heading, group.tip);
            section.appendChild(heading);
            const items = document.createElement('div');
            items.className = 'bthome-sensor-group-items';

            descriptors.forEach((d) => {
            const wrapper = document.createElement('label');
            wrapper.className = 'bthome-sensor-item';
            if (!d.available) wrapper.classList.add('unavailable');
            if (d.available && d.valid === false) wrapper.classList.add('invalid');
            if (d.native === false || d.group === 'nonnative') wrapper.classList.add('nonnative');
            const cb = document.createElement('input');
            cb.type = 'checkbox';
            cb.id = 'bthomeSel_' + d.key;
            cb.dataset.key = d.key;
            cb.dataset.available = d.available ? 'true' : 'false';
            cb.checked = !!d.selected;
            cb.addEventListener('change', enforceBTHomeBudget);
            wrapper.appendChild(cb);
            let suffix = ' (' + d.bytes + ' B)';
            if (!d.available) {
                if (d.unavailableReason === 'lowpower') {
                    // Compact marker + footnote (full text is too wide, esp. on mobile).
                    wrapper.classList.add('lowpower');
                    suffix += ' *';
                    lowPowerNote = true;
                } else {
                    // Not detected (hardware missing): only reaches here when the
                    // sensor was previously selected (unselected ones are filtered
                    // out above). Distinct red style + "†" to separate it from the
                    // amber low-power case. Dropping is one-way: once unchecked it
                    // locks, so an absent sensor can't be re-added until detected.
                    wrapper.classList.add('notdetected');
                    cb.disabled = !d.selected;
                    if (!cb.disabled) {
                        cb.addEventListener('change', function () { if (!this.checked) this.disabled = true; });
                    }
                    suffix += ' †';
                    notDetectedNote = true;
                }
            }
            else if (d.valid === false) suffix += ' (no valid reading; not currently sent)';
            if (d.native === false || d.group === 'nonnative') suffix += ' (no BTHome object — not parsed by HA)';
            wrapper.appendChild(document.createTextNode(' ' + d.label + suffix));
            const runtimeStatus = document.createElement('span');
            runtimeStatus.className = 'bthome-sensor-runtime-status';
            runtimeStatus.dataset.budgetStatus = 'false';
            wrapper.appendChild(runtimeStatus);
            items.appendChild(wrapper);
            });
            section.appendChild(items);
            list.appendChild(section);
        });
    }
    if (notDetectedNote) {
        const note = document.createElement('div');
        note.className = 'bthome-sensor-footnote notdetected';
        note.textContent = '† Not detected (sensor missing) — shown because it was selected; uncheck to drop it. Re-adding needs the sensor present.';
        list.appendChild(note);
    }
    if (lowPowerNote) {
        const note = document.createElement('div');
        note.className = 'bthome-sensor-footnote lowpower';
        note.textContent = '* Not advertised in low-power mode; selection retained and resumes in high-performance mode.';
        list.appendChild(note);
    }
    enforceBTHomeBudget();
}

function collectBTHomeSensorSelection() {
    const sel = {};
    document.querySelectorAll('#bthomeSensorsList input[type=checkbox]').forEach((cb) => {
        sel[cb.dataset.key] = cb.checked;
    });
    return sel;
}

function setFormGroupVisibility(elementId, isVisible) {
    const element = document.getElementById(elementId);
    const formGroup = element ? element.closest(".form-group") : null;
    if (formGroup) formGroup.classList.toggle("hidden", !isVisible);
    if (element && !isVisible && element.type === 'checkbox') {
        element.checked = false;
        element.disabled = true;
    } else if (element) {
        element.disabled = false;
    }
}

function setSectionVisibility(elementId, isVisible) {
    const element = document.getElementById(elementId);
    if (element) element.classList.toggle("hidden", !isVisible);
}

function applyFeatureVisibility() {
    if (!featuresLoaded) return;

    const activeMQTT = document.getElementById("activeMQTT");
    const activeESPNOW = document.getElementById("activeESPNOW");

    setFormGroupVisibility("activeBLE", features.SUPPORT_BLE);
    setBTHomeSupportVisibility(isBTHomeSupported());
    setFormGroupVisibility("tempOffsetLP", features.SUPPORT_LOW_POWER);
    setFormGroupVisibility("activeMQTT", features.SUPPORT_MQTT);
    setFormGroupVisibility("activeESPNOW", features.SUPPORT_ESPNOW);
    setFormGroupVisibility("mqttShowInCon", features.SUPPORT_MQTT);
    setSectionVisibility("mqttConfig", features.SUPPORT_MQTT && !!(activeMQTT && activeMQTT.checked));
    setSectionVisibility("espNowConfig", features.SUPPORT_ESPNOW && !!(activeESPNOW && activeESPNOW.checked));
    const activeBTHome = document.getElementById("activeBTHome");
    setSectionVisibility("bthomeConfig", isBTHomeSupported() && !!(activeBTHome && activeBTHome.checked));
    setSectionVisibility("lowPowerSection", features.SUPPORT_LOW_POWER);
}

function normalizeBTHomeBindKey(value) {
    return String(value || '').trim().replace(/[\s:-]/g, '').toLowerCase();
}

function validateBTHomeBindKey(value) {
    if (!value) return '';
    const normalizedValue = normalizeBTHomeBindKey(value);
    if (!/^[0-9a-f]{32}$/.test(normalizedValue)) {
        throw new Error('BTHome bind key must be exactly 32 hexadecimal characters.');
    }

    return normalizedValue;
}

function setBTHomeKeyStatus(message) {
    const status = document.getElementById('bthomeKeyStatus');
    if (status) status.textContent = message;
}

function showBTHomeBindKey(key, message) {
    const input = document.getElementById('bthomeBindKey');
    if (!input) return;
    input.value = validateBTHomeBindKey(key);
    input.type = 'text';
    input.placeholder = '';
    setBTHomeKeyStatus(message);
    updateBTHomeControlsState();
}

async function revealBTHomeBindKey() {
    if (!window.confirm('Reveal the BTHome bind key on this screen? Only continue on a trusted local network.')) return;
    const response = await fetch('/getBTHomeBindKey', {
        method: 'POST',
        cache: 'no-store',
        headers: { 'Cache-Control': 'no-store' }
    });
    if (!response.ok) throw new Error('Could not retrieve the BTHome bind key.');
    const data = await response.json();
    showBTHomeBindKey(data.bthomeBindKey, 'Current key revealed. Saving is not required unless you edit it.');
}

async function copyBTHomeBindKey() {
    const input = document.getElementById('bthomeBindKey');
    if (!input || !input.value) return;
    await navigator.clipboard.writeText(validateBTHomeBindKey(input.value));
    setBTHomeKeyStatus('Bind key copied to the clipboard.');
}

function regenerateBTHomeBindKey() {
    if (!window.crypto || typeof window.crypto.getRandomValues !== 'function') {
        alert('Secure Web Crypto is unavailable. The bind key was not regenerated.');
        return;
    }
    if (!window.confirm('Generate a new BTHome bind key? It is not stored until Save succeeds, and Home Assistant must be updated afterward.')) return;

    const bytes = new Uint8Array(16);
    window.crypto.getRandomValues(bytes);
    const key = Array.from(bytes, (value) => value.toString(16).padStart(2, '0')).join('');
    showBTHomeBindKey(key, 'New key staged. Save preferences, then update the key in Home Assistant.');
}

function collectPreferencesData() {
    try {
        const preferencesData = {};

        const setValue = (id, type = 'value') => {
            const element = document.getElementById(id);
            if (element) {
                preferencesData[id] = (type === 'checked') ? element.checked : element.value;
                return true; // Successfully set value
            } else {
                console.warn(`Element with ID '${id}' not found.`);
                return false; // Element not found
            }
        };

        // Setting values for preferencesData
        setValue("customCalValue");
        setValue("tempOffset");
        if (!featuresLoaded || features.SUPPORT_LOW_POWER) setValue("tempOffsetLP");
        setValue("altitudeMeters");
        setValue("autoSelfCal", 'checked');
        setValue("co2OrangeRange");
        setValue("co2RedRange");
        setValue("DisplayBright");
        setValue("neopixBright");
        setValue("selNeopxType");
        if (!featuresLoaded || features.SUPPORT_BLE) setValue("activeBLE", 'checked');
        if (isBTHomeSupported()) {
            setValue("activeBTHome", 'checked');
            setValue("bthomeEncryption", 'checked');
            const bindKeyInput = document.getElementById("bthomeBindKey");
            if (bindKeyInput && bindKeyInput.value.trim()) {
                preferencesData.bthomeBindKey = validateBTHomeBindKey(bindKeyInput.value);
            }
            preferencesData.bthomeSensors = collectBTHomeSensorSelection();  // [BTHOME-SENSEL]
        }
        if (features.SUPPORT_BLE || isBTHomeSupported()) {
            preferencesData.enableBLE = !!(preferencesData.activeBLE || preferencesData.activeBTHome);
        }
        setValue("activeWIFI", 'checked');
        if (!featuresLoaded || features.SUPPORT_MQTT) setValue("activeMQTT", 'checked');
        if (!featuresLoaded || features.SUPPORT_ESPNOW) setValue("activeESPNOW", 'checked');
        if (!featuresLoaded || features.SUPPORT_MQTT) setValue("rootTopic");
        setValue("hasBattery", 'checked');
        setValue("batDischgd");
        setValue("batChargd");
        setValue("vRef");
        setValue("tToDispOff");
        if (!featuresLoaded || features.SUPPORT_MQTT) setValue("tToPubMQTT");
        if (!featuresLoaded || features.SUPPORT_ESPNOW) setValue("tToPubESPNow");
        if (!featuresLoaded || features.SUPPORT_MQTT) setValue("tKeepAlMQTT");
        if (!featuresLoaded || features.SUPPORT_ESPNOW) setValue("tKeepAlESPNow");
        setValue("dispOffOnExP", 'checked');
        setValue("wifiSSID");
        setValue("hostName");
        setValue("useStaticIP", 'checked');
        setValue("staticIP");
        setValue("gateway");
        setValue("subnet");
        setValue("dns1");
        setValue("dns2");
        setValue("selCO2Sensor");
        setValue("debugSensors", 'checked');
        setValue("displayReverse", 'checked');
        setValue("showFahrenheit", 'checked');
        setValue("measurementInterval");
        setValue("outModeRelay", 'checked');
        setValue("channelESPNow");
        setValue("boardIdESPNow");
        setValue("peerESPNowAddress");
        if (!document.getElementById("displayValues").classList.contains("hidden")) displayValueIds.forEach(id => setValue(id));
        setValue("showTemp", 'checked');
        setValue("showHumidity", 'checked');
        setValue("showBattery", 'checked');
        setValue("showStatusIcons", 'checked');
        setValue("wakeOnCO2Alert", 'checked');
        setValue("showCO2", 'checked');
        if (!featuresLoaded || features.SUPPORT_MQTT) {
            setValue("mqttClientId");
            if (!featuresLoaded || features.SUPPORT_MQTT) setValue("mqttShowInCon", 'checked');
            setValue("mqttBroker");
            setValue("mqttUser");
        }
        setValue("toneBzrBeep");
        setValue("durBzrBeep");
        setValue("timeBtwnBzr");

        if (relaxedSecurity) {
            setValue("wifiPass");
            if (!featuresLoaded || features.SUPPORT_MQTT) setValue("mqttPass");
        }

        // New fields for Captive Portal
        setValue("cpNoTimeout", 'checked');
        setValue("cpRelaxedSec", 'checked');
        setValue("cpDebug", 'checked');
        setValue("cpWaitTime");

        console.log("Collected preferences data:", preferencesData);

        return preferencesData;
    } catch (error) {
        console.error("Error collecting preferences data:", error);
        alert(error.message || "An error occurred while collecting preferences data. Please check the console for details.");
        throw error; // Re-throw the error after logging it
    }
}

/**
 * Saves preferences to the server.
 */
function savePreferences() {
    if (!settingsLoaded) {
        console.warn("The settings have not loaded, nothing is saved.");
        return;
    }
    const intervalInput = document.getElementById("measurementInterval");
    if (!intervalInput.checkValidity()) {
        alert(`Not saved. The Measurement Interval must be a whole number of seconds between ${intervalInput.min || 2} and ${intervalInput.max || 3600}.`);
        return;
    }
    const preferencesData = collectPreferencesData();
    if (preferencesDebug) console.log("Sending preferences to server:", preferencesData);

    showSavingResult(postSettings('/savePreferences', preferencesData)).then(saved => {
        if (saved && preferencesData.bthomeBindKey) {
            setBTHomeKeyStatus('Bind key saved. Update Home Assistant if this key changed.');
        }
    });
}

/**
 * Reads the installed screens, one at a time, and the order and use of all of them.
 * @returns {Promise<Object|undefined>} The files by the name of their place, and the settings.
 */
async function readScreensBackup() {
    if (document.getElementById("screensSection").classList.contains("hidden")) return undefined;
    const read = async url => {
        const response = await fetchWithTimeout(url, {}, 8000);
        if (!response.ok) throw new Error(`${url}: HTTP ${response.status}`);
        return response.json();
    };
    const device = await read('/api/screens');
    const files = {};
    for (const { screen, builtIn } of device.screens) {
        if (!builtIn) files[screen] = await read(`/api/screens/file?screen=${screen}`);
    }
    return {
        files,
        settings: {
            scrList: device.screens.map(item => `${item.screen}:${item.shown ? item.seconds : 'off'}`).join(','),
            dispScreen: device.normal,
            dispReturn: device.returnTime,
            dispCarousel: Number(device.carousel),
            carouselCO2: Number(device.stayOnCO2)
        }
    };
}

/**
 * Backs up preferences by saving them to a JSON file, with the installed screens.
 */
async function backupPreferences() {
    if (!settingsLoaded) return;
    const preferencesData = collectPreferencesData();
    try {
        const screens = await readScreensBackup();
        if (screens) preferencesData.screens = screens;
    } catch (error) {
        console.error('Error reading the screens:', error);
        if (!confirm('Could not read the screens of the display. Save the backup without them?')) return;
    }
    const jsonData = JSON.stringify(preferencesData);
    const blob = new Blob([jsonData], { type: 'application/json' });
    const a = document.createElement('a');

    a.href = URL.createObjectURL(blob);
    a.download = 'preferences_backup.json';
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);

    alert('Preferences backup completed successfully!');
}

/**
 * Installs the screens of a backup, each one in its place, and then their order and use. The device checks each file.
 * @param {Object} [screens] - What readScreensBackup() returned.
 */
async function restoreScreens(screens) {
    if (!screens || !screens.settings) return;
    if (document.getElementById("screensSection").classList.contains("hidden")) {
        alert('This device does not support the screens of the backup. They are not restored.');
        return;
    }
    const files = Object.entries(screens.files || {});
    const names = files.map(([, file]) => file.name).join(', ');
    if (!confirm(`Restore now the screens of the display${names ? ` (${names})` : ''} and their settings? The files replace the ones installed in the same places.`)) return;
    const results = [];
    for (const [place, file] of files) {
        let result;
        try {
            const response = await fetchWithTimeout(`/api/screens/upload?screen=${encodeURIComponent(place)}`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(file)
            }, 15000);
            result = await response.json();
        } catch (error) {
            console.error('Error installing a screen:', error);
            result = { error: 'no answer' };
        }
        const item = result.item ? ` in item ${result.item}` : '';
        results.push(`${file.name}: ${result.ok ? 'installed' : `not installed (${result.error}${item})`}`);
    }
    const saved = await postSettings('/savePreferences', screens.settings).then(() => true, () => false);
    results.push(`Order and use: ${saved ? 'restored' : 'not restored'}`);
    alert(`Screens:\n${results.join('\n')}\n\nThe rest of the preferences are in the form: press Save to keep them.`);
}

/**
 * Restores preferences from the provided JSON data.
 * @param {string} preferencesData - The JSON string containing preferences data.
 */
function restorePreferencesFromData(preferencesData) {
    const preferences = JSON.parse(preferencesData);
    populateFormWithPreferences(preferences);
    restoreScreens(preferences.screens);
}

/**
 * Triggers file input click event to restore preferences from a file.
 */
function chooseFileAndRestore() {
    document.getElementById('fileInput').click();
}

/**
 * Handles file selection for restoring preferences.
 * @param {Event} event - The file selection event.
 */
function handleFileSelection(event) {
    const file = event.target.files[0];
    if (file) {
        const reader = new FileReader();
        reader.readAsText(file, 'UTF-8');
        reader.onload = (evt) => {
            const preferencesData = evt.target.result;
            try {
                restorePreferencesFromData(preferencesData);
            } catch (error) {
                console.error("Error restoring the backup:", error);
                hidePopup();
                alert("This file is not a valid backup of the preferences.");
                return;
            }
            showPopup("Backup loaded in the form. Press Save to keep it.", 10000);
        };
        reader.onerror = (evt) => {
            console.error("Error reading file:", evt.target.error);
            alert("Error reading file. Please try again.");
        };
    }
}

/**
 * Toggles the visibility of an element based on a checkbox state and handles subdependencies.
 * @param {string} checkboxId - The ID of the checkbox.
 * @param {string} elementId - The ID of the element to toggle.
 * @param {function} [callback] - Optional callback function to handle additional dependencies.
 */
function toggleVisibility(checkboxId, elementId, callback) {
    const checkbox = document.getElementById(checkboxId);
    const element = document.getElementById(elementId);

    if (!checkbox || !element) {
        console.error(`Checkbox or element not found: ${checkboxId}, ${elementId}`);
        return;
    }

    const toggleElement = () => {
        element.style.display = checkbox.checked ? 'block' : 'none';
        if (callback) callback(checkbox.checked);
    };

    toggleElement();
    checkbox.addEventListener('change', toggleElement);
}

/**
 * Ensures that MQTT is disabled when WiFi is disabled, and enabled when WiFi is enabled.
 */
function handleWiFiMQTTDependency() {
    const wifiCheckbox = document.getElementById('activeWIFI');
    const mqttCheckbox = document.getElementById('activeMQTT');

    if (!wifiCheckbox || !mqttCheckbox) {
        console.error('Checkboxes not found: activeWIFI, activeMQTT');
        return;
    }

    const updateMQTTState = () => {
        if ((featuresLoaded && !features.SUPPORT_MQTT) || !wifiCheckbox.checked) {
            mqttCheckbox.checked = false;
            mqttCheckbox.disabled = true;
            document.getElementById('mqttConfig').style.display = 'none';
        } else {
            mqttCheckbox.disabled = false;
        }
    };

    const updateWiFiState = () => {
        if (mqttCheckbox.checked) {
            wifiCheckbox.checked = true;
        }
        toggleVisibility('activeMQTT', 'mqttConfig');
        applyFeatureVisibility();
    };

    wifiCheckbox.addEventListener('change', updateMQTTState);
    mqttCheckbox.addEventListener('change', updateWiFiState);

    // Initial call to set the correct state on page load
    updateMQTTState();
    updateWiFiState();
}

/**
 * Updates the battery voltage displayed on the page.
 */
function updateBatteryVoltage(voltage) {
    document.getElementById('currentVoltage').textContent = voltage + ' Volts';
}

function fetchAndUpdateBatteryVoltage() {
    readBatteryVoltage()
        .then(voltage => {
            updateBatteryVoltage(voltage);
        })
        .catch(error => {
            console.error('Error updating battery voltage:', error);
        });
}

/**
 * Updates the VRef value on the server.
 */
function updateVRef() {
    const vRefValue = document.getElementById('vRef').value;
    fetch(`/settings?SetVRef=${vRefValue}`)
        .then(response => {
            if (!response.ok) throw new Error('Error updating VRef');
            console.log('VRef updated successfully');
        })
        .catch(error => console.error('Error updating VRef:', error));
}

/**
 * Enables or disables password fields based on the relaxed security mode.
 */
function handlePasswordFields() {
    const inputField = document.getElementById("wifiSSID");
    const passwordFields = document.querySelectorAll('input[type=password]:not([data-bthome-key])');

    passwordFields.forEach(field => {
        if (relaxedSecurity) {
            field.removeAttribute('disabled');
            if (preferencesDebug) console.log(`Field ${field.id} enabled`);
        } else {
            field.disabled = true;
            field.value = '';
            field.placeholder = "Password (disabled)";
            if (preferencesDebug) console.log(`Field ${field.id} disabled`);
        }
    });

    if (relaxedSecurity) {
        inputField.removeAttribute('readonly');
    } else {
        inputField.setAttribute('readonly', 'readonly');
    }
}

function calibrateSensor(calibrationValue) {
    // The device checks the value: the valid ones depend on the sensor
    fetch(`/settings?CalibrateCO2=${calibrationValue}`)
        .then((response) => response.text())
        .then((text) => showPopup(text))
        .catch((error) => showPopup('Error: ' + error.message));
}

/**
 * Handles the calibration wizard functionality.
 */
function handleCalibrationWizard() {
    const calibrateButton = document.getElementById("calibrateButton");
    const calibrationModal = document.getElementById("calibrationModal");
    const countdownModal = document.getElementById("countdownModal");
    const closeSpan = document.querySelector(".close");
    const acknowledgeCheckbox = document.getElementById("acknowledgeCheckbox");
    const acknowledgeLabel = document.getElementById("acknowledgeLabel");
    const calibrateNowButton = document.getElementById("calibrateNowButton");
    const countdownSpan = document.getElementById("countdown");
    const currentCO2ValueSpan = document.getElementById("currentCO2Value");

    // Declared explicitly to avoid implicit global
    let updateCO2Interval = null;

    // Function to fetch current CO2 value from /readCO2 endpoint as text
    function getCurrentCO2Value() {
        fetchWithTimeout('/readCO2', {}, 5000)
            .then((response) => response.text())
            .then((data) => {
                let co2Value = parseFloat(data);
                document.getElementById("currentCO2Value").textContent =
                    co2Value.toFixed(0);
            })
            .catch((error) => {
                console.error("Error fetching CO2 data", error);
            });
    }

    // Function to change text color when "Calibrate Now" button is clicked without acknowledging
    function changeTextColor() {
        acknowledgeLabel.style.color = "var(--unchecked-font-color)";
    }

    calibrateButton.addEventListener("click", () => {
        // Uncheck the acknowledge checkbox when modal is opened
        acknowledgeCheckbox.checked = false;
        calibrationModal.style.display = "block";
        // Set the custom calibration value input to the current custom calibration value
        const customCalibrationValueInput = document.getElementById(
            "modalCustomCalibrationValueInput"
        );
        customCalibrationValueInput.value =
            document.getElementById("customCalValue").value;
        customCalibrationValueInput.readOnly = false;
        // Some sensors always calibrate to the same value
        fetchWithTimeout('/getCalibrationStatus', {}, 5000)
            .then((response) => response.json())
            .then((status) => {
                if (!status.calibrationFixedPpm) return;
                customCalibrationValueInput.value = status.calibrationFixedPpm;
                customCalibrationValueInput.readOnly = true;
            })
            .catch((error) => console.error("Error fetching the calibration limits", error));
        // Fetch current CO2 value when modal is opened
        getCurrentCO2Value();
        // Start interval to update CO2 value every 5 seconds
        updateCO2Interval = setInterval(getCurrentCO2Value, 5000);
    });

    closeSpan.addEventListener("click", () => {
        calibrationModal.style.display = "none";
        // Clear interval when modal is closed
        clearInterval(updateCO2Interval);
    });

    acknowledgeCheckbox.addEventListener("change", () => {
        // Reset text color when checkbox is checked
        if (acknowledgeCheckbox.checked) {
            acknowledgeLabel.style.color = ""; // Reset to default color
        }
    });

    calibrateNowButton.addEventListener("click", () => {
        if (!acknowledgeCheckbox.checked) {
            changeTextColor(); // Call the function to change text color
            return; // Exit function if checkbox is not acknowledged
        }

        calibrationModal.style.display = "none";
        countdownModal.style.display = "block";

        const customCalValue = parseInt(
            document.getElementById("modalCustomCalibrationValueInput").value,
            10
        );
        calibrateSensor(customCalValue);

        let countdown = 15;
        countdownSpan.textContent = countdown;

        const interval = setInterval(() => {
            countdown -= 1;
            countdownSpan.textContent = countdown;

            if (countdown <= 0) {
                clearInterval(interval);
                countdownModal.style.display = "none";
            }
        }, 1000);
    });

    window.addEventListener("click", (event) => {
        if (event.target == calibrationModal) {
            calibrationModal.style.display = "none";
            // Clear interval when modal is closed
            clearInterval(updateCO2Interval);
        }
    });
}

/**
 * Sanity Data form before Save 
 */
function sanityCheckData() {
    var txt_error = "";
    let errorMessage = document.getElementById('error-message');

    // Sanyty check for display brightness
    const inputDisplayBrightness = document.getElementById("DisplayBright");
    if (parseInt(inputDisplayBrightness.value) > parseInt(inputDisplayBrightness.max) || parseInt(inputDisplayBrightness.value) < parseInt(inputDisplayBrightness.min)) {
        inputDisplayBrightness.classList.remove('valid');
        inputDisplayBrightness.classList.add('error');

        if (parseInt(inputDisplayBrightness.value) > parseInt(inputDisplayBrightness.max)) inputDisplayBrightness.value = inputDisplayBrightness.max;
        if (parseInt(inputDisplayBrightness.value) < parseInt(inputDisplayBrightness.min)) inputDisplayBrightness.value = inputDisplayBrightness.min;

        txt_error = "Display Brightness value must be >=" + inputDisplayBrightness.min + " and <=" + inputDisplayBrightness.max;
        if (errorMessage) errorMessage.remove(); // Remove previous error messages
        errorMessage = document.createElement('div');
        errorMessage.id = 'error-message';
        errorMessage.className = 'form-error';
        errorMessage.textContent = txt_error;
        inputDisplayBrightness.insertAdjacentElement('afterend', errorMessage);
        if (preferencesDebug) console.log(txt_error);
        return false;
    } else {
        if (errorMessage) errorMessage.remove();
        inputDisplayBrightness.classList.remove('error');
        inputDisplayBrightness.classList.add('valid');
    }

    // Sanyty check for CO2 Orange and Red Range
    const inputco2OrangeRange = document.getElementById("co2OrangeRange");
    const inputco2RedRange = document.getElementById("co2RedRange");
    if (parseInt(inputco2OrangeRange.value) > parseInt(inputco2RedRange.value)) {
        inputco2RedRange.value = parseInt(inputco2OrangeRange.value) + 1;
        inputco2OrangeRange.classList.remove('valid');
        inputco2RedRange.classList.remove('valid');
        inputco2OrangeRange.classList.add('error');
        inputco2RedRange.classList.add('error');
        txt_error = "Red level must be greater than Orange level";
        if (errorMessage) errorMessage.remove(); // Remove previous error messages
        errorMessage = document.createElement('div');
        errorMessage.id = 'error-message';
        errorMessage.className = 'form-error';
        errorMessage.textContent = txt_error;
        inputco2RedRange.insertAdjacentElement('afterend', errorMessage);
        if (preferencesDebug) console.log(txt_error);
        return false;
    } else {
        if (errorMessage) errorMessage.remove();
        inputco2OrangeRange.classList.remove('error');
        inputco2RedRange.classList.remove('error');
        inputco2OrangeRange.classList.add('valid');
        inputco2RedRange.classList.add('valid');
    }
    return true;
}

/**
 * Runtime display reverse 
 */
function toggleDisplayReverse() {
    if (preferencesDebug) console.log("Toggle Display Reverse");
    fetch("/settings?ToggleDisplayReverse")
        .then(response => {
            if (!response.ok) throw new Error('Error reversing display');
            if (preferencesDebug) console.log('Toggle Display Reverse successfully');
        })
        .catch(error => console.error('Error Toggling Display Reverse:', error));
}

/**
 * Runtime display brightness 
 */
function setDisplayBrightness() {
    const inputDisplayBrightness = document.getElementById("DisplayBright").value;
    if (preferencesDebug) console.log("Set Display Brightness = " + inputDisplayBrightness);
    fetch(`/settings?setDisplayBrightness=${inputDisplayBrightness}`)
        .then(response => {
            if (!response.ok) throw new Error('Error setting display brightness');
            if (preferencesDebug) console.log('Set Display brightness successfully');
        })
        .catch(error => console.error('Error Setting Display brightness:', error));
}

/**
* Runtime show/hide Temp/Humidity/Battery in display
*/
function showTempHumBatt() {
    const inputShowTemp = document.getElementById("showTemp").checked;
    const inputShowHumidity = document.getElementById("showHumidity").checked;
    const inputShowBattery = document.getElementById("showBattery").checked;
    if (preferencesDebug) console.log("Show/hide Temp/Humidity/Battery in display");
    fetch(`/settings?showTemp=${inputShowTemp}&showHumidity=${inputShowHumidity}&showBattery=${inputShowBattery}`)
        .then(response => {
            if (!response.ok) throw new Error('Error setting show/hide Temp/Humidity/Battery in display');
            if (preferencesDebug) console.log('Set show/hide Temp/Humidity/Battery in display successfully');
        })
        .catch(error => console.error('Error show/hide Temp/Humidity/Battery in display', error));
}

document.addEventListener("DOMContentLoaded", () => {
    // Get the current URL
    var currentURL = window.location.href;

    // Check if the current URL contains "preferences.html"
    if (currentURL.includes("preferences.html")) {
        highlightCurrentPage(); // Highlight the current page in the navigation bar
        forcedRelaxedSecurity = currentURL.includes("relaxedSecurity");
        relaxedSecurity = forcedRelaxedSecurity;
        forceCaptivePortalActive = currentURL.includes("forceCaptivePortalActive");
        handlePasswordFields();

        toggleVisibility('activeWIFI', 'wifiNetworks', (isChecked) => {
            document.getElementById('mqttConfig').style.display = isChecked ? 'block' : 'none';
            applyFeatureVisibility();
        });
        toggleVisibility('activeMQTT', 'mqttConfig');
        toggleVisibility('activeESPNOW', 'espNowConfig', (isChecked) => setSectionVisibility('espNowConfig', isChecked));
        toggleVisibility('useStaticIP', 'staticIPSettings');
        const bthomeCheckbox = document.getElementById("activeBTHome");
        if (bthomeCheckbox) bthomeCheckbox.addEventListener("change", updateBTHomeControlsState);
        const bthomeKeyInput = document.getElementById("bthomeBindKey");
        if (bthomeKeyInput) {
            bthomeKeyInput.addEventListener("input", () => {
                setBTHomeKeyStatus(bthomeKeyInput.value ? 'Key edited locally. Save to persist it.' : 'The stored key is not loaded into this page.');
                updateBTHomeControlsState();
            });
        }
        const bthomeRevealButton = document.getElementById("bthomeKeyReveal");
        if (bthomeRevealButton) {
            bthomeRevealButton.addEventListener("click", () => {
                revealBTHomeBindKey().catch((error) => {
                    console.error(error);
                    alert(error.message);
                });
            });
        }
        const bthomeCopyButton = document.getElementById("bthomeKeyCopy");
        if (bthomeCopyButton) {
            bthomeCopyButton.addEventListener("click", () => {
                copyBTHomeBindKey().catch((error) => {
                    console.error(error);
                    alert('Could not copy the BTHome bind key.');
                });
            });
        }
        const bthomeRegenerateButton = document.getElementById("bthomeKeyRegenerate");
        if (bthomeRegenerateButton) bthomeRegenerateButton.addEventListener("click", regenerateBTHomeBindKey);
        // [BTHOME-SENSEL] encryption changes the payload budget projection.
        const bthomeEncCheckbox = document.getElementById("bthomeEncryption");
        if (bthomeEncCheckbox) {
            bthomeEncCheckbox.addEventListener("change", () => {
                updateBTHomeControlsState();
                enforceBTHomeBudget();
            });
        }
        handleWiFiMQTTDependency();
        loadSettingsForm(() => getFeaturesAsJson()
            .then(() => {
                applyFeatureVisibility();
                return withRetries(readPreferencesFromServer);
            })
            .then(preferences => {
                populateFormWithPreferences(preferences);
                displayVersion();
            }));
        handleCalibrationWizard();

        // Update the battery voltage every 5 seconds (voltage changes slowly)
        setInterval(fetchAndUpdateBatteryVoltage, 5000);

        // Listen for input events on the voltage reference field with a proper debounce
        let _vRefDebounceId = null;
        document.getElementById('vRef').addEventListener('input', () => {
            clearTimeout(_vRefDebounceId);
            _vRefDebounceId = setTimeout(updateVRef, 400);
        });

        // Timezone selector — init and live preview
        initTzSelector();
    }
});

/** Initialise the timezone select widget and start the live clock preview. */
function initTzSelector() {
    const sel = document.getElementById('tzOffset');
    const preview = document.getElementById('tzPreview');
    const previewOffset = document.getElementById('tzPreviewOffset');
    if (!sel) return;

    // Select the stored offset (or browser default)
    const stored = localStorage.getItem('co2gadget_tz');
    const current = stored !== null ? parseFloat(stored) : getTzOffsetHours();
    // Find closest option value
    let bestOpt = sel.options[0];
    let bestDiff = Infinity;
    for (const opt of sel.options) {
        const diff = Math.abs(parseFloat(opt.value) - current);
        if (diff < bestDiff) { bestDiff = diff; bestOpt = opt; }
    }
    sel.value = bestOpt.value;
    if (stored === null) saveTzOffset(bestOpt.value); // persist browser default

    function tick() {
        if (!preview) return;
        preview.textContent = formatTimeInTz(Date.now());
        const offset = getTzOffsetHours();
        if (previewOffset) previewOffset.textContent = tzOffsetLabel(offset);
    }
    tick();
    setInterval(tick, 1000);
}
