"use strict";

const testResults = [];
const viewerRevision = 19;
const document = { visibilityState: "visible" };
const requests = [];
const redirects = [];
const window = { location: { replace: path => redirects.push(path) } };
const bridge = { checkingVersion: false, cancellations: 0, cancelTouch() { ++this.cancellations; } };
let latest = { revision: viewerRevision };
let available = true;

function expect(condition, description) {
    if (!condition) throw new Error(description);
    testResults.push("PASS: " + description);
}

function fetch(path, options) {
    requests.push({ path, options });
    const reply = { ok: available, json: () => latest };
    const chain = { value: reply,
        then(callback) { this.value = callback(this.value); return this; },
        catch() { return this; },
        finally(callback) { callback(); return this; } };
    return chain;
}

checkViewerVersion();
expect(requests.length === 1 && requests[0].path === "/viewer-version" &&
    requests[0].options.cache === "no-store" && !redirects.length && !bridge.checkingVersion,
    "reopening the current viewer checks fresh server metadata without reloading");

latest = { revision: viewerRevision + 1 };
checkViewerVersion();
expect(redirects.at(-1) === `/?phone-layout=${viewerRevision + 1}` && bridge.cancellations === 1,
    "an older viewer navigates to a fresh same-origin URL for the new version");

latest = { revision: viewerRevision - 1 };
checkViewerVersion();
expect(redirects.at(-1) === `/?phone-layout=${viewerRevision - 1}`, "a server rollback also refreshes the old document");

const count = redirects.length;
for (const revision of [0, -1, 6.5, "7", null, undefined, NaN, Infinity, 1000001]) {
    latest = { revision };
    checkViewerVersion();
}
expect(redirects.length === count, "malformed version metadata cannot navigate the app");

available = false;
latest = { revision: viewerRevision + 1 };
checkViewerVersion();
expect(redirects.length === count && !bridge.checkingVersion,
    "an unavailable update endpoint leaves the current calculator usable");

const before = requests.length;
document.visibilityState = "hidden";
checkViewerVersion();
document.visibilityState = "visible";
bridge.checkingVersion = true;
checkViewerVersion();
expect(requests.length === before, "background pages and pending checks do not issue duplicate update requests");
