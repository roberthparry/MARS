"use strict";

const testResults = [];
const requests = [];
const window = { innerWidth: 800, innerHeight: 360, visualViewport: null };
const performance = { now: () => 1000 };
const bridge = { panels: { desired: null, accepted: null, sending: false, sentAt: 0 } };
let keyboardTop = Infinity;
const keyboardControl = { top: () => keyboardTop };
let rectangle = { left: 0, top: 0, right: 800, bottom: 360 };
const stage = { getBoundingClientRect: () => rectangle };
const main = { id: 1, x: 0, y: 0, width: 800, height: 360, div: { style: {} } };
const popup = { id: 2, x: 240, y: 190, width: 400, height: 128, div: { style: {} } };
const remote = { surfaces: { 1: main, 2: popup },
    getPositionsFromEvent: event => ({ x: event.pageX, y: event.pageY }) };

function requestSize(state, route) {
    requests.push({ route, width: state.desired.width, height: state.desired.height });
    state.accepted = { width: state.desired.width, height: state.desired.height };
}

function expect(condition, description) {
    if (!condition) throw new Error(description + ": " + JSON.stringify(popup.phonePresentation));
    testResults.push("PASS: " + description);
}

function visual(width, height, left = 0, top = 0) {
    window.visualViewport = { width, height, offsetLeft: left, offsetTop: top };
    bridge.panels.desired = bridge.panels.accepted = null;
    requests.length = 0;
}

visual(800, 140);
presentPanels(main, [main, popup], 1);
expect(requests.length === 1 && requests[0].route === "panels-size" && requests[0].width === 800 &&
    requests[0].height === 140 && main.width === 800 && main.height === 360,
    "landscape keyboard sizes panels to the unobscured viewport without resizing the calculator");
expect(popup.phonePresentation.y === 0 && popup.phonePresentation.scale === 1 &&
    popup.phonePresentation.y + popup.height <= 140,
    "landscape search and results remain above the keyboard at their normal font size");
presentPanels(main, [main, popup], 1);
expect(requests.length === 1, "an acknowledged panel size is not requested again on every repaint");

installCoordinates(remote);
const point = remote.getPositionsFromEvent({ pageX: popup.phonePresentation.x + 10, pageY: 20 }, 2);
expect(point.x === popup.x + 10 && point.y === popup.y + 20,
    "touch coordinates still reach the native search and result rows after a panel moves above the keyboard");

visual(800, 96);
popup.height = 90;
presentPanels(main, [main, popup], 1);
expect(requests[0].height === 96 && popup.phonePresentation.y === 0 && popup.phonePresentation.scale === 1 &&
    popup.height <= 96, "the shortest landscape space keeps a compact panel above the keyboard accessory bar");

rectangle = { left: 0, top: 56, right: 369, bottom: 778 };
main.width = 369;
main.height = 722;
popup.width = 353;
popup.height = 280;
visual(369, 350);
presentPanels(main, [main, popup], 1);
expect(requests[0].height === 294 && popup.phonePresentation.y === 0 && popup.phonePresentation.scale === 1,
    "portrait panel space excludes both the phone safe area and the onscreen keyboard");

rectangle = { left: 0, top: 0, right: 800, bottom: 360 };
main.width = 800;
main.height = 360;
popup.width = 400;
popup.height = 128;
visual(800, 140, 0, 80);
presentPanels(main, [main, popup], 1);
expect(popup.phonePresentation.y === 80 && popup.phonePresentation.y + popup.height <= 220,
    "Safari visual-viewport panning keeps the complete compact panel in the visible area");

rectangle = { left: 44, top: 0, right: 756, bottom: 320 };
main.width = 800;
main.height = 360;
visual(800, 140);
presentPanels(main, [main, popup], 0.89);
expect(requests[0].width === 800 && requests[0].height === 157 && popup.phonePresentation.scale === 1,
    "panel sizes account for landscape safe areas and the calculator's existing display scale");

rectangle = { left: 0, top: 0, right: 800, bottom: 360 };
visual(800, 360);
popup.height = 128;
presentPanels(main, [main, popup], 1);
expect(requests[0].height === 360 && popup.phonePresentation.y === 190,
    "dismissing the keyboard restores ordinary panel space and placement");

visual(800, 0);
presentPanels(main, [main, popup], 1);
expect(requests.length === 0, "an empty transitional visual viewport cannot send a zero panel size");

window.visualViewport = null;
bridge.panels.desired = bridge.panels.accepted = null;
requests.length = 0;
presentPanels(main, [main, popup], 1);
expect(requests[0].height === 360 && popup.phonePresentation.scale === 1,
    "browsers without VisualViewport keep ordinary panel positioning");

rectangle = { left: 0, top: 56, right: 369, bottom: 778 };
window.innerWidth = 369;
window.innerHeight = 800;
main.width = 369;
main.height = 722;
popup.width = 353;
popup.height = 490;
keyboardTop = 570;
bridge.panels.desired = bridge.panels.accepted = null;
requests.length = 0;
presentPanels(main, [main, popup], 1);
expect(requests[0].height === 514 && main.height === 722 && popup.phonePresentation.y === 0 &&
    popup.height <= requests[0].height,
    "the served keyboard reserves panel space without shrinking the calculator or invoking Safari's keyboard");

rectangle = { left: 0, top: 0, right: 800, bottom: 360 };
window.innerWidth = 800;
window.innerHeight = 360;
main.width = 800;
main.height = 360;
popup.width = 400;
popup.height = 200;
keyboardTop = 216;
bridge.panels.desired = bridge.panels.accepted = null;
requests.length = 0;
presentPanels(main, [main, popup], 1);
expect(requests[0].height === 216 && popup.phonePresentation.y === 0 && main.height === 360 &&
    popup.phonePresentation.y + popup.height <= keyboardTop,
    "landscape keeps the full calculator layout while the compact keyboard and selector share its visible space");
