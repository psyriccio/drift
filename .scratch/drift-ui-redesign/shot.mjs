// Test-only screenshot helper: drives system Chrome headless over CDP with an
// exact CSS viewport (works below Chrome's ~500px minimum window width).
// Usage: node shot.mjs <width> <height> <url> <out.png> ["workspace=fx,lane=3"]
import { spawn } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import { setTimeout as delay } from "node:timers/promises";

const [widthRaw, heightRaw, url, outPng, selectArg] = process.argv.slice(2);
const outDir = outPng.replace(/[^\\/]+$/, "");
if (outDir) {
  mkdirSync(outDir, { recursive: true });
}
const width = Number(widthRaw);
const height = Number(heightRaw);
const port = 9371 + Math.floor(Math.random() * 200);
const userDataDir = `${process.env.TEMP}\\drift-shot-profile-${port}`;
mkdirSync(userDataDir, { recursive: true });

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

const wsUrl = await waitForEndpoint();
const socket = new WebSocket(wsUrl);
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
    }, 15000).unref();
  });
}

const events = [];
socket.addEventListener("message", (event) => {
  const message = JSON.parse(event.data);
  if (message.id && pending.has(message.id)) {
    const entry = pending.get(message.id);
    pending.delete(message.id);
    entry.resolve(message.result ?? message.error);
  } else if (message.method) {
    events.push(message);
  }
});

await send("Page.enable");
await send("Runtime.enable");
await send("Emulation.setDeviceMetricsOverride", {
  width, height, deviceScaleFactor: 1, mobile: false,
});
await send("Page.navigate", { url });
let loaded = false;
for (let attempt = 0; attempt < 100 && !loaded; attempt += 1) {
  if (events.some((event) => event.method === "Page.loadEventFired")) {
    loaded = true;
  }
  if (!loaded) {
    await delay(50);
  }
}
await delay(300);

if (selectArg) {
  const select = Object.fromEntries(selectArg.split(",").map((part) =>
    part.split("=")));
  const expression = `(function () {
    try {
      var nav = document.querySelector("#workspace-nav");
      if (nav && ${JSON.stringify(select.workspace)}) {
        var button = nav.querySelector('[data-workspace="' +
          ${JSON.stringify(select.workspace)} + '"]');
        if (button) { button.click(); }
      }
      if (${JSON.stringify(select.lane)}) {
        var lane = document.querySelector('#laneSelector button[data-lane="' +
          ${JSON.stringify(select.lane)} + '"]');
        if (lane) { lane.disabled = false; lane.click(); }
      }
      var overflow = document.documentElement.scrollWidth -
        document.documentElement.clientWidth;
      var bar = document.getElementById("transport-bar");
      var barHeight = bar ? Math.round(bar.getBoundingClientRect().height) : 0;
      var cut = [];
      document.querySelectorAll("body *").forEach(function (element) {
        var rect = element.getBoundingClientRect();
        if (rect.right > ${width} + 1 && rect.width > 0 && !element.closest("#overflow-debug")) {
          cut.push((element.id || element.className || element.tagName) +
            "@" + Math.round(rect.right));
        }
      });
      return JSON.stringify({ overflow: overflow, barHeight: barHeight,
        cut: cut.slice(0, 6) });
    } catch (error) {
      return JSON.stringify({ error: String(error) });
    }
  })()`;
  const evaluation = await send("Runtime.evaluate",
    { expression, returnByValue: true });
  console.log(`${outPng}: ${evaluation?.result?.value ?? evaluation}`);
  await delay(250);
}

const shot = await send("Page.captureScreenshot", { format: "png" });
if (shot && shot.data) {
  writeFileSync(outPng, Buffer.from(shot.data, "base64"));
  console.log(`wrote ${outPng}`);
} else {
  console.error(`capture failed: ${JSON.stringify(shot)}`);
  process.exitCode = 1;
}
socket.close();
chrome.kill();
