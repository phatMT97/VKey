"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const utilsScript = fs.readFileSync(
    path.join(__dirname, "../../src/app/ui/shared/utils.js"),
    "utf8"
);

let shown = null;
const frames = [];
const body = {
    getAttribute: function () { return null; },
    appendChild: function (toast) { toast.parentElement = body; shown = toast; }
};

function toastElement() {
    const classes = new Set();
    const toast = {
        parentElement: null,
        style: {},
        isVisible: function () { return classes.has("visible"); },
        remove: function () { toast.parentElement = null; shown = null; },
        classList: {
            add: function (name) {
                assert.ok(toast.parentElement, "Sciter crashes when a removed toast starts its transition");
                classes.add(name);
            },
            remove: function (name) { classes.delete(name); }
        }
    };
    return toast;
}

const sandbox = {
    document: {
        body: body,
        createElement: toastElement,
        querySelector: function () { return shown; }
    },
    requestAnimationFrame: function (callback) { frames.push(callback); },
    setTimeout: function () { return 1; },
    clearTimeout: function () {}
};
vm.runInNewContext(utilsScript, sandbox);

// Importing a list shows one toast per entry, all before the next frame.
sandbox.showToast("first");
sandbox.showToast("second");
while (frames.length) frames.shift()();

assert.equal(shown.textContent, "second");
assert.ok(shown.isVisible());

// The toast lies over the tabs: it has to be gone before a click gets there.
const toast = shown;
assert.notEqual(toast.style.display, "none");
toast.onmousemove();
assert.equal(toast.style.display, "none");

// A late mouse event must not touch a toast that is gone.
sandbox.showToast("third");
while (frames.length) frames.shift()();
const removed = shown;
removed.remove();
removed.classList.remove = function () { assert.fail("Sciter crashes when a removed toast starts its transition"); };
removed.onmousemove();
