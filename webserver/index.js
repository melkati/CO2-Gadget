/**
 * Updates the stroke color and dash array of an SVG path based on a value.
 * Uses getTotalLength() so it works for arc gauges.
 * @param {number} value - Current sensor value.
 * @param {string} elementId - ID of the SVG path element.
 * @param {Array} colorRanges - Array of {min, max, color} objects.
 * @param {number} maxValue - Maximum value for scaling (min assumed 0).
 */
function updateStroke(value, elementId, colorRanges, maxValue) {
    updateStrokeRange(value, elementId, colorRanges, 0, maxValue);
}

/**
 * Updates the stroke of an arc gauge element using a min–max value range.
 * @param {number} value - Current sensor value.
 * @param {string} elementId - ID of the SVG path element.
 * @param {Array} colorRanges - Array of {min, max, color} objects.
 * @param {number} minValue - Minimum value for scaling (fills at 0%).
 * @param {number} maxValue - Maximum value for scaling (fills at 100%).
 */
function updateStrokeRange(value, elementId, colorRanges, minValue, maxValue) {
    const element = document.querySelector(`#${elementId}`);
    if (!element) return;

    let color = colorRanges[colorRanges.length - 1].color;
    for (let range of colorRanges) {
        if (value >= range.min && value <= range.max) {
            color = range.color;
            break;
        }
    }

    const totalLen = (typeof element.getTotalLength === 'function') ? element.getTotalLength() : 100;
    const percentage = Math.max(0, Math.min(1, (value - minValue) / (maxValue - minValue)));
    element.style.stroke = color;
    element.style.strokeDasharray = `${percentage * totalLen} ${totalLen}`;
}

/**
 * Returns quality label and CSS-variable color for a CO₂ reading,
 * using the user-configured orange/red thresholds for Poor and Very Poor.
 * @param {number} value - CO₂ ppm value.
 * @param {number} orangeRange - User threshold for "Poor" level.
 * @param {number} redRange - User threshold for "Very Poor" level.
 * @returns {{text: string, color: string}}
 */
function getCO2Quality(value, orangeRange, redRange) {
    const orange = Math.max(801, orangeRange || 1000);
    const red    = Math.max(orange + 1, redRange || 1500);
    if (value <= 600)   return { text: 'Excellent', color: 'var(--q-excellent)' };
    if (value <= 800)   return { text: 'Good',      color: 'var(--q-good)' };
    if (value < orange) return { text: 'Moderate',  color: 'var(--q-moderate)' };
    if (value < red)    return { text: 'Poor',       color: 'var(--q-poor)' };
    return                     { text: 'Very Poor', color: 'var(--q-bad)' };
}

/**
 * Quality label and color for a PM2.5 reading, with the same limits as the TFT display:
 * WHO guideline for the 24-hour average (15) and interim target 3 (37.5).
 * @param {number|null} value - PM2.5 in µg/m³, null without a recent reading.
 * @returns {{text: string, color: string}}
 */
function getPM25Quality(value) {
    if (value === null) return { text: 'No sensor data', color: 'var(--q-bad)' };
    if (value <= 15)    return { text: 'Good',     color: 'var(--good)' };
    if (value <= 37)    return { text: 'Moderate', color: 'var(--q-poor)' };
    return                     { text: 'Poor',     color: 'var(--bad)' };
}

/**
 * Reads all the sensor values with one request. The device leaves out what it does not measure, and
 * sends null for a particle sensor without recent readings.
 * @returns {Promise<{co2: ?number, temp: ?number, hum: ?number, pm1: ?number, pm25: ?number, pm4: ?number, pm10: ?number}>}
 */
function readLiveData() {
    return fetchWithTimeout('/getLiveData', {}, 5000).then(response => {
        // Firmware older than the web files: it answers 400, not 404, to unknown URLs
        if (response.status === 400 || response.status === 404) {
            return Promise.all([readCO2Data(), readTemperatureData(), readHumidityData()])
                .then(([co2, temp, hum]) => ({ co2, temp: parseFloat(temp), hum: parseFloat(hum) }));
        }
        if (!response.ok) throw new Error('Response not OK: ' + response.status);
        return response.json();
    });
}

function setText(id, text) {
    const element = document.getElementById(id);
    if (element) element.textContent = text;
}

function setVisible(id, visible) {
    const element = document.getElementById(id);
    if (element) element.classList.toggle('hidden', !visible);
}

/**
 * Updates the main gauge.
 * @param {{label: string, unit: string, name: string}} measurement - What the gauge shows.
 * @param {string} text - Value to show.
 * @param {{text: string, color: string}} quality - Label and color, the same for the gauge.
 * @param {number} fraction - Part of the gauge to fill, from 0 to 1.
 */
function updateMainGauge(measurement, text, quality, fraction) {
    setText('mainLabel', measurement.label);
    setText('mainUnit', measurement.unit);
    const gauge = document.querySelector('#mainGauge');
    if (gauge) gauge.setAttribute('aria-label', `${measurement.name} gauge`);
    setText('CO2Value', text);
    updateStroke(fraction, 'co2Circle', [{ min: 0, max: Infinity, color: quality.color }], 1);
    const qualEl = document.querySelector('#co2QualityLabel');
    if (qualEl) { qualEl.textContent = quality.text; qualEl.style.fill = quality.color; }
}

/** Updates the main gauge with the CO2 value and the thresholds of the preferences. */
function updateCO2(co2, co2OrangeRange, co2RedRange) {
    const quality = co2 ? getCO2Quality(co2, co2OrangeRange, co2RedRange) :
        { text: 'No sensor data', color: 'var(--q-bad)' };
    updateMainGauge({ label: 'Carbon Dioxide', unit: 'ppm CO₂', name: 'CO₂' }, co2 ? co2.toFixed(0) : '--', quality, co2 / 2000);  // 0: no valid reading
}

/** Updates the temperature and humidity cards. Without sensor data the device sends 0 for both. */
function updateClimate(temp, hum) {
    const tempColorRanges = [
        { min: -Infinity, max: 18.5, color: 'var(--accent)' },
        { min: 18.5, max: 22.5, color: '#00CFCF' },
        { min: 22.5, max: 25.5, color: 'var(--good)' },
        { min: 25.5, max: 30.5, color: 'var(--caution)' },
        { min: 30.5, max: Infinity, color: 'var(--bad)' }
    ];
    const humidityColorRanges = [
        { min: 0,  max: 30,  color: 'var(--bad)' },
        { min: 30, max: 40,  color: 'var(--caution)' },
        { min: 40, max: 60,  color: 'var(--good)' },
        { min: 60, max: 70,  color: 'var(--caution)' },
        { min: 70, max: 100, color: 'var(--accent)' }
    ];
    const noData = !temp && !hum;
    setText('TempValue', noData ? '--' : temp.toFixed(1));
    setText('HumValue', noData ? '--' : hum.toFixed(0));
    updateStrokeRange(temp, 'tempCircle', tempColorRanges, 10, 50);  // Arc spans 10°C–50°C
    updateStroke(hum, 'humiCircle', humidityColorRanges, 100);
}

/** Updates the particles card and, without a CO2 sensor, the main gauge with PM2.5. */
function updateParticles(data, isMain) {
    for (const key of ['pm1', 'pm25', 'pm4', 'pm10']) {
        setVisible(key + 'Item', data[key] !== undefined && !(isMain && key === 'pm25'));
        setText(key + 'Value', data[key] ?? '--');
    }
    const quality = getPM25Quality(data.pm25);
    const pm25El = document.querySelector('#pm25Value');
    if (pm25El) pm25El.style.color = data.pm25 === null ? '' : quality.color;
    if (!isMain) return;
    updateMainGauge({ label: 'Particles PM2.5', unit: 'µg/m³ PM2.5', name: 'PM2.5' }, data.pm25 ?? '--', quality, data.pm25 / 75);
}

function updateCharts(preferences) {
    readLiveData().then(data => {
        const hasCO2 = data.co2 !== undefined;
        const hasClimate = data.temp !== undefined;
        const hasParticles = data.pm25 !== undefined;
        setVisible('tempCard', hasClimate);
        setVisible('humCard', hasClimate);
        // The main gauge can already show the only value that the sensor measures
        setVisible('particlesCard', hasParticles && (hasCO2 || ['pm1', 'pm4', 'pm10'].some(key => data[key] !== undefined)));
        if (hasCO2) updateCO2(data.co2, preferences.co2OrangeRange, preferences.co2RedRange);
        if (hasClimate) updateClimate(data.temp, data.hum);
        if (hasParticles) updateParticles(data, !hasCO2);
        setText('updateTime', `Updated ${new Date().toLocaleTimeString()}`);
    }).catch(error => {
        console.error("Error:", error);
    });
}

document.addEventListener('DOMContentLoaded', function () {
    // Check if the current file is index.html or root
    var currentFileName = window.location.pathname.split("/").pop();
    if (currentFileName === "index.html" || currentFileName === "") {
        readPreferencesFromServer().then(preferences => {
            // Use device's measurementInterval (seconds); floor at 5s, fallback 15s
            const intervalSecs = Math.max(5, preferences.measurementInterval || 15);
            updateCharts(preferences);
            highlightCurrentPage();

            setInterval(() => updateCharts(preferences), intervalSecs * 1000);
        }).catch(error => {
            console.error('Error initializing page:', error);
        });
    }
});

