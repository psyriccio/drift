// Ticket 14 test-only helper: real-browser console smoke. Boots the real
// web/index.html in system Chrome (headless, CDP) against a local HTTP server,
// captures console messages, browser log entries and runtime exceptions, and
// verifies the redesigned shell actually started (six workspaces, populated
// transport bar, Perform visible, macro knobs built). No VM DOM involved.
// Usage: node console-smoke.mjs <url> <outEvidenceJson> <outPng>
import { spawn } from "node:child_process";
import { writeFileSync } from "node:fs";
import { setTimeout as delay } from "node:timers/promises";

const [url, outJson, outPng] = process.argv.slice(2);
const port = 9571 + Math.floor(Math.random() * 200);
const userDataDir = `${process.env.TEMP}\\drift-smoke-profile-${port}`;

const chrome = spawn("C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", [
  "--headless", "--disable-gpu", "--hide-scrollbars",
  `--remote-debugging-port=${port}`,
  `--user-data-dir=${userDataDir}`,
  "about:blank",
], { stdio: "ignore" });

async function waitForEndpoint() {
  for (let attempt = 0; attempt < 50; attempt += 1) {
    try {
      const response = await fetch(`http://127.0.0.1:${port}/json/list`);
      if (response.ok) {
        const targets = await response.json();
        const page = targets.find((target) => target.type === "page");
        if (page) {
          return page.webSocketDebuggerUrl;
        }
      }
    } catch (error) {
      /* chrome not ready yet */
    }
    await delay(100);
  }
  throw new Error("chrome devtools endpoint never appeared");
}

const socket = new WebSocket(await waitForEndpoint());
await new Promise((resolve, reject) => {
  socket.addEventListener("open", resolve);
  socket.addEventListener("error", reject);
});

let messageSequence = 0;
const pending = new Map();
function send(method, params = {}) {
  const id = ++messageSequence;
  socket.send(JSON.stringify({ id, method, params }));
  return new Promise((resolve, reject) => {
    pending.set(id, { resolve, reject });
    setTimeout(() => {
      if (pending.has(id)) {
        pending.delete(id);
        reject(new Error(`timeout waiting for ${method}`));
      }
    }, 20000).unref();
  });
}

const consoleCalls = [];
const logEntries = [];
const exceptions = [];
socket.addEventListener("message", (event) => {
  const message = JSON.parse(event.data);
  if (message.id && pending.has(message.id)) {
    const entry = pending.get(message.id);
    pending.delete(message.id);
    entry.resolve(message.result ?? message.error);
  } else if (message.method === "Runtime.consoleAPICalled") {
    consoleCalls.push({
      type: message.params.type,
      text: (message.params.args ?? []).map((arg) => arg.value ?? arg.description)
        .join(" "),
    });
  } else if (message.method === "Log.entryAdded") {
    logEntries.push({
      level: message.params.entry.level,
      text: message.params.entry.text,
      url: message.params.entry.url ?? "",
    });
  } else if (message.method === "Runtime.exceptionThrown") {
    const detail = message.params.exceptionDetails;
    exceptions.push({
      text: detail.text,
      description: detail.exception?.description ?? "",
    });
  }
});

await send("Page.enable");
await send("Runtime.enable");
await send("Log.enable");
await send("Emulation.setDeviceMetricsOverride", {
  width: 1600, height: 1000, deviceScaleFactor: 1, mobile: false,
});
await send("Page.navigate", { url });

let loaded = false;
for (let attempt = 0; attempt < 200 && !loaded; attempt += 1) {
  const done = await send("Runtime.evaluate", {
    expression: "document.readyState === 'complete'", returnByValue: true,
  });
  if (done?.result?.value === true) {
    loaded = true;
    break;
  }
  await delay(100);
}
if (!loaded) {
  throw new Error("page never reached readyState complete");
}
await delay(1500);

const bootProbe = `(function () {
  try {
    var nav = document.querySelectorAll("#workspace-nav button[data-workspace]");
    var workspaces = [];
    document.querySelectorAll("[id^='workspace-']").forEach(function (node) {
      if (node.tagName === "SECTION") {
        workspaces.push({ id: node.id, hidden: !!node.hidden,
          heading: node.querySelector("h2") ? node.querySelector("h2").textContent : null });
      }
    });
    var visible = [];
    workspaces.forEach(function (workspace) {
      if (!workspace.hidden) { visible.push(workspace.id); }
    });
    var transport = document.getElementById("transport-bar");
    var transportChildren = transport
      ? Array.prototype.map.call(transport.children, function (child) {
          return child.id || child.className || child.tagName;
        }) : [];
    var shell = {
      readyState: document.readyState,
      navButtons: Array.prototype.map.call(nav, function (button) {
        return button.textContent;
      }),
      navCount: nav.length,
      workspaces: workspaces,
      visibleWorkspaces: visible,
      transportChildren: transportChildren,
      macroKnobs: document.querySelectorAll("#macroKnobs .ctl.ctl-knob").length,
      masterFader: !!document.querySelector("#masterVolume") ||
        !!document.querySelector(".ctl.ctl-fader"),
      panic: !!document.getElementById("panic"),
      playButtons: !!document.getElementById("play") && !!document.getElementById("stop"),
      horizontalOverflow: document.documentElement.scrollWidth -
        document.documentElement.clientWidth,
      title: document.title,
    };
    return JSON.stringify(shell);
  } catch (error) {
    return JSON.stringify({ probeError: String(error) });
  }
})()`;
const evaluation = await send("Runtime.evaluate",
  { expression: bootProbe, returnByValue: true });
const shell = JSON.parse(evaluation?.result?.value ?? "{}");

const shot = await send("Page.captureScreenshot", { format: "png" });
if (shot && shot.data && outPng) {
  writeFileSync(outPng, Buffer.from(shot.data, "base64"));
}

const errorConsole = consoleCalls.filter((call) =>
  call.type === "error" || call.type === "assert" || call.type === "warning");
const errorLog = logEntries.filter((entry) =>
  entry.level === "error" || entry.level === "warning");

const verdict = {
  url,
  timestamp: new Date().toISOString(),
  chrome: "system Chrome, headless CDP",
  domEvidence: shell,
  consoleErrorsOrWarnings: errorConsole,
  logErrorsOrWarnings: errorLog,
  exceptions,
  allConsoleCalls: consoleCalls,
  allLogEntries: logEntries,
};

writeFileSync(outJson, JSON.stringify(verdict, null, 2));
console.log(JSON.stringify({
  url,
  navCount: shell.navCount,
  visibleWorkspaces: shell.visibleWorkspaces,
  transportChildren: shell.transportChildren?.length,
  macroKnobs: shell.macroKnobs,
  overflow: shell.horizontalOverflow,
  consoleErrorsOrWarnings: errorConsole.length,
  logErrorsOrWarnings: errorLog.length,
  exceptions: exceptions.length,
}, null, 2));

socket.close();
chrome.kill();
