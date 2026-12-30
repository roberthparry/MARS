"use strict";

const testResults = [];
let layouts = 0;
const navigator = { maxTouchPoints: 1 };
const window = { matchMedia: () => ({ matches: false }) };
const performance = { now: () => 100 };

class Element {
    constructor(tag) {
        this.tag = tag;
        this.hidden = true;
        this.children = [];
        this.dataset = {};
        this.attributes = {};
        this.listeners = {};
        this.classList = { add() {} };
    }
    appendChild(child) { this.children.push(child); }
    replaceChildren() { this.children = []; }
    addEventListener(type, callback) { this.listeners[type] = callback; }
    setAttribute(key, value) { this.attributes[key] = value; }
    closest(tag) { return this.tag === tag ? this : null; }
    getBoundingClientRect() { return { top: 514 }; }
}

let panel = new Element("section");
const document = { getElementById: () => panel, createElement: tag => new Element(tag) };
function viewportChanged() { ++layouts; }
function expect(value, description) {
    if (!value) throw new Error(description);
    testResults.push("PASS: " + description);
}

const events = [];
const remote = { showKeyboard: true, inputSocket: { readyState: 1 },
    onKeyDown(event) { events.push({ ...event }); if (typeof onKeyDown === "function") onKeyDown(event); },
    onKeyPress(event) { events.push({ ...event }); if (typeof onKeyPress === "function") onKeyPress(event); },
    onKeyUp(event) { events.push({ ...event }); if (typeof onKeyUp === "function") onKeyUp(event); } };
const keyboard = createScreenKeyboard();
keyboard.bind(remote);
keyboard.update(remote, true);
expect(!panel.hidden && layouts === 1 && keyboard.top() === 514,
    "native text entry opens the compact served keyboard and reserves its actual height");

function press(action, value = "") {
    const button = panel.children.flatMap(row => row.children).find(item =>
        item.dataset.action === action && (!value || item.dataset.value === value));
    if (!button) throw new Error("Missing key " + action + " " + value);
    panel.listeners.click({ target: button, preventDefault() {} });
}

press("text", "q");
expect(events.length === 3 && events[0].type === "keydown" && events[0].keyCode === 0 &&
    events[1].type === "keypress" && events[1].which === 113 && events[2].type === "keyup",
    "letters use GTK's existing translated key sequence once, without a browser input");
events.length = 0;
press("shift");
press("text", "Q");
press("text", "q");
expect(events.filter(event => event.type === "keypress").map(event => event.which).join() === "81,113",
    "Shift capitalises one letter and returns to lower case");

events.length = 0;
press("mode");
press("text", "7");
press("text", "/");
press("symbols");
press("text", "π");
press("text", "√");
expect(events.filter(event => event.type === "keypress").map(event => event.which).join() === "55,47,960,8730",
    "numbers, punctuation and mathematical symbols retain their complete Unicode key values");

events.length = 0;
press("erase");
press("left");
press("right");
press("clear");
press("space");
expect(events.filter(event => event.type === "keydown").map(event => event.keyCode).join() === "8,37,39,65,8,0" &&
    events.find(event => event.keyCode === 65).ctrlKey && events.at(-2).which === 32,
    "Backspace, cursor arrows, Clear and Space use native editing operations");

press("done");
expect(panel.hidden && events.at(-1).keyCode === 9 && keyboard.top() === Infinity,
    "Done leaves native text entry and restores the full function-list space");
keyboard.update(remote, false);
expect(panel.hidden, "an unchanged native request cannot reopen a keyboard dismissed with Done");
remote.showKeyboard = false;
keyboard.update(remote, true);
remote.showKeyboard = true;
keyboard.update(remote, true);
expect(!panel.hidden, "tapping a native text field again reopens the served keyboard");

remote.inputSocket.readyState = 3;
keyboard.update(remote, false);
expect(panel.hidden, "a disconnected native calculator cannot leave an unusable keyboard visible");
const count = events.length;
press("erase");
expect(events.length === count, "hidden keyboard controls cannot send stale editing events");

remote.inputSocket.readyState = 1;
keyboard.update(remote, true);
const originalDown = remote.onKeyDown;
remote.onKeyDown = () => { throw new Error("Connection closed during key press"); };
press("erase");
expect(panel.hidden, "a connection lost during typing hides the keyboard without leaving a blocked input control");
remote.onKeyDown = originalDown;

navigator.maxTouchPoints = 0;
panel = new Element("section");
const desktop = createScreenKeyboard();
remote.inputSocket.readyState = 1;
desktop.bind(remote);
desktop.update(remote, true);
expect(panel.hidden, "desktop browsers retain their hardware keyboard without an unwanted screen keyboard");

if (typeof wireKeys !== "undefined") {
    const pressed = wireKeys.filter(item => item[0] === BROADWAY_EVENT_KEY_PRESS);
    // GDK accepts both the historical radical keysym and the Unicode-form keyval for the same character.
    const keysyms = pressed.map(item => item[1] === 0x0100221a ? 2262 : item[1]);
    expect(keysyms.join() ===
        "113,81,113,55,47,2032,2262,65288,65361,65363,97,65288,32,65289",
        "the installed GTK bridge produces the expected letters, Greek symbols, editing keys and Done navigation");
    expect(pressed.find(item => item[1] === 97)[2] === GDK_CONTROL_MASK &&
        wireKeys.length === 2 * pressed.length && wireKeys.every((item, index) => index % 2 === 0 ||
            item[0] === BROADWAY_EVENT_KEY_RELEASE && item[1] === wireKeys[index - 1][1] &&
            item[2] === wireKeys[index - 1][2]),
        "GTK receives paired native key presses/releases and a real Ctrl+A for Clear");
}
