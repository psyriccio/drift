// Command helpers shared by every workspace. They are the only place that
// turns a control change into a protocol command, and they never throw into
// the UI: failures are logged through the shell.

import {
  client,
} from "./session.js";
import {
  log,
} from "./shell.js";

const parameterTimers = new Map();

export function sendParam(param, value, key, delay = 100) {
  if (!client) {
    return;
  }
  clearTimeout(parameterTimers.get(key));
  parameterTimers.set(key, setTimeout(() => {
    sendAction(() => client.setParam(param, value));
  }, delay));
}

export async function sendAction(action) {
  if (!client) {
    return;
  }
  try {
    await action();
  } catch (error) {
    log(`Command failed: ${error.message}`, "bad");
  }
}
