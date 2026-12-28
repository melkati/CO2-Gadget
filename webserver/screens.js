// Page of the screens of the display: order, time and use of each one, and the installed ones in JSON files.
// The shared code (common.js and the rest) comes from ota.js, to save space in the filesystem.

// Gallery of screens. Its address must never come from a link: any page could then offer its own files
const GALLERY_URL = "https://co2gadget-screens.emariete.com/";

let device = null;    // Last answer of /api/screens
let chosenText = null;  // Content of the chosen file
let choices = 0;        // Files chosen or asked to the gallery: only the last one counts

function showScreenMessage(text, isError) {
    const message = document.getElementById("screenMessage");
    message.textContent = text;
    message.className = isError ? "failed" : "";
}

/**
 * Explains an error of the API: a name of the format, or one of the cases below.
 */
function describeScreenError(result) {
    const texts = {
        "size": `it is for a display of another size. This one is ${device.size.join("x")}`,
        "display": "it is for another type of display",
        "format": "its format is not supported by this firmware",
        "file size": `it is empty or has more than ${device.maxSize} bytes`,
        "JSON": "it is not a valid JSON file",
        "font": "that font does not have the characters of the item",
        "full": `there are already ${device.maxInstalled} installed screens. Delete or replace one`,
        "space": "there is not enough free space in the device",
        "write": "the device could not store it",
        "memory": "the device does not have enough free memory now. Try again",
        "busy": "the device is receiving another file. Try again",
        "origin": "the device does not accept files from this address. Open this page with its IP address",
    };
    const place = result.item ? `item ${result.item}: ` : "";
    return place + (texts[result.error] || `wrong or missing "${result.error}"`);
}

function postScreen(action, screen, body) {
    const options = { method: "POST" };
    if (body !== undefined) {
        options.body = body;
        options.headers = { "Content-Type": "application/json" };
    }
    return fetchWithTimeout(`/api/screens/${action}?screen=${screen}`, options, 15000).then(response => response.json());
}

function readScreen(screen) {
    return fetchWithTimeout(`/api/screens/file?screen=${screen}`, {}, 8000).then(response => {
        if (!response.ok) throw new Error(`HTTP ${response.status}`);
        return response.text();
    });
}

function findScreen(screen) {
    return device.screens.find(item => item.screen === screen);
}

function getScreenName(item) {
    return item.name || `Installed ${item.screen}`;
}

function downloadScreen(screen) {
    readScreen(screen).then(text => {
        const link = document.createElement("a");
        link.href = URL.createObjectURL(new Blob([text], { type: "application/json" }));
        link.download = `${screen}-${device.size.join("x")}.json`;
        link.click();
        URL.revokeObjectURL(link.href);
    }).catch(() => showScreenMessage("Could not read the file. Try again.", true));
}

function deleteScreen(screen) {
    const name = getScreenName(findScreen(screen));
    if (!confirm(`Delete the screen "${name}"?`)) return;
    finishSaving().then(() => postScreen("delete", screen)).then(result => {
        if (!result.ok) throw new Error(result.error);
        showScreenMessage(`${name}: deleted.`);
    }).catch(() => showScreenMessage("Could not delete the screen. Try again.", true)).then(loadScreens);
}

let saveTimer = null;
let saving = Promise.resolve();

/**
 * Saves the order and the settings after a moment without changes. The device ignores what is the same.
 */
function saveSettings() {
    clearTimeout(saveTimer);
    showScreenMessage("Saving…");
    saveTimer = setTimeout(finishSaving, 600);
}

/**
 * Sends the changes that are waiting, after the ones on their way. Otherwise the device would answer with the old settings.
 */
function finishSaving() {
    if (saveTimer) {
        clearTimeout(saveTimer);
        saveTimer = null;
        saving = saving.then(sendSettings);
    }
    return saving;
}

function sendSettings() {
    const settings = {
        scrList: device.screens.map(item => `${item.screen}:${item.shown ? item.seconds : "off"}`).join(","),
        dispScreen: device.normal,
        dispReturn: device.returnTime,
        dispCarousel: Number(device.carousel),
        carouselCO2: Number(device.stayOnCO2)
    };
    return fetchWithTimeout("/savePreferences", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(settings)
    }, 15000).then(response => {
        if (!response.ok) throw new Error(`HTTP ${response.status}`);
        showScreenMessage("Saved.");
    }).catch(error => {
        console.error("Error saving the screens:", error);
        showScreenMessage("Not saved: no answer from the device. Try again.", true);
        if (!saveTimer) return loadScreens();
    });
}

function moveScreen(index, step) {
    const [item] = device.screens.splice(index, 1);
    device.screens.splice(index + step, 0, item);
    showScreens();
    saveSettings();
}

function readSeconds(input, minimum = 0) {
    const value = Math.min(3600, Math.max(0, Math.round(Number(input.value) || 0)));
    input.value = value > 0 ? Math.max(value, minimum) : 0;
    return Number(input.value);
}

function makeButton(text, className, onClick) {
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = text;
    button.className = className;
    button.addEventListener("click", onClick);
    return button;
}

/**
 * Reads the installed screens. It tries again if the connection is cut or the answer does not end, for example
 * because the device restarts.
 */
async function readDevice(retries = 3) {
    try {
        const response = await fetchWithTimeout("/api/screens", {}, 8000);
        if (!response.ok) throw new Error(`HTTP ${response.status}`);
        // The time of fetchWithTimeout() does not include the content
        return await Promise.race([response.json(), new Promise((resolve, reject) => setTimeout(reject, 8000, new Error("No answer")))]);
    } catch (error) {
        if (retries === 0) throw error;
        await new Promise(resolve => setTimeout(resolve, 1500));
        return readDevice(retries - 1);
    }
}

/**
 * What a screen is, or why it is not shown.
 */
function describeScreen(item) {
    if (item.builtIn) return item.available ? "Built-in" : "Built-in. Not shown: the device does not have its sensor";
    if (!item.available) return device.lowPower ? "Not shown: not valid, or no room for it in low power mode" : "Not shown: the file is not valid";
    return [item.author, item.license].filter(Boolean).join(" · ") || "Installed";
}

function makeRow(item, index) {
    const row = document.createElement("div");
    row.className = "screen-row";
    const text = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = getScreenName(item);
    const details = document.createElement("span");
    details.textContent = describeScreen(item);
    text.append(title, details);

    const up = makeButton("↑", "btn-secondary", () => moveScreen(index, -1));
    const down = makeButton("↓", "btn-secondary", () => moveScreen(index, 1));
    up.title = up.ariaLabel = `Move ${getScreenName(item)} up`;
    down.title = down.ariaLabel = `Move ${getScreenName(item)} down`;
    up.disabled = index === 0;
    down.disabled = index === device.screens.length - 1;

    const shown = document.createElement("label");
    const box = document.createElement("input");
    box.type = "checkbox";
    box.checked = item.shown;
    shown.append(box, " Show");
    const time = document.createElement("label");
    const seconds = document.createElement("input");
    seconds.type = "number";
    seconds.min = 0;
    seconds.max = 3600;
    seconds.value = item.seconds;
    seconds.disabled = !item.shown;
    time.append(seconds, " s");
    time.title = "Seconds in the carousel. 0 = only with the buttons";
    box.addEventListener("change", () => {
        item.shown = box.checked;
        seconds.disabled = !box.checked;
        saveSettings();
    });
    seconds.addEventListener("change", () => {
        item.seconds = readSeconds(seconds, device.minSeconds);
        saveSettings();
    });
    row.append(up, down, text, shown, time);
    if (!item.builtIn) {
        row.append(makeButton("Download", "btn-secondary", () => downloadScreen(item.screen)),
            makeButton("Delete", "btn-danger", () => deleteScreen(item.screen)));
    }
    return row;
}

function showScreens() {
    document.getElementById("screenList").replaceChildren(...device.screens.map(makeRow));
    const normal = document.getElementById("normal");
    normal.replaceChildren(...device.screens.map(item => new Option(getScreenName(item), item.screen)));
    normal.value = device.normal;
}

/**
 * Reads the screens and the settings from the device and shows them.
 */
async function loadScreens() {
    const list = document.getElementById("screenList");
    try {
        device = await readDevice();
    } catch (error) {
        console.error("Error reading the screens:", error);
        list.replaceChildren("Could not read the screens. ", makeButton("Retry", "btn-secondary", loadScreens));
        return;
    }
    document.getElementById("chooseButton").disabled = false;
    const types = { tft: "TFT", eink: "e-ink", oled: "OLED" };
    document.getElementById("displaySize").textContent = `${types[device.display] || device.display}, ${device.size.join("x")}`;
    // An e-ink display must not change often
    if (device.minSeconds > 1) document.getElementById("minSecondsNote").textContent = `This display needs at least ${device.minSeconds} seconds for each one. `;
    document.getElementById("mainValuesNote").hidden = (device.display !== "tft");  // Fixed on the others
    document.getElementById("lowPowerNote").classList.toggle("hidden", !device.lowPower);
    document.getElementById("installCard").classList.toggle("hidden", !device.maxInstalled);
    document.getElementById("returnTime").value = device.returnTime;
    document.getElementById("carousel").checked = device.carousel;
    document.getElementById("stayOnCO2").checked = device.stayOnCO2;
    document.getElementById("galleryLink").href = getGalleryPage();
    showScreens();
    openInstallLink();
}

function getGalleryPage() {
    return `${GALLERY_URL}?size=${device.size.join("x")}&install`;  // With "install" it shows its Install buttons
}

/**
 * Reads the screen asked in the address, as in screens.html#install=co2-wall. It stays there until the device answers,
 * because the page can reload by itself, and is then removed, so that reloading does not ask again.
 */
function openInstallLink() {
    if (!device || !location.hash.startsWith("#install=")) return;
    const match = location.hash.match(/^#install=([a-z0-9-]{1,16})$/);
    history.replaceState(null, "", location.pathname + location.search);
    // Not inside a page of another site, which could hide this one
    if (!match || window.top !== window.self) return;
    if (device.maxInstalled) getGalleryScreen(match[1]);
    else showScreenMessage("This device cannot install screens.", true);
}

async function readGallery(path) {
    const base = `${GALLERY_URL}screens/`;
    const url = new URL(path, base).href;
    if (!url.startsWith(base)) throw new Error("File outside the gallery");
    // Not fetchWithTimeout(): its time does not include the content
    const response = await fetch(url, { credentials: "omit", referrerPolicy: "no-referrer", signal: AbortSignal.timeout(15000) });
    if (!response.ok) throw new Error(`HTTP ${response.status}`);
    return response.blob();
}

/**
 * Gets a screen from the gallery, and continues as with a file chosen by hand.
 * Any page can open the link, so only the Install button can install it.
 */
async function getGalleryScreen(id) {
    const choice = ++choices;
    const size = device.size.join("x");
    document.getElementById("installForm").classList.add("hidden");
    document.getElementById("installCard").scrollIntoView({ block: "nearest" });
    showScreenMessage("Reading the gallery…");
    try {
        const index = JSON.parse(await (await readGallery("index.json")).text());
        const found = index.screens.find(item => item.id === id);
        let problem = "";
        if (!found) problem = "The gallery does not have that screen.";
        else if (!found.files[size]) problem = `${found.name}: it is not available for this display (${size}).`;
        else if (found.format > (device.format || 1)) problem = `${found.name}: it needs a newer firmware. Update the device first.`;
        const file = problem ? null : new File([await readGallery(found.files[size])], `${id}-${size}.json`);
        if (choice !== choices) return;
        if (problem) {
            showScreenMessage(problem, true);
            return;
        }
        await chooseScreen(file);
        document.getElementById("installCard").scrollIntoView({ block: "nearest" });
    } catch (error) {
        console.error("Error reading the gallery:", error);
        if (choice !== choices) return;
        showScreenMessage("Could not get the screen from the gallery. ", true);
        const link = document.createElement("a");
        link.href = getGalleryPage();
        link.target = "_blank";
        link.rel = "noopener noreferrer";
        link.textContent = "Download it there";
        document.getElementById("screenMessage").append(link, " and choose the file here.");
    }
}

/**
 * Shows the chosen file. It is added as a new screen, or proposed as a new version of the installed one with its id.
 */
async function chooseScreen(file) {
    if (!file || !device || !device.maxInstalled) return;
    const choice = ++choices;
    const install = document.getElementById("installForm");
    install.classList.add("hidden");
    showScreenMessage("");
    if (file.size === 0 || file.size > device.maxSize) {
        showScreenMessage(`${file.name}: ${describeScreenError({ error: "file size" })}.`, true);
        return;
    }
    const text = await file.text();
    if (choice !== choices) return;
    chosenText = text;
    let data = {};
    try {
        data = JSON.parse(chosenText) || {};
    } catch (error) {
        // The device says what is wrong
    }
    document.getElementById("chosenName").textContent = [data.name || file.name, data.author].filter(Boolean).join(" · ");
    const target = document.getElementById("targetScreen");
    const installed = device.screens.filter(item => !item.builtIn);
    target.replaceChildren(...installed.map(item => new Option(`In place of ${getScreenName(item)}`, item.screen)));
    if (installed.length < device.maxInstalled) target.prepend(new Option("New screen", "new"));
    const same = installed.find(item => item.id === data.id);
    target.value = same ? same.screen : target.options[0].value;
    install.classList.remove("hidden");
}

async function installScreen() {
    const button = document.getElementById("installButton");
    const screen = document.getElementById("targetScreen").value;
    const old = findScreen(screen);
    if (old && !confirm(`Replace the screen "${getScreenName(old)}"?`)) return;
    const name = document.getElementById("chosenName").textContent;
    const text = chosenText;  // Another one can be chosen while it waits
    button.disabled = true;
    try {
        await finishSaving();
        showScreenMessage("Installing…");
        const result = await postScreen("upload", screen, text);
        if (result.ok) {
            showScreenMessage(`${name}: installed.`);
            if (text === chosenText) document.getElementById("installForm").classList.add("hidden");
        } else {
            showScreenMessage(`Not installed: ${describeScreenError(result)}.`, true);
        }
    } catch (error) {
        console.error("Error installing the screen:", error);
        showScreenMessage("No answer from the device. Check in the list if the screen is installed.", true);
    }
    button.disabled = false;
    loadScreens();
}

document.addEventListener("DOMContentLoaded", () => {
    const input = document.getElementById("screenInput");
    const dropZone = document.getElementById("dropZone");
    document.getElementById("chooseButton").addEventListener("click", () => input.click());
    document.getElementById("installButton").addEventListener("click", installScreen);
    input.addEventListener("change", () => {
        chooseScreen(input.files[0]);
        input.value = "";  // So that the same file can be chosen again
    });
    sessionStorage.removeItem("screenReloads");  // See screens.html
    const settings = {
        normal: element => element.value,
        returnTime: element => readSeconds(element),
        carousel: element => element.checked,
        stayOnCO2: element => element.checked
    };
    for (const [id, read] of Object.entries(settings)) {
        document.getElementById(id).addEventListener("change", event => {
            if (!device) return;
            device[id] = read(event.target);
            saveSettings();
        });
    }
    // Anywhere in the page, or the browser would open a file dropped outside the box
    document.addEventListener("dragover", event => {
        event.preventDefault();
        dropZone.classList.add("over");
    });
    document.addEventListener("dragleave", () => dropZone.classList.remove("over"));
    document.addEventListener("drop", event => {
        event.preventDefault();
        dropZone.classList.remove("over");
        chooseScreen(event.dataTransfer.files[0]);
    });
    window.addEventListener("hashchange", openInstallLink);
    loadScreens();
});
