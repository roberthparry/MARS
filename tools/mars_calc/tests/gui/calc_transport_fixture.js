"use strict";

const testResults = [];
const requests = [];
const document = { visibilityState: "visible" };
const performance = { now: () => 1000 };
const bridge = { desired: { width: 800, height: 360 }, sending: false, maximumDimension: 4096 };
let transportCompleted = false;
let transportFailure = "";
let available = true;
let layouts = 0;

class AbortController {
    constructor() { this.signal = {}; }
    abort() { this.signal.aborted = true; }
}

function setTimeout() { return 1; }
function clearTimeout() {}
function connected() { return true; }
function scheduleLayout() { ++layouts; }
function retryLayout() {}

function expect(condition, description) {
    if (!condition) throw new Error(description);
    testResults.push("PASS: " + description);
}

async function fetch(path, options) {
    requests.push({ path, options });
    return { ok: available, json: async () => ({ ...JSON.parse(options.body), columns: 12 }) };
}

async function checkTransport() {
    await requestSize();
    const sent = requests[0];
    expect(sent.path === "/size" && sent.options.method === "POST" && sent.options.cache === "no-store" &&
        sent.options.headers["Content-Type"] === "application/json" &&
        sent.options.body === '{"width":800,"height":360}',
        "rotation posts bounded dimensions as JSON to the installed native bridge");
    expect(bridge.accepted.columns === 12 && !bridge.sending && bridge.controller === null && layouts === 1,
        "confirmed native geometry releases the pending request and schedules layout");

    const panels = { desired: { width: 369, height: 180 }, sending: false };
    await requestSize(panels, "panels-size");
    expect(requests[1].path === "/panels-size" && panels.accepted.height === 180,
        "keyboard panels use their separate native resizing route");

    available = false;
    await requestSize();
    expect(bridge.accepted === null && !bridge.sending && bridge.controller === null,
        "a restarting calculator leaves layout retryable rather than stuck in a pending request");

    const count = requests.length;
    document.visibilityState = "hidden";
    await requestSize();
    document.visibilityState = "visible";
    bridge.sending = true;
    await requestSize();
    expect(requests.length === count, "hidden pages and outstanding requests do not send duplicate layout changes");
    transportCompleted = true;
}

checkTransport().catch(error => { transportFailure = String(error); });
