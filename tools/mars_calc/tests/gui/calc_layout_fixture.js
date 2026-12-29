"use strict";

const testResults = [];
const viewport = { clientWidth: 800, clientHeight: 360 };
const bridge = { desired: null, accepted: null, landscapeMinimum: 720,
    landscapeMinimumHeight: 320, maximumDimension: 4096 };
let now = 0;
const performance = { now: () => now };
function retryLayout() {}

function expect(condition, description) {
    if (!condition) throw new Error(description);
    testResults.push("PASS: " + description);
}

function sizeMatches(main, target) {
    return bridge.accepted && main.width === target.width && main.height >= target.height;
}

let size = calculatorSize({ width: 369, height: 722 }, true);
expect(size.width === 800 && size.height === 360,
    "landscape uses the full available width without inheriting the portrait height");

bridge.desired = { width: 800, height: 360 };
bridge.accepted = true;
calculatorSize({ width: 800, height: 722 }, true);
now += 220;
size = calculatorSize({ width: 800, height: 360 }, true);
expect(size.width === 800 && size.height === 360,
    "intermediate rotation geometry cannot lock the calculator into an oversized landscape height");

calculatorSize({ width: 800, height: 400 }, true);
now += 220;
size = calculatorSize({ width: 800, height: 400 }, true);
const scale = Math.min(viewport.clientWidth / size.width, viewport.clientHeight / size.height);
expect(size.height === 400 && Math.abs(size.width * scale - viewport.clientWidth) < 1,
    "a native minimum height widens the calculator to reclaim the gap beside its landscape controls");

bridge.desired = size;
expect(JSON.stringify(calculatorSize(size, true)) === JSON.stringify(size),
    "the confirmed landscape size stays stable instead of repeatedly growing or shrinking");

viewport.clientWidth = 369;
viewport.clientHeight = 722;
size = calculatorSize({ width: 889, height: 400 }, false);
expect(size.width === 369 && size.height === 722,
    "returning to portrait restores its own dimensions and title-bar controls");

viewport.clientWidth = 720;
viewport.clientHeight = 260;
size = calculatorSize({ width: 369, height: 722 }, true);
expect(Math.abs(size.width / size.height - 720 / 260) < 0.01,
    "short landscape screens keep the full safe width and all four keypad rows");

viewport.clientWidth = 12000;
viewport.clientHeight = 5000;
size = calculatorSize({ width: 369, height: 722 }, true);
expect(size.width <= 4096 && size.height <= 4096,
    "oversized browser windows retain the native dimension limit");
