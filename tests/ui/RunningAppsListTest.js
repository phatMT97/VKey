"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const utilsScript = fs.readFileSync(
    path.join(__dirname, "../../src/app/ui/shared/utils.js"),
    "utf8"
);

function element() {
    const classes = new Set();
    const handlers = {};
    return {
        value: "",
        children: [],
        classList: {
            add: function (name) { classes.add(name); },
            remove: function (name) { classes.delete(name); },
            contains: function (name) { return classes.has(name); }
        },
        set innerHTML(html) { this.children = html ? [html] : []; },
        appendChild: function (child) { this.children.push(child); },
        setAttribute: function () {},
        addEventListener: function (name, handler) { handlers[name] = handler; },
        send: function (name) {
            const event = { stopped: false, stopPropagation: function () { this.stopped = true; } };
            if (handlers[name]) handlers[name].call(this, event);
            return event;
        },
        focus: function () { this.send("focus"); }
    };
}

function openPage() {
    const elements = { "app-name": element(), "running-apps-dropdown": element(), "btn-refresh": element() };
    const sandbox = {
        document: {
            getElementById: function (id) { return elements[id] || null; },
            createElement: element,
            addEventListener: function () {}
        },
        setTimeout: function () {}
    };
    vm.runInNewContext(utilsScript, sandbox);

    let running = ["chrome.exe", "notepad.exe", "notepad++.exe"];
    const list = sandbox.createRunningAppsDropdown({
        triggerAction: function (action) {
            assert.equal(action, "get-running-apps");
            list.setApps(running);
        }
    });
    list.init();

    const input = elements["app-name"];
    const box = elements["running-apps-dropdown"];
    return {
        input: input,
        refresh: elements["btn-refresh"],
        start: function (app) { running = running.concat(app); },
        type: function (text) { input.value = text; input.send("input"); },
        shown: function () {
            return box.classList.contains("visible") ? box.children.map(function (item) { return item.textContent; }) : null;
        },
        pick: function (index) { box.children[index].send("click"); }
    };
}

function testShowsWhatMatches() {
    const page = openPage();
    assert.equal(page.shown(), null);

    page.input.focus();
    assert.deepEqual(page.shown(), ["chrome.exe", "notepad.exe", "notepad++.exe"]);

    page.type("NOTE");
    assert.deepEqual(page.shown(), ["notepad.exe", "notepad++.exe"]);

    page.pick(1);
    assert.equal(page.input.value, "notepad++.exe");
    assert.equal(page.shown(), null);
}

// The list lies over the "Add" button. An open one, also with nothing or only a message in it,
// takes the click that should add an app that is not running.
function testClosesWhenNothingMatches() {
    const page = openPage();
    page.input.focus();
    page.type("game.exe");
    assert.equal(page.shown(), null);

    page.type("");
    assert.deepEqual(page.shown(), ["chrome.exe", "notepad.exe", "notepad++.exe"]);
}

function testKnowsAppsStartedMeanwhile() {
    const page = openPage();
    page.input.focus();
    page.start("game.exe");
    page.type("game");
    assert.equal(page.shown(), null);

    // A click that reaches the document counts as one beside the list and closes it.
    assert.equal(page.refresh.send("click").stopped, true);
    assert.deepEqual(page.shown(), ["game.exe"]);
}

testShowsWhatMatches();
testClosesWhenNothingMatches();
testKnowsAppsStartedMeanwhile();
