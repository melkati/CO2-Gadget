// Function to fetch version information from the server and display it in the status line
function displayVersion() {
    getVersionStr()
        .then(versionText => {
            document.getElementById("co2GadgetVersion").innerText = "CO2 Gadget: " + versionText;
        })
        .catch(error => {
            console.error('Error:', error);
        });
}

// Show one threshold panel and hide the others. It does not change any setting.
function openTab(tabName) {
    document.querySelectorAll(".tab-content").forEach(panel => {
        const isOpen = panel.id === tabName;
        const tab = document.getElementById("tab" + panel.id);
        panel.classList.toggle("active", isOpen);
        tab.classList.toggle("active", isOpen);
        tab.setAttribute("aria-selected", isOpen);
    });
}

// Mark the tabs whose thresholds are enabled
function updateTabMarks() {
    document.querySelectorAll(".tab-content").forEach(panel => {
        const enabled = document.getElementById("chk" + panel.id).checked;
        const tab = document.getElementById("tab" + panel.id);
        tab.classList.toggle("enabled", enabled);
        tab.title = enabled ? "Thresholds enabled" : "Thresholds disabled";
    });
}

function setCombineMode(andRadioId, orRadioId, combineWithAnd) {
    const useAnd = !!combineWithAnd;
    document.getElementById(andRadioId).checked = useAnd;
    document.getElementById(orRadioId).checked = !useAnd;
}

function setFormGroupVisibility(elementId, isVisible) {
    const element = document.getElementById(elementId);
    const formGroup = element ? element.closest(".form-group") : null;
    if (formGroup) formGroup.classList.toggle("hidden", !isVisible);
    if (element && !isVisible && element.type === "checkbox") {
        element.checked = false;
        element.disabled = true;
    } else if (element) {
        element.disabled = false;
    }
}

function setThresholdTabVisibility(tabName, isVisible) {
    const checkbox = document.getElementById("chk" + tabName);
    document.getElementById("tab" + tabName).classList.toggle("hidden", !isVisible);
    document.getElementById(tabName).classList.toggle("hidden", !isVisible);
    checkbox.disabled = !isVisible;
    if (!isVisible) checkbox.checked = false;
}

// Open the first tab with enabled thresholds, or the first one if there is none.
// Keep the open tab if there is one, so that a late reply does not move the user.
function openFirstAvailableTab() {
    if (document.querySelector(".tab-content.active:not(.hidden)")) return;
    const panels = Array.from(document.querySelectorAll(".tab-content:not(.hidden)"));
    const first = panels.find(panel => document.getElementById("chk" + panel.id).checked) || panels[0];
    if (first) openTab(first.id);
}

function showLowPowerUnsupportedMessage() {
    const content = document.querySelector(".content");
    if (!content || document.getElementById("lowPowerUnsupportedMessage")) return;

    const message = document.createElement("div");
    message.id = "lowPowerUnsupportedMessage";
    message.className = "lp-info-card";
    message.textContent = "Low power support is not compiled into this firmware.";
    content.insertBefore(message, document.getElementById("preferencesForm"));
}

function applyFeatureVisibility() {
    if (!featuresLoaded) return;

    const form = document.getElementById("preferencesForm");
    const infoCard = document.querySelector(".lp-info-card");

    if (!features.SUPPORT_LOW_POWER) {
        if (form) form.classList.add("hidden");
        if (infoCard) infoCard.classList.add("hidden");
        showLowPowerUnsupportedMessage();
        return;
    }

    if (form) form.classList.remove("hidden");
    if (infoCard) infoCard.classList.remove("hidden");
    const stale = document.getElementById("lowPowerUnsupportedMessage");
    if (stale) stale.remove();

    setFormGroupVisibility("actBLEOnWake", features.SUPPORT_BLE);
    setFormGroupVisibility("actMQTTOnWake", features.SUPPORT_MQTT);
    setFormGroupVisibility("actESPnowWake", features.SUPPORT_ESPNOW);
    setThresholdTabVisibility("Bluetooth", features.SUPPORT_BLE);
    setThresholdTabVisibility("MQTT", features.SUPPORT_MQTT);
    setThresholdTabVisibility("ESPNOW", features.SUPPORT_ESPNOW);
}

function loadThresholdsFromServer() {
    return fetchWithTimeout('/getThresholdsAsJson', {}, 8000)
        .then(response => {
            if (!response.ok) throw new Error(`Error retrieving thresholds: ${response.status}`);
            return response.json();
        })
        .then(data => {
            console.log(data);
            document.getElementById("chkDisplay").checked = data[0].enabled;
            document.getElementById("keepAliveTimeDisplay").value = data[0].thrKeepAlive;
            document.getElementById("thrOnlyInLowPDisplay").checked = data[0].thrOnlyInLowP;
            document.getElementById("co2ThresholdAbsDisplay").value = data[0].thrCo2Abs;
            document.getElementById("co2ThresholdPctDisplay").value = data[0].thrCo2Per;
            document.getElementById("tempThresholdAbsDisplay").value = data[0].thrTempAbs;
            document.getElementById("tempThresholdPctDisplay").value = data[0].thrTempPer;
            document.getElementById("humThresholdAbsDisplay").value = data[0].thrHumAbs;
            document.getElementById("humThresholdPctDisplay").value = data[0].thrHumPer;
            setCombineMode("co2ThresholdAnd", "co2ThresholdOr", data[0].thrCo2CombAnd);
            setCombineMode("tempThresholdAnd", "tempThresholdOr", data[0].thrTempCombAnd);
            setCombineMode("humThresholdAnd", "humThresholdOr", data[0].thrHumCombAnd);

            document.getElementById("chkMQTT").checked = data[1].enabled;
            document.getElementById("keepAliveTimeMQTT").value = data[1].thrKeepAlive;
            document.getElementById("thrOnlyInLowPMQTT").checked = data[1].thrOnlyInLowP;
            document.getElementById("co2ThresholdAbsMQTT").value = data[1].thrCo2Abs;
            document.getElementById("co2ThresholdPctMQTT").value = data[1].thrCo2Per;
            document.getElementById("tempThresholdAbsMQTT").value = data[1].thrTempAbs;
            document.getElementById("tempThresholdPctMQTT").value = data[1].thrTempPer;
            document.getElementById("humThresholdAbsMQTT").value = data[1].thrHumAbs;
            document.getElementById("humThresholdPctMQTT").value = data[1].thrHumPer;
            setCombineMode("co2ThresholdAndMQTT", "co2ThresholdOrMQTT", data[1].thrCo2CombAnd);
            setCombineMode("tempThresholdAndMQTT", "tempThresholdOrMQTT", data[1].thrTempCombAnd);
            setCombineMode("humThresholdAndMQTT", "humThresholdOrMQTT", data[1].thrHumCombAnd);

            document.getElementById("chkBluetooth").checked = data[2].enabled;
            document.getElementById("keepAliveTimeBluetooth").value = data[2].thrKeepAlive;
            document.getElementById("thrOnlyInLowPBluetooth").checked = data[2].thrOnlyInLowP;
            document.getElementById("co2ThresholdAbsBluetooth").value = data[2].thrCo2Abs;
            document.getElementById("co2ThresholdPctBluetooth").value = data[2].thrCo2Per;
            document.getElementById("tempThresholdAbsBluetooth").value = data[2].thrTempAbs;
            document.getElementById("tempThresholdPctBluetooth").value = data[2].thrTempPer;
            document.getElementById("humThresholdAbsBluetooth").value = data[2].thrHumAbs;
            document.getElementById("humThresholdPctBluetooth").value = data[2].thrHumPer;
            setCombineMode("co2ThresholdAndBluetooth", "co2ThresholdOrBluetooth", data[2].thrCo2CombAnd);
            setCombineMode("tempThresholdAndBluetooth", "tempThresholdOrBluetooth", data[2].thrTempCombAnd);
            setCombineMode("humThresholdAndBluetooth", "humThresholdOrBluetooth", data[2].thrHumCombAnd);

            document.getElementById("chkESPNOW").checked = data[3].enabled;
            document.getElementById("keepAliveTimeESPNOW").value = data[3].thrKeepAlive;
            document.getElementById("thrOnlyInLowPESPNOW").checked = data[3].thrOnlyInLowP;
            document.getElementById("co2ThresholdAbsESPNOW").value = data[3].thrCo2Abs;
            document.getElementById("co2ThresholdPctESPNOW").value = data[3].thrCo2Per;
            document.getElementById("tempThresholdAbsESPNOW").value = data[3].thrTempAbs;
            document.getElementById("tempThresholdPctESPNOW").value = data[3].thrTempPer;
            document.getElementById("humThresholdAbsESPNOW").value = data[3].thrHumAbs;
            document.getElementById("humThresholdPctESPNOW").value = data[3].thrHumPer;
            setCombineMode("co2ThresholdAndESPNOW", "co2ThresholdOrESPNOW", data[3].thrCo2CombAnd);
            setCombineMode("tempThresholdAndESPNOW", "tempThresholdOrESPNOW", data[3].thrTempCombAnd);
            setCombineMode("humThresholdAndESPNOW", "humThresholdOrESPNOW", data[3].thrHumCombAnd);
        });
}

function loadPreferencesFromServer() {
    return readPreferencesFromServer()
        .then(data => {
            console.log(data);
            // Actualiza los campos de Low Power Options
            document.getElementById("lowPowerMode").value = data.lowPowerMode;
            document.getElementById("waitToDeep").value = data.waitToDeep;
            document.getElementById("timeSleeping").value = data.timeSleeping;
            document.getElementById("cyclsWifiConn").value = data.cyclsWifiConn;
            document.getElementById("cycRedrawDis").value = data.cycRedrawDis;
            document.getElementById("actBLEOnWake").checked = data.actBLEOnWake;
            document.getElementById("actWifiOnWake").checked = data.actWifiOnWake;
            document.getElementById("actMQTTOnWake").checked = data.actMQTTOnWake;
            document.getElementById("actESPnowWake").checked = data.actESPnowWake;
            document.getElementById("deepSleepData.displayOnWake").checked = data.displayOnWake;
        });
}

function collectThresholdsData() {
    // Collect preferences data from the form
    var thresholdsData = {
        // In the order of the OutputType enum of the firmware: display, MQTT, Bluetooth, ESP-NOW
        "thresholds": [
            {
                "enabled": document.getElementById("chkDisplay").checked,
                "thrOnlyInLowP": document.getElementById("thrOnlyInLowPDisplay").checked,
                "thrKeepAlive": document.getElementById("keepAliveTimeDisplay").value,
                "thrCo2Abs": document.getElementById("co2ThresholdAbsDisplay").value,
                "thrTempAbs": document.getElementById("tempThresholdAbsDisplay").value,
                "thrHumAbs": document.getElementById("humThresholdAbsDisplay").value,
                "thrCo2Per": document.getElementById("co2ThresholdPctDisplay").value,
                "thrTempPer": document.getElementById("tempThresholdPctDisplay").value,
                "thrHumPer": document.getElementById("humThresholdPctDisplay").value,
                "thrCo2CombAnd": document.getElementById("co2ThresholdAnd").checked,
                "thrTempCombAnd": document.getElementById("tempThresholdAnd").checked,
                "thrHumCombAnd": document.getElementById("humThresholdAnd").checked
            },
            {
                "enabled": document.getElementById("chkMQTT").checked,
                "thrOnlyInLowP": document.getElementById("thrOnlyInLowPMQTT").checked,
                "thrKeepAlive": document.getElementById("keepAliveTimeMQTT").value,
                "thrCo2Abs": document.getElementById("co2ThresholdAbsMQTT").value,
                "thrTempAbs": document.getElementById("tempThresholdAbsMQTT").value,
                "thrHumAbs": document.getElementById("humThresholdAbsMQTT").value,
                "thrCo2Per": document.getElementById("co2ThresholdPctMQTT").value,
                "thrTempPer": document.getElementById("tempThresholdPctMQTT").value,
                "thrHumPer": document.getElementById("humThresholdPctMQTT").value,
                "thrCo2CombAnd": document.getElementById("co2ThresholdAndMQTT").checked,
                "thrTempCombAnd": document.getElementById("tempThresholdAndMQTT").checked,
                "thrHumCombAnd": document.getElementById("humThresholdAndMQTT").checked
            },
            {
                "enabled": document.getElementById("chkBluetooth").checked,
                "thrOnlyInLowP": document.getElementById("thrOnlyInLowPBluetooth").checked,
                "thrKeepAlive": document.getElementById("keepAliveTimeBluetooth").value,
                "thrCo2Abs": document.getElementById("co2ThresholdAbsBluetooth").value,
                "thrTempAbs": document.getElementById("tempThresholdAbsBluetooth").value,
                "thrHumAbs": document.getElementById("humThresholdAbsBluetooth").value,
                "thrCo2Per": document.getElementById("co2ThresholdPctBluetooth").value,
                "thrTempPer": document.getElementById("tempThresholdPctBluetooth").value,
                "thrHumPer": document.getElementById("humThresholdPctBluetooth").value,
                "thrCo2CombAnd": document.getElementById("co2ThresholdAndBluetooth").checked,
                "thrTempCombAnd": document.getElementById("tempThresholdAndBluetooth").checked,
                "thrHumCombAnd": document.getElementById("humThresholdAndBluetooth").checked
            },
            {
                "enabled": document.getElementById("chkESPNOW").checked,
                "thrOnlyInLowP": document.getElementById("thrOnlyInLowPESPNOW").checked,
                "thrKeepAlive": document.getElementById("keepAliveTimeESPNOW").value,
                "thrCo2Abs": document.getElementById("co2ThresholdAbsESPNOW").value,
                "thrTempAbs": document.getElementById("tempThresholdAbsESPNOW").value,
                "thrHumAbs": document.getElementById("humThresholdAbsESPNOW").value,
                "thrCo2Per": document.getElementById("co2ThresholdPctESPNOW").value,
                "thrTempPer": document.getElementById("tempThresholdPctESPNOW").value,
                "thrHumPer": document.getElementById("humThresholdPctESPNOW").value,
                "thrCo2CombAnd": document.getElementById("co2ThresholdAndESPNOW").checked,
                "thrTempCombAnd": document.getElementById("tempThresholdAndESPNOW").checked,
                "thrHumCombAnd": document.getElementById("humThresholdAndESPNOW").checked
            }
        ]
    };
    return thresholdsData;
}

function showSavingPopup() {
    // Show the popup
    document.getElementById("popup").style.display = "block";
    console.log("Show popup");

    // After 2 seconds, hide the popup
    setTimeout(function () {
        // Oculta el popup
        document.getElementById("popup").style.display = "none";
        console.log("Hide popup");
    }, 2000);
}

function saveThresholdsToServer() {
    // Collect Thresholds data from the form
    var ThresholdsData = collectThresholdsData();
    console.log("Sending Thresholds to server:", ThresholdsData);

    // Send the preferences data to the server
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "/saveThresholds", true);
    xhr.setRequestHeader("Content-Type", "application/json;charset=UTF-8");
    xhr.send(JSON.stringify(ThresholdsData));

    // Handle the response from the server
    xhr.onload = function () {
        if (xhr.status === 200) {
            console.log("Thresholds updated successfully!");
        } else {
            alert("Error updating thresholds. Please try again.");
        }
    };
}

function savePreferencesToServer() {
    // Collect preferences data from the form
    var lowPowerData = {
        "lowPowerMode": document.getElementById("lowPowerMode").value,
        "waitToDeep": document.getElementById("waitToDeep").value,
        "timeSleeping": document.getElementById("timeSleeping").value,
        "cyclsWifiConn": document.getElementById("cyclsWifiConn").value,
        "cycRedrawDis": document.getElementById("cycRedrawDis").value,
        "actWifiOnWake": document.getElementById("actWifiOnWake").checked,
        "displayOnWake": document.getElementById("deepSleepData.displayOnWake").checked
    };
    if (!featuresLoaded || features.SUPPORT_BLE) lowPowerData.actBLEOnWake = document.getElementById("actBLEOnWake").checked;
    if (!featuresLoaded || features.SUPPORT_MQTT) lowPowerData.actMQTTOnWake = document.getElementById("actMQTTOnWake").checked;
    if (!featuresLoaded || features.SUPPORT_ESPNOW) lowPowerData.actESPnowWake = document.getElementById("actESPnowWake").checked;

    console.log("Sending Low Power preferences to server:", lowPowerData);
    fetch('/savePreferences', {
        method: 'POST',
        headers: {
            'Content-Type': 'application/json'
        },
        body: JSON.stringify(lowPowerData)
    })
        .then(response => {
            if (response.ok) {
                if (preferencesDebug) console.log("Low Power Lreferences updated successfully!");
            } else {
                alert("Error updating preferences. Please try again.");
            }
        })
        .catch(error => console.error('Error saving Low Power preferences:', error));
}

function saveLowPowerToServer() {
    if (featuresLoaded && !features.SUPPORT_LOW_POWER) {
        console.warn("Low power support is not compiled into this firmware.");
        return;
    }
    if (!settingsLoaded) {
        console.warn("The settings have not loaded, nothing is saved.");
        return;
    }
    // Show a popup to indicate that the preferences are being saved
    showSavingPopup();
    saveThresholdsToServer();
    savePreferencesToServer();
}

document.addEventListener("DOMContentLoaded", function () {
    // Get the current URL
    var currentURL = window.location.href;

    // Check if the current URL contains "status.html"
    if (currentURL.includes("low_power.html")) {
        highlightCurrentPage(); // Highlight the current page in the navigation bar
        displayVersion();
    }

    loadSettingsForm(() => getFeaturesAsJson()
        .then(() => {
            applyFeatureVisibility();
            if (featuresLoaded && !features.SUPPORT_LOW_POWER) return;
            return Promise.all([withRetries(loadPreferencesFromServer), withRetries(loadThresholdsFromServer)])
                .then(() => {
                    applyFeatureVisibility();
                    updateTabMarks();
                    openFirstAvailableTab();
                });
        }));
});
