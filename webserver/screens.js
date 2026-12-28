// Page to install, download and delete the screens defined in JSON files.
// The shared code (common.js and the rest) comes from ota.js, to save space in the filesystem.

const SCREEN_LABELS = { main: "Main", climate: "Climate", particles: "Particles", summary: "Summary" };

let device = null;    // Last answer of /api/screens
let chosenText = null;  // Content of the chosen file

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

function parseScreen(text) {
    try {
        return JSON.parse(text) || {};
    } catch (error) {
        return {};
    }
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
    if (!confirm(`Delete the file of the ${SCREEN_LABELS[screen]} screen? The built-in one will be shown again.`)) return;
    postScreen("delete", screen).then(result => {
        if (!result.ok) throw new Error(result.error);
        showScreenMessage(`${SCREEN_LABELS[screen]}: the built-in screen is back.`);
    }).catch(() => showScreenMessage("Could not delete the file. Try again.", true)).then(loadScreens);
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
        const answer = fetchWithTimeout("/api/screens", {}, 8000).then(response => {
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            return response.json();
        });
        return await Promise.race([answer, new Promise((resolve, reject) => setTimeout(reject, 10000, new Error("No answer")))]);
    } catch (error) {
        if (retries === 0) throw error;
        await new Promise(resolve => setTimeout(resolve, 1500));
        return readDevice(retries - 1);
    }
}

/**
 * Shows the installed screens. The names are read from the files, one at a time.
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
    document.getElementById("displaySize").textContent = device.size.join("x");
    document.getElementById("lowPowerNote").classList.toggle("hidden", !device.lowPower);

    const details = {};
    list.replaceChildren(...device.screens.map(({ screen, bytes }) => {
        const row = document.createElement("div");
        row.className = "screen-row";
        const text = document.createElement("div");
        const title = document.createElement("strong");
        title.textContent = SCREEN_LABELS[screen] || screen;
        details[screen] = document.createElement("span");
        details[screen].textContent = bytes ? `${bytes} bytes` : "Built-in";
        text.append(title, details[screen]);
        row.append(text);
        if (bytes) {
            row.append(makeButton("Download", "btn-secondary", () => downloadScreen(screen)),
                makeButton("Delete", "btn-danger", () => deleteScreen(screen)));
        }
        return row;
    }));
    for (const { screen, bytes } of device.screens) {
        if (!bytes) continue;
        try {
            const data = parseScreen(await readScreen(screen));
            details[screen].textContent = [data.name || "Not a valid file", data.author, data.license].filter(Boolean).join(" · ");
        } catch (error) {
            console.warn("Could not read the name of the screen:", error);
        }
    }
}

/**
 * Shows the chosen file, and proposes the screen to replace: the one with its name or the first built-in one.
 */
async function chooseScreen(file) {
    if (!file || !device) return;
    const install = document.getElementById("installForm");
    install.classList.add("hidden");
    showScreenMessage("");
    if (file.size === 0 || file.size > device.maxSize) {
        showScreenMessage(`${file.name}: ${describeScreenError({ error: "file size" })}.`, true);
        return;
    }
    chosenText = await file.text();
    const data = parseScreen(chosenText);
    document.getElementById("chosenName").textContent = [data.name || file.name, data.author].filter(Boolean).join(" · ");
    const target = document.getElementById("targetScreen");
    target.replaceChildren(...device.screens.map(({ screen }) => new Option(SCREEN_LABELS[screen] || screen, screen)));
    const proposed = device.screens.find(item => item.screen === data.id) || device.screens.find(item => !item.bytes);
    if (proposed) target.value = proposed.screen;
    install.classList.remove("hidden");
}

async function installScreen() {
    const button = document.getElementById("installButton");
    const screen = document.getElementById("targetScreen").value;
    const old = device.screens.find(item => item.screen === screen);
    if (old && old.bytes && !confirm(`Replace the file of the ${SCREEN_LABELS[screen]} screen?`)) return;
    button.disabled = true;
    showScreenMessage("Installing…");
    try {
        const result = await postScreen("upload", screen, chosenText);
        if (result.ok) {
            showScreenMessage(`${SCREEN_LABELS[screen]}: screen installed.`);
            document.getElementById("installForm").classList.add("hidden");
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
    sessionStorage.removeItem("screenReloads");  // See screens.html
    loadScreens();
});
