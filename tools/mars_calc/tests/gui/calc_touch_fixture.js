"use strict";

const testResults = [];
const timers = new Map();
let timerId = 0;
let inputActive = false;
let layouts = 0;
const bridge = {};
const performance = { now: () => 100 };

function setTimeout(callback, delay) {
    const id = ++timerId;
    timers.set(id, { callback, delay });
    return id;
}

function clearTimeout(id) {
    timers.delete(id);
}

function scheduleLayout() {
    ++layouts;
}

function retryLayout() {
    ++layouts;
}

function connected() {
    return remote.inputSocket.readyState === 1;
}

class Target {
    constructor() {
        this.listeners = new Map();
        this.surfaceId = 1;
    }

    addEventListener(type, callback) {
        if (!this.listeners.has(type)) this.listeners.set(type, new Set());
        this.listeners.get(type).add(callback);
    }

    removeEventListener(type, callback) {
        this.listeners.get(type)?.delete(callback);
    }

    fire(type, x = 50, y = 100, identifier = 7) {
        const event = { type, timeStamp: 100, shiftKey: false, ctrlKey: false, altKey: false,
            changedTouches: [{ identifier, target, pageX: x, pageY: y }],
            prevented: false, preventDefault() { this.prevented = true; }, stopImmediatePropagation() {} };
        for (const callback of [...(this.listeners.get(type) || [])]) callback(event);
        return event;
    }
}

const document = new Target();
const target = new Target();
const surface = new Target();
const events = [];
const remote = { document, surfaces: { 1: { div: surface } }, inputSocket: { readyState: 1 },
    getSurfaceId: touch => touch.target.surfaceId,
    onTouchStart: event => events.push(["start", event.changedTouches[0].pageX, event.changedTouches[0].pageY]),
    onTouchMove: event => events.push(["move", event.changedTouches[0].pageX, event.changedTouches[0].pageY]),
    onTouchEnd: event => {
        remote.updateKeyboardStatus();
        events.push(["end", event.changedTouches[0].pageX, event.changedTouches[0].pageY]);
    },
    updateKeyboardStatus: () => {
        if (remote.fakeInput && remote.showKeyboardChanged) {
            remote.showKeyboardChanged = false;
            if (remote.showKeyboard) remote.fakeInput.focus();
            else remote.fakeInput.blur();
        }
    },
    onMouseWheel: event => events.push(["wheel", event.wheelDelta]) };

function expect(condition, description) {
    if (!condition) throw new Error(description + ": " + JSON.stringify(events));
    testResults.push("PASS: " + description);
}

function reset() {
    bridge.cancelTouch();
    events.length = 0;
    remote.inputSocket.readyState = 1;
}

installKeyboardEvents(remote);
installTouchEvents(remote);
document.fire("touchstart");
document.fire("touchend");
expect(!inputActive && events.length === 2 && events[0][0] === "start" && events[1][0] === "end" &&
    events[1][1] === 50 && timers.size === 0, "tap presses and releases the native control");

reset();
document.fire("touchstart", 50, 150);
document.fire("touchmove", 50, 105);
document.fire("touchmove", 50, 50);
document.fire("touchend", 50, 50);
expect(!inputActive && events.filter(event => event[0] === "end").length === 1 &&
    events.some(event => event[0] === "end" && event[1] === -1000) &&
    events.filter(event => event[0] === "wheel").length >= 3 &&
    !events.some(event => event[0] === "move"), "upward swipe scrolls without dragging text or activating the pressed item");

reset();
document.fire("touchstart", 50, 50);
document.fire("touchmove", 50, 120);
document.fire("touchend", 50, 120);
expect(events.some(event => event[0] === "wheel" && event[1] > 0), "downward swipe scrolls in the opposite direction");

reset();
document.fire("touchstart", 20, 50);
document.fire("touchmove", 90, 50);
document.fire("touchend", 90, 50);
expect(events.some(event => event[0] === "move") && !events.some(event => event[0] === "wheel") &&
    events.at(-1)[1] === 90, "horizontal slider drags retain native touch handling");

reset();
document.fire("touchstart");
target.fire("touchend");
expect(!inputActive && events.length === 2, "release on the original detached paint target completes the gesture");

reset();
document.fire("touchstart");
document.fire("touchcancel");
expect(!inputActive && events.at(-1)[1] === -1000 && timers.size === 0, "cancelled touch releases the native control");

reset();
document.fire("touchstart");
for (const callback of [...document.listeners.get("touchcancel")]) {
    callback({ type: "touchcancel", changedTouches: [], preventDefault() {}, stopImmediatePropagation() {} });
}
expect(!inputActive && timers.size === 0, "cancellation without a changed-touch list cannot leave capture stuck");

reset();
document.fire("touchstart");
const watchdog = [...timers.values()][0];
expect(watchdog?.delay === 5000, "an active gesture has a bounded lost-release watchdog");
watchdog.callback();
expect(!inputActive && timers.size === 0 && document.listeners.get("touchmove").size === 1 &&
    target.listeners.get("touchend").size === 0,
    "a missing release cannot permanently block layout and reconnection");

reset();
document.fire("touchstart");
remote.inputSocket.readyState = 0;
bridge.cancelTouch();
expect(!inputActive && events.length === 1 && timers.size === 0, "connection loss clears gesture capture without sending to a dead socket");

reset();
document.fire("touchstart");
document.fire("touchend", 50, 100, 99);
expect(inputActive, "an unrelated finger release does not finish the active gesture");
document.fire("touchend");
expect(!inputActive && layouts > 0, "the matching release restores layout processing");

reset();
const originalEnd = remote.onTouchEnd;
remote.onTouchEnd = () => { throw new Error("Surface was removed by a repaint"); };
document.fire("touchstart");
document.fire("touchend");
expect(!inputActive && timers.size === 0 && target.listeners.get("touchend").size === 0,
    "a discarded surface cannot leave the input or layout gate stuck");
remote.onTouchEnd = originalEnd;

reset();
const originalStart = remote.onTouchStart;
remote.onTouchStart = () => { throw new Error("Frame disconnected while pressing"); };
document.fire("touchstart");
expect(!inputActive && timers.size === 0, "a failed press restores interaction and reconnect scheduling");
remote.onTouchStart = originalStart;

reset();
document.fire("touchend");
expect(events.length === 0 && !inputActive, "a stray release is not forwarded as an unmatched native touch");

reset();
const keyboard = { style: {}, attributes: {}, focuses: 0, blurs: 0,
    setAttribute(name, value) { this.attributes[name] = value; },
    focus() { ++this.focuses; document.activeElement = this; },
    blur() { ++this.blurs; document.activeElement = null; } };
remote.fakeInput = keyboard;
remote.showKeyboard = true;
remote.showKeyboardChanged = false;
document.fire("touchstart");
document.fire("touchend");
expect(document.activeElement === keyboard && keyboard.focuses === 1 && !remote.showKeyboardChanged,
    "a tap opens the requested mobile keyboard after its native focus notification was already consumed");
expect(keyboard.style.left === "0px" && keyboard.style.top === "0px" && keyboard.style.fontSize === "16px" &&
    keyboard.attributes.autocapitalize === "off" && keyboard.attributes.autocorrect === "off" && !keyboard.spellcheck,
    "a keyboard input created after frame load is prepared before focusing");

reset();
keyboard.blur();
document.fire("touchstart");
document.fire("touchend");
expect(document.activeElement === keyboard && keyboard.focuses === 2,
    "a later tap reopens a dismissed keyboard without requiring a new native focus change");

reset();
keyboard.blur();
document.fire("touchstart");
document.fire("touchmove", 50, 45);
document.fire("touchend", 50, 45);
expect(keyboard.focuses === 2 && document.activeElement === null,
    "scrolling a list does not reopen the keyboard");

reset();
document.fire("touchstart");
document.fire("touchcancel");
expect(keyboard.focuses === 2, "a cancelled tap does not reopen the keyboard");

reset();
remote.showKeyboard = false;
document.fire("touchstart");
document.fire("touchend");
expect(keyboard.focuses === 2, "calculator keys do not request a keyboard when native text entry is inactive");

reset();
remote.showKeyboard = true;
remote.showKeyboardChanged = true;
remote.updateKeyboardStatus();
expect(document.activeElement === keyboard, "the native keyboard request still focuses the browser input");
remote.showKeyboard = false;
remote.showKeyboardChanged = true;
remote.updateKeyboardStatus();
expect(document.activeElement === null, "the native hide request still dismisses the browser input");

reset();
target.surfaceId = 0;
const browserInputTap = document.fire("touchstart");
expect(!browserInputTap.prevented && !inputActive,
    "browser input outside a native surface keeps its ordinary touch focus behaviour");
target.surfaceId = 1;
