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
 * @param {number} value - PM2.5 in µg/m³.
 * @returns {{text: string, color: string}}
 */
function getPM25Quality(value) {
    if (value <= 15)    return { text: 'Good',     color: 'var(--good)' };
    if (value <= 37)    return { text: 'Moderate', color: 'var(--q-poor)' };
    return                     { text: 'Poor',     color: 'var(--bad)' };
}

/**
 * Reads all the sensor values with one request. The device leaves out what it does not measure, and
 * sends null for a particle sensor without recent readings. "shown" has the values chosen for the TFT
 * display, the main one first; it is left out with the default settings and on other displays.
 * @returns {Promise<{co2: ?number, temp: ?number, hum: ?number, pm1: ?number, pm25: ?number, pm4: ?number, pm10: ?number, shown: ?string[]}>}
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

// Values that can be the main one or have a gauge card of their own
const measurements = {
    co2:  { label: 'Carbon Dioxide',  unit: 'ppm CO₂',     name: 'CO₂' },
    temp: { label: 'Temperature',     unit: '°C',          name: 'Temperature' },
    hum:  { label: 'Humidity',        unit: '%rH',         name: 'Humidity' },
    pm25: { label: 'Particles PM2.5', unit: 'µg/m³ PM2.5', name: 'PM2.5' }
};
const particleSizes = ['pm1', 'pm25', 'pm4', 'pm10'];

// Upper limit and color of each range
const tempColors = [[18.5, 'var(--accent)'], [22.5, '#00CFCF'], [25.5, 'var(--good)'], [30.5, 'var(--caution)'], [Infinity, 'var(--bad)']];
const humidityColors = [[30, 'var(--bad)'], [40, 'var(--caution)'], [60, 'var(--good)'], [70, 'var(--caution)'], [Infinity, 'var(--accent)']];

function getRangeColor(value, ranges) {
    return ranges.find(([limit]) => value <= limit)[1];
}

/**
 * What to show for a measurement. Without a reading there is no status color.
 * @param {string} key - Name of the measurement in the live data.
 * @param {Object} data - Live data.
 * @param {Object} preferences - For the CO2 thresholds.
 * @returns {{text: string, quality: string, color: ?string, fraction: number}} fraction: part of the gauge to fill, from 0 to 1.
 */
function getReading(key, data, preferences) {
    const value = data[key];
    // The device sends 0 as CO2, or as both temperature and humidity, until there is a valid reading
    const noReading = (key === 'co2') ? !value : (key === 'pm25') ? value === null : !data.temp && !data.hum;
    if (noReading) return { text: '--', quality: 'No sensor data', color: null, fraction: 0 };
    if (key === 'temp') return { text: value.toFixed(1), quality: '', color: getRangeColor(value, tempColors), fraction: (value - 10) / 40 };  // 10°C–50°C
    if (key === 'hum') return { text: value.toFixed(0), quality: '', color: getRangeColor(value, humidityColors), fraction: value / 100 };
    const quality = (key === 'co2') ? getCO2Quality(value, preferences.co2OrangeRange, preferences.co2RedRange) : getPM25Quality(value);
    return { text: value.toFixed(0), quality: quality.text, color: quality.color, fraction: value / (key === 'co2' ? 2000 : 75) };
}

/** Fills an arc gauge. Its round ends would leave a dot at 0, so without a reading it is transparent. */
function updateGauge(id, reading) {
    const element = document.getElementById(id);
    if (!element) return;
    const length = element.getTotalLength();
    element.style.stroke = reading.color || 'transparent';
    element.style.strokeDasharray = `${Math.max(0, Math.min(1, reading.fraction)) * length} ${length}`;
}

function updateMainGauge(key, reading) {
    setText('mainLabel', measurements[key].label);
    setText('mainUnit', measurements[key].unit);
    document.getElementById('mainGauge').setAttribute('aria-label', `${measurements[key].name} gauge`);
    setText('CO2Value', reading.text);
    updateGauge('co2Circle', reading);
    setText('co2QualityLabel', reading.quality);
    document.getElementById('co2QualityLabel').style.fill = reading.color || '';
}

/**
 * Decides where each value goes: in the main gauge, in a card or, if it was not chosen for the display,
 * in the small cards below. The cards are "co2", "temp", "hum", "pm25" and "particles" (all the sizes).
 * @returns {{main: string, cards: string[], others: string[], sizes: string[]}} sizes: values of the particles card.
 */
function getLayout(data) {
    const shown = [...new Set(data.shown)].filter(key => measurements[key] && data[key] !== undefined);
    const isDefault = shown.length === 0;
    const main = isDefault ? (data.co2 !== undefined ? 'co2' : 'pm25') : shown[0];
    const sizes = particleSizes.filter(key => data[key] !== undefined && key !== main && !shown.includes(key));
    const available = ['co2', 'temp', 'hum'].filter(key => data[key] !== undefined && key !== main);
    if (sizes.length) available.push('particles');
    const cards = isDefault ? available : shown.slice(1);
    return { main, cards, others: available.filter(card => !cards.includes(card)), sizes };
}

function applyLayout(layout) {
    // Moving a card restarts its transitions, so only when something changes
    const id = JSON.stringify(layout);
    if (applyLayout.current === id) return;
    applyLayout.current = id;
    for (const card of ['co2', 'temp', 'hum', 'pm25', 'particles']) {
        setVisible(card + 'Card', layout.cards.includes(card) || layout.others.includes(card));
    }
    const toElements = cards => cards.map(card => document.getElementById(card + 'Card'));
    document.getElementById('valueCards').append(...toElements(layout.cards));
    document.getElementById('otherCards').append(...toElements(layout.others));
    setVisible('valueCards', layout.cards.length > 0 || layout.others.length === 0);
    setVisible('otherCards', layout.others.length > 0);
    for (const key of particleSizes) setVisible(key + 'Item', layout.sizes.includes(key));
}

function updateCharts(preferences) {
    readLiveData().then(data => {
        const layout = getLayout(data);
        applyLayout(layout);
        updateMainGauge(layout.main, getReading(layout.main, data, preferences));
        for (const key of [...layout.cards, ...layout.others]) {
            if (key === 'particles') continue;
            const reading = getReading(key, data, preferences);
            setText(key + 'CardValue', reading.text);
            updateGauge(key + 'CardCircle', reading);
        }
        for (const key of layout.sizes) setText(key + 'Value', data[key] ?? '--');
        if (layout.sizes.includes('pm25')) document.getElementById('pm25Value').style.color = getReading('pm25', data, preferences).color || '';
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

