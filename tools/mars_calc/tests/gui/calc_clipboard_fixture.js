"use strict";

const testResults = [];
let clipboardCompleted = false, clipboardFailure = "";
let gesture = false, allowed = true, available = true, resolveText;
let expected = "5/3";
let bounds = { x: 100, y: 200, width: 60, height: 40 };
const requests = [], writes = [], copied = [];

class Element {
    constructor() { this.style = {}; this.hidden = true; this.listeners = {}; }
    addEventListener(type, callback) { this.listeners[type] = callback; }
    click() {
        gesture = true;
        this.listeners.click({ preventDefault() {} });
        gesture = false;
    }
    showModal() { this.open = true; }
    close() { this.open = false; }
}

const elements = Object.fromEntries(["copy-key", "copy-feedback", "copy-fallback", "copy-value", "copy-retry", "copy-close"]
    .map(id => [id, new Element()]));
const document = { getElementById: id => elements[id] };
const button = elements["copy-key"], dialog = elements["copy-fallback"];

class AbortController { constructor() { this.signal = {}; } abort() {} }
class Blob { constructor(parts, options) { this.parts = parts; this.type = options.type; } }
class ClipboardItem { constructor(data) { this.data = data; } }
const navigator = { clipboard: {
    write(items) {
        if (!gesture) throw new Error("Clipboard write lost the trusted tap");
        writes.push(items);
        return allowed ? items[0].data["text/plain"].then(blob => { copied.push(blob.parts.join("")); }) :
            Promise.reject(new Error("Permission refused"));
    },
    writeText(text) {
        if (!gesture) throw new Error("Fallback copy lost the trusted tap");
        copied.push(text);
        return Promise.resolve();
    }
} };

function setTimeout() { return 1; }
function clearTimeout() {}
function scheduleLayout() {}
function retryLayout() {}
function expect(condition, description) {
    if (!condition) throw new Error(description);
    testResults.push("PASS: " + description);
}
async function pulse() { for (let i = 0; i < 20; ++i) await Promise.resolve(); }
async function fetch(path, options) {
    requests.push({ path, options });
    if (path === "/copied") return { ok: true };
    return path === "/copy-control" ? { ok: true, json: async () => ({ ...bounds }) } :
        { ok: available, text: () => new Promise(resolve => { resolveText = resolve; }) };
}

async function checkClipboard() {
    const control = installCopyControl();
    async function layout(main, surfaces, scale, serial = 0) {
        for (let i = 0; i < 3; ++i) { control.update(main, surfaces, scale, serial); await pulse(); }
    }
    const remote = { getPositionsFromEvent: event => ({ rootX: event.pageX + 1000, rootY: event.pageY + 1000,
        winX: event.pageX, winY: event.pageY }) };
    const main = { id: 1, width: 400, height: 800 };
    await layout(main, [main], 0.5);
    expect(!button.hidden && button.style.left === "50px" && button.style.top === "100px" &&
        button.style.width === "30px" && button.style.height === "20px",
        "browser Copy follows the native Ans rectangle and streamed display scale");
    expect(control.contains(remote, { pageX: 110, pageY: 210 }, 1) &&
        !control.contains(remote, { pageX: 170, pageY: 210 }, 1),
        "Copy is available inside the Ans label, leaving the digits outside its target");

    button.click();
    expect(writes.length === 1 && button.disabled && !copied.length && !requests.some(item => item.path === "/copied"),
        "Safari clipboard write begins during the tap before the native text response arrives");
    await pulse();
    resolveText(expected);
    await pulse();
    expect(copied.at(-1) === expected && !button.disabled && elements["copy-feedback"].textContent === "Copied" &&
        requests.at(-2).path === "/clipboard" && requests.at(-2).options.method === "POST",
        "the complete exact fraction is copied without parsing or decimal conversion");
    expect(requests.at(-1).path === "/copied" && requests.at(-1).options.method === "POST",
        "the native Ans button is told Copied only after the phone clipboard write succeeds");

    expected = "47/11 + 2/11i";
    button.click();
    await pulse();
    resolveText(expected);
    await pulse();
    expect(copied.at(-1) === expected, "complete complex text survives the clipboard bridge unchanged");

    const count = writes.length;
    control.update(main, [main, { id: 2 }], 0.5);
    expect(button.hidden && writes.length === count, "Copy cannot intercept Help or another native pop-up");
    const landscape = { id: 1, width: 800, height: 360 };
    bounds = { x: 200, y: 300, width: 80, height: 50 };
    await layout(landscape, [landscape], 1);
    expect(!button.hidden && button.style.left === "200px" && button.style.top === "300px",
        "rotating replaces the old Copy location with native landscape geometry");

    bounds.exclusions = [{ x: 260, y: 300, width: 20, height: 50 }];
    await layout(landscape, [landscape], 1, 1);
    expect(!control.contains(remote, { pageX: 270, pageY: 310 }, 1) &&
        control.contains(remote, { pageX: 210, pageY: 310 }, 1),
        "expand and Cancel controls are excluded from answer Copy");

    bounds.expanded = true;
    bounds.exclusions = [];
    const expanded = { id: 2, width: 800, height: 360, transientParent: 1 };
    await layout(landscape, [landscape, expanded], 1, 2);
    expect(!button.hidden && control.contains(remote, { pageX: 210, pageY: 310 }, 2) &&
        !control.contains(remote, { pageX: 210, pageY: 310 }, 1),
        "expanded Ans keeps Copy on its own surface rather than the keypad behind it");
    bounds.expanded = false;
    await layout(landscape, [landscape], 1, 3);

    const savedBounds = bounds;
    bounds = { x: 0, y: 0, width: 0, height: 0 };
    await layout(landscape, [landscape], 1, 4);
    const countWithoutAnswer = requests.filter(item => item.path === "/copy-control").length;
    await layout(landscape, [landscape], 1, 4);
    expect(button.hidden && !control.contains(remote, { pageX: 210, pageY: 310 }, 1) &&
        requests.filter(item => item.path === "/copy-control").length === countWithoutAnswer,
        "the separate function page has no answer Copy target and does not repeatedly request one while idle");
    bounds = savedBounds;
    await layout(landscape, [landscape], 1, 5);
    expect(!button.hidden, "returning to the calculator restores its native answer Copy target");

    allowed = false;
    const acknowledgements = requests.filter(item => item.path === "/copied").length;
    button.click();
    await pulse();
    resolveText(expected);
    await pulse();
    expect(dialog.open && elements["copy-value"].value === expected && !button.disabled &&
        requests.filter(item => item.path === "/copied").length === acknowledgements,
        "a refused clipboard write offers the already fetched complete value for a second explicit tap");
    elements["copy-retry"].click();
    await pulse();
    expect(!dialog.open && copied.at(-1) === expected &&
        requests.filter(item => item.path === "/copied").length === acknowledgements + 1,
        "fallback Copy uses its own trusted tap and confirms success on Ans");

    available = false;
    button.click();
    await pulse();
    expect(!button.disabled && !dialog.open && elements["copy-feedback"].textContent.includes("Could not copy"),
        "an unavailable native calculator reports failure without copying stale text");
    control.hide();
    expect(button.hidden, "a reconnect hides the old native Copy target");
    clipboardCompleted = true;
}

checkClipboard().catch(error => { clipboardFailure = String(error); });
