"use strict";

const testResults = [];
const timers = new Map();
let timerId = 0;
let inputActive = false;
let layouts = 0;
const bridge = {};
const keyboardControl = { visible: false, bind() { this.visible = false; },
    update(value) { this.visible = value.showKeyboard; } };
const performance = { now: () => 100 };
let answerTarget = false, copiedAnswers = 0;
const copyControl = { contains: () => answerTarget, copy: () => { ++copiedAnswers; } };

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
const remote = { document, surfaces: { 1: { id: 1, div: surface } }, inputSocket: { readyState: 1 },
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
    onMouseMove: event => events.push(["pointer", event.pageX, event.pageY]),
    onMouseWheel: event => events.push(["wheel", event.wheelDelta, event.pageX, event.pageY]) };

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
const firstWheel = events.findIndex(event => event[0] === "wheel");
expect(firstWheel > 0 && events[firstWheel - 1][0] === "pointer" &&
    events.filter(event => event[0] === "pointer").every(event => event[1] === 50 && event[2] === 150) &&
    events.filter(event => event[0] === "wheel").every(event => event[2] === 50 && event[3] === 150),
    "wheel events restore GTK pointer focus inside the original list even when the finger leaves it");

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
const keyboard = { style: {}, attributes: {}, focuses: 0, blurs: 0, preparations: 0,
    setAttribute(name, value) { this.attributes[name] = value; ++this.preparations; },
    focus() { ++this.focuses; document.activeElement = this; },
    blur() { ++this.blurs; document.activeElement = null; } };
remote.fakeInput = keyboard;
remote.showKeyboard = true;
remote.showKeyboardChanged = false;
document.fire("touchstart");
document.fire("touchend");
expect(keyboardControl.visible && keyboard.focuses === 0 && !remote.showKeyboardChanged,
    "a native text-entry request opens the served keyboard without focusing Safari input");
expect(keyboard.style.left === "0px" && keyboard.style.top === "0px" && keyboard.readOnly &&
    keyboard.attributes.inputmode === "none" && keyboard.attributes.tabindex === "-1",
    "a text bridge created after frame load cannot summon the system keyboard");

reset();
keyboard.blur();
document.fire("touchstart");
document.fire("touchend");
expect(keyboardControl.visible && keyboard.focuses === 0,
    "later text-entry taps retain the served keyboard without Safari focus");

reset();
keyboard.blur();
document.fire("touchstart");
document.fire("touchmove", 50, 45);
document.fire("touchend", 50, 45);
expect(keyboard.focuses === 0 && document.activeElement === null,
    "scrolling a list never focuses a hidden browser input");

reset();
document.fire("touchstart");
document.fire("touchcancel");
expect(keyboard.focuses === 0, "a cancelled tap cannot summon the system keyboard");

reset();
remote.showKeyboard = false;
document.fire("touchstart");
document.fire("touchend");
expect(keyboard.focuses === 0 && !keyboardControl.visible,
    "calculator keys do not request a keyboard when native text entry is inactive");

reset();
remote.showKeyboard = true;
remote.showKeyboardChanged = true;
remote.updateKeyboardStatus();
expect(keyboardControl.visible && document.activeElement !== keyboard,
    "the native keyboard request shows the served keyboard instead of focusing Safari input");
remote.showKeyboard = false;
remote.showKeyboardChanged = true;
remote.updateKeyboardStatus();
expect(!keyboardControl.visible, "the native hide request dismisses the served keyboard");
expect(keyboard.preparations === 2, "idle layout checks do not rewrite the hidden input or create repaint loops");

reset();
target.surfaceId = 0;
const browserInputTap = document.fire("touchstart");
expect(!browserInputTap.prevented && !inputActive,
    "browser input outside a native surface keeps its ordinary touch focus behaviour");
target.surfaceId = 1;

reset();
answerTarget = true;
document.fire("touchstart");
document.fire("touchend");
expect(copiedAnswers === 1, "tapping Ans copies within the trusted touch release");

reset();
document.fire("touchstart", 50, 150);
document.fire("touchmove", 50, 95);
document.fire("touchend", 50, 95);
expect(copiedAnswers === 1, "scrolling a long expanded answer does not copy it");

reset();
document.fire("touchstart", 50, 100);
document.fire("touchmove", 100, 100);
document.fire("touchend", 100, 100);
expect(copiedAnswers === 1, "horizontal answer panning does not become a Copy tap");

reset();
document.fire("touchstart");
document.fire("touchcancel");
expect(copiedAnswers === 1, "a cancelled answer touch does not change the clipboard");

reset();
answerTarget = false;
document.fire("touchstart");
document.fire("touchend");
expect(copiedAnswers === 1, "keypad and expand controls never invoke answer Copy");

if (typeof onMouseMove === "function" && typeof onMouseWheel === "function") {
    reset();
    surfaces[1] = { ...remote.surfaces[1], x: 0, y: 0 };
    surface.surface = surfaces[1];
    remote.onMouseMove = onMouseMove;
    remote.onMouseWheel = onMouseWheel;
    document.fire("touchstart", 50, 150);
    document.fire("touchmove", 50, 90);
    document.fire("touchmove", 50, -20);
    document.fire("touchend", 50, -20);
    expect(wirePointerEvents[0][0] === BROADWAY_EVENT_POINTER_MOVE &&
        wirePointerEvents[0][5] === 50 && wirePointerEvents[0][6] === 150 &&
        wirePointerEvents.filter(event => event[0] === BROADWAY_EVENT_SCROLL).every(event =>
            event[1] === 1 && event[2] === 1 && event[7] === 0 && event[8] === 1) &&
        wirePointerEvents.filter(event => event[0] === BROADWAY_EVENT_SCROLL).length >= 3,
        "the installed GTK bridge receives real pointer motion inside the list before downward wheel scrolling");
    wirePointerEvents.length = 0;
    document.fire("touchstart", 50, 60);
    document.fire("touchmove", 50, 130);
    document.fire("touchend", 50, 130);
    expect(wirePointerEvents[0][0] === BROADWAY_EVENT_POINTER_MOVE &&
        wirePointerEvents.filter(event => event[0] === BROADWAY_EVENT_SCROLL).every(event => event[8] === 0),
        "reverse swipes retain their native list target and upward scrolling direction");
}
