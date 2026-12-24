"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const captureScript = fs.readFileSync(
    path.join(__dirname, "../../src/app/ui/shared/hotkey-capture.js"),
    "utf8"
);

function element() {
    const attributes = new Map();
    const listeners = {};
    return {
        style: {},
        textContent: "",
        setAttribute: function (name, value) { attributes.set(name, value); },
        removeAttribute: function (name) { attributes.delete(name); },
        hasAttribute: function (name) { return attributes.has(name); },
        addEventListener: function (type, handler) { listeners[type] = handler; },
        click: function () { listeners.click(); }
    };
}

function openCapture(allowBareModifier) {
    const elements = {
        "capture-overlay": element(),
        "capture-preview": element(),
        "btn-capture-save": element(),
        "btn-capture-cancel": element()
    };
    const box = {
        committed: null,
        preview: function () { return elements["capture-preview"].textContent; },
        canSave: function () { return !elements["btn-capture-save"].hasAttribute("disabled"); },
        save: function () { elements["btn-capture-save"].click(); }
    };
    const sandbox = {
        window: {},
        document: {
            getElementById: function (id) { return elements[id] || null; },
            on: function (type, handler) {
                box.press = function (code, modifiers) {
                    handler(Object.assign({
                        code: code,
                        preventDefault: function () {},
                        stopPropagation: function () {}
                    }, modifiers));
                };
            }
        }
    };

    vm.createContext(sandbox);
    vm.runInContext(captureScript, sandbox);
    const capture = sandbox.window.NextKeyHotkeyCapture.create({
        allowDoubleTap: allowBareModifier,
        allowBareModifier: allowBareModifier,
        onCommit: function (vk, mods) { box.committed = { vk: vk, mods: mods }; }
    });
    box.isOpen = capture.isOpen;
    capture.open();
    return box;
}

function testBareKeyIsRefusedWhenModifierIsRequired() {
    ["KeyA", "Digit5", "Numpad5", "Space", "Escape", "Enter", "Delete"].forEach(function (code) {
        const box = openCapture(false);
        box.press(code);
        assert.equal(box.preview(), "—", code);
        assert.equal(box.canSave(), false, code);
        assert.equal(box.isOpen(), true, code);

        box.save();
        assert.equal(box.committed, null, code);
    });
}

// Shift+A is the capital letter A.
function testShiftAloneIsNotEnough() {
    ["KeyA", "Digit5", "Quote", "Insert"].forEach(function (code) {
        const box = openCapture(false);
        box.press(code, { shiftKey: true });
        assert.equal(box.preview(), "—", code);
        assert.equal(box.canSave(), false, code);
    });

    const withCtrl = openCapture(false);
    withCtrl.press("KeyA", { ctrlKey: true, shiftKey: true });
    withCtrl.save();
    assert.deepEqual(withCtrl.committed, { vk: 0x41, mods: 0x03 });

    const functionKey = openCapture(false);
    functionKey.press("F5", { shiftKey: true });
    functionKey.save();
    assert.deepEqual(functionKey.committed, { vk: 0x74, mods: 0x02 });

    const hotkeysDialog = openCapture(true);
    hotkeysDialog.press("KeyA", { shiftKey: true });
    hotkeysDialog.save();
    assert.deepEqual(hotkeysDialog.committed, { vk: 0x41, mods: 0x02 });
}

function testRefusedKeyDropsThePreviousCombination() {
    const box = openCapture(false);
    box.press("KeyC", { ctrlKey: true, shiftKey: true });
    assert.equal(box.preview(), "Ctrl+Shift+C");
    assert.equal(box.canSave(), true);

    box.press("KeyA");
    assert.equal(box.canSave(), false);
    box.save();
    assert.equal(box.committed, null);
}

function testCombinationsAndFunctionKeysAreAccepted() {
    const combo = openCapture(false);
    combo.press("KeyC", { ctrlKey: true, shiftKey: true });
    combo.save();
    assert.deepEqual(combo.committed, { vk: 0x43, mods: 0x03 });
    assert.equal(combo.isOpen(), false);

    for (let n = 1; n <= 24; n++) {
        const box = openCapture(false);
        box.press("F" + n);
        box.save();
        assert.deepEqual(box.committed, { vk: 0x6F + n, mods: 0 }, "F" + n);
    }
}

function testHotkeysDialogStillAcceptsBareKeys() {
    const box = openCapture(true);
    box.press("Escape");
    box.save();
    assert.deepEqual(box.committed, { vk: 0x1B, mods: 0 });
}

testBareKeyIsRefusedWhenModifierIsRequired();
testShiftAloneIsNotEnough();
testRefusedKeyDropsThePreviousCombination();
testCombinationsAndFunctionKeysAreAccepted();
testHotkeysDialogStillAcceptsBareKeys();

console.log("Hotkey capture tests passed");
