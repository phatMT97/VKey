"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

// Sciter numbers its keys itself: Enter arrives as keyCode 257, not 13.
const ENTER = { code: "Enter", keyCode: 257 };
const NUMPAD_ENTER = { code: "NumpadEnter", keyCode: 335 };
const SPACE = { code: "Space", keyCode: 32 };
const LETTER = { code: "KeyA", keyCode: 65 };

function element() {
    const classes = new Set();
    const handlers = {};
    return {
        value: "",
        textContent: "",
        style: {},
        classList: {
            add: function (name) { classes.add(name); },
            remove: function (name) { classes.delete(name); },
            contains: function (name) { return classes.has(name); }
        },
        setAttribute: function () {},
        getAttribute: function () { return null; },
        addEventListener: function (name, handler) { handlers[name] = handler; },
        dispatchEvent: function () {},
        focus: function () {},
        closest: function () { return element(); },
        querySelector: function () { return null; },
        appendChild: function () {},
        press: function (key) {
            const event = Object.assign({ prevented: false, preventDefault: function () { this.prevented = true; } }, key);
            (this.onkeydown || handlers.keydown).call(this, event);
            return event.prevented;
        }
    };
}

function loadPage(script, toggles) {
    const elements = {};
    const sandbox = {
        document: {
            getElementById: function (id) { return elements[id] || (elements[id] = element()); },
            querySelectorAll: function () { return toggles || []; },
            createElement: element,
            addEventListener: function () {}
        },
        Event: function () {},
        initSubDialog: function () {}
    };
    vm.createContext(sandbox);
    vm.runInContext(fs.readFileSync(path.join(__dirname, "../../src/app/ui", script), "utf8"), sandbox);
    return { sandbox: sandbox, elements: elements };
}

function testEnterAddsTheTypedWord() {
    for (const key of [ENTER, NUMPAD_ENTER]) {
        const page = loadPage("spellexclusions/spellexclusions.js");
        page.sandbox.initLexiconDialog();
        const input = page.elements["entry-name"];
        input.value = "vkey";

        assert.equal(input.press(LETTER), false);
        assert.equal(page.elements["val-action"], undefined);

        assert.equal(input.press(key), true);
        assert.equal(page.elements["val-action"].value, "add");
        assert.equal(page.elements["val-entry-name"].value, "vkey");
    }
}

function testEnterAndSpaceTurnAnIconSwitch() {
    for (const key of [ENTER, NUMPAD_ENTER, SPACE]) {
        const toggle = element();
        const page = loadPage("iconsettings/iconsettings.js", [toggle]);
        page.sandbox.initializeIconToggles();

        toggle.press(LETTER);
        assert.equal(toggle.classList.contains("checked"), false);
        assert.equal(toggle.press(key), true);
        assert.equal(toggle.classList.contains("checked"), true);
    }
}

testEnterAddsTheTypedWord();
testEnterAndSpaceTurnAnIconSwitch();

console.log("Enter key tests passed");
