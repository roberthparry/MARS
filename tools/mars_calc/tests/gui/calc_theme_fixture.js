"use strict";

// Exercise the served palette bridge without replacing the native skin catalogue.
const testResults = [];
let themeCompleted = false, themeFailure = "";
let now = 0, online = true, requests = 0, writes = 0, resolveReply;
let palette = ":root{--calc-paper:#111111;--calc-ink:#eeeeee;--calc-accent:#ccaa66;}";
let available = true, rejected = false, held = false;
const style = {
    value: "",
    set textContent(text) { this.value = text; ++writes; },
    get textContent() { return this.value; }
};
const document = { visibilityState: "visible", getElementById: () => style };
const performance = { now: () => now };
function connected() { return online; }
async function fetch(path, options) {
    if (path !== "/theme" || options.cache !== "no-store") throw new Error("Unexpected palette request");
    ++requests;
    if (rejected) throw new Error("Disconnected");
    if (held) await new Promise(resolve => { resolveReply = resolve; });
    return { ok: available, text: async () => palette };
}
function expect(condition, description) {
    if (!condition) throw new Error(description);
    testResults.push("PASS: " + description);
}

async function checkTheme() {
    const theme = installTheme();
    await theme.refresh();
    expect(requests === 1 && writes === 1 && style.textContent === palette,
        "the keyboard receives the calculator's selected native palette");
    await theme.refresh();
    expect(requests === 1, "layout changes do not repeatedly fetch a palette within the refresh interval");
    now += 1000;
    await theme.refresh();
    expect(requests === 2 && writes === 1, "an unchanged skin does not trigger repeated style mutations");
    palette = ":root{--calc-paper:#082019;--calc-ink:#ffffff;--calc-accent:#66bb99;}";
    await theme.refresh(true);
    expect(writes === 2 && style.textContent === palette, "changing the selected skin updates the keyboard colours");
    const saved = palette;
    available = false;
    await theme.refresh(true);
    available = true;
    rejected = true;
    await theme.refresh(true);
    rejected = false;
    palette = "<html>Unavailable</html>";
    await theme.refresh(true);
    palette = ":root{" + "x".repeat(8192) + "}";
    await theme.refresh(true);
    expect(writes === 2 && style.textContent === saved,
        "failed, malformed and oversized responses retain the last working palette");
    const before = requests;
    online = false;
    await theme.refresh(true);
    online = true;
    document.visibilityState = "hidden";
    await theme.refresh(true);
    document.visibilityState = "visible";
    expect(requests === before, "hidden or disconnected viewers do not request theme changes");
    palette = saved;
    held = true;
    const pending = theme.refresh(true);
    await theme.refresh(true);
    expect(requests === before + 1, "concurrent layout updates share a single pending theme request");
    resolveReply();
    await pending;
    expect(writes === 2, "finishing a repeated palette request leaves the existing themed keyboard intact");
    themeCompleted = true;
}

Promise.resolve().then(checkTheme).catch(error => { themeFailure = String(error); });
