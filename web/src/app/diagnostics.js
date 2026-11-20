// Diagnostics workspace: summary rows, the advanced diagnostic groups and
// the maintenance controls.

import * as Core from "../core/index.js";
import {
  client, ui,
} from "./session.js";
import {
  DIAG_CUES,
} from "./helpers.js";
import {
  registerControlPart,
} from "./shell.js";
import {
  sendAction,
} from "./commands.js";

function diagCue(kind) {
  const cue = document.createElement("span");
  cue.className = "diag-cue";
  cue.setAttribute("aria-hidden", "true");
  cue.textContent = DIAG_CUES[kind] ?? "";
  return cue;
}

function summaryRow(key, label, value, kind) {
  const row = document.createElement("div");
  row.className = "diag-row";
  row.dataset.key = key;
  if (kind) {
    row.dataset.state = kind;
  }
  const name = document.createElement("span");
  name.textContent = label;
  const val = document.createElement("span");
  val.textContent = value;
  if (kind) {
    row.append(name, diagCue(kind), val);
  } else {
    row.append(name, val);
  }
  return row;
}

export function renderDiagnosticsSummary(state) {
  const faults = (state.underruns ?? 0) + (state.queueOverflows ?? 0) +
    (state.deadline ?? 0) + (state.dropped ?? 0) +
    (state.controlDropped ?? 0) + (state.controlOverflows ?? 0);
  const saturated = state.masterSaturated ?? 0;
  const playing = Boolean(state.flags & Core.FLAGS.PLAYING);
  const health = faults > 0
    ? ["Faults detected", "fault"]
    : saturated > 0
      ? ["Output clipping", "warn"]
      : ["Healthy", "ok"];
  const cpu = ((state.cpuPermille ?? 0) / 10).toFixed(1);
  const audio = `${playing ? "Playing" : "Stopped"} · peak ${state.masterPeak ?? 0}` +
    (saturated > 0 ? ` · ${saturated} saturated` : "");
  while (ui.diagSummary.firstChild) {
    ui.diagSummary.firstChild.remove();
  }
  ui.diagSummary.append(
    summaryRow("health", "Health", health[0], health[1]),
    summaryRow("timing", "CPU / render timing",
      `${cpu}% · avg ${state.renderAvg ?? 0} us · max ${state.renderMax ?? 0} us`),
    summaryRow("faults", "Fault counters",
      faults > 0 ? `${faults} faults` : "0",
      faults > 0 ? "fault" : "ok"),
    summaryRow("audio", "Audio", audio, saturated > 0 ? "warn" : "ok"),
    summaryRow("memory", "Memory",
      `Heap ${Core.formatBytes(state.heapFree ?? 0)} free · largest ${Core.formatBytes(state.heapLargest ?? 0)}`),
  );
}

export function renderDiagnosticsState(state) {
  renderDiagnosticsSummary(state);

  while (ui.diag.firstChild) {
    ui.diag.firstChild.remove();
  }
  for (const group of Core.diagnosticGroups(state)) {
    const section = document.createElement("section");
    section.className = "diag-group";
    const heading = document.createElement("h3");
    heading.textContent = group.title;
    section.append(heading);
    for (const row of group.rows) {
      const line = document.createElement("div");
      const rowState = row.bad ? "fault" : row.warn ? "warn" : null;
      line.className = `diag-row${row.bad ? " bad" : ""}${row.warn ? " warn" : ""}`;
      if (rowState) {
        line.dataset.state = rowState;
      }
      const label = document.createElement("span");
      label.textContent = row.label;
      const value = document.createElement("span");
      value.textContent = row.value;
      if (rowState) {
        line.append(label, diagCue(rowState), value);
      } else {
        line.append(label, value);
      }
      section.append(line);
    }
    ui.diag.append(section);
  }

}

ui.requestState.addEventListener("click", () => sendAction(() => client.requestState()));
ui.tone.addEventListener("change", () => sendAction(() => client.setTone(ui.tone.checked)));

export function initDiagnostics() {
  registerControlPart((enabled) => {
    ui.tone.disabled = !enabled;
    ui.requestState.disabled = !enabled;
  });
}
