// Human-readable formatting for diagnostics. No DOM.
import {
  DELAY_FLAGS,
  DELAY_MODE,
  DIRECTION_NAMES,
  DIVISION_NAMES,
  FLAGS,
  HARMONIC_FLAGS,
  MASTER_FLAGS,
  PERCUSSION_FLAGS,
  REVERB_FLAGS,
  TEXTURE_FLAGS,
} from "./parameters.js";
import { SAMPLE_RATE } from "./state.js";

export function divisionName(division) {
  return DIVISION_NAMES[division] || DIVISION_NAMES[5];
}

export function directionName(direction) {
  return DIRECTION_NAMES[direction] || DIRECTION_NAMES[0];
}

export function formatDuration(seconds) {
  const value = Math.max(0, Number(seconds) || 0);
  const hours = Math.floor(value / 3600);
  const minutes = Math.floor((value % 3600) / 60);
  const rest = value % 60;
  if (hours > 0) {
    return `${hours}h ${String(minutes).padStart(2, "0")}m ${rest.toFixed(1).padStart(4, "0")}s`;
  }
  return `${minutes}m ${rest.toFixed(1).padStart(4, "0")}s`;
}

export function formatBytes(value) {
  const bytes = Math.max(0, Number(value) || 0);
  if (bytes >= 1024 * 1024) {
    return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
  }
  if (bytes >= 1024) {
    return `${(bytes / 1024).toFixed(1)} kB`;
  }
  return `${Math.round(bytes)} B`;
}

export function levelPercent(q15) {
  return Math.round((Math.max(0, Math.min(32767, Number(q15) || 0)) * 100) / 32767);
}

export const NOTE_NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];

export function noteName(note) {
  const n = Number(note);
  if (!Number.isFinite(n) || n < 0 || n > 127) {
    return "—";
  }
  return `${NOTE_NAMES[n % 12]}${Math.floor(n / 12) - 1}`;
}

export function waveName(wave) {
  if (wave === 1) return "Triangle";
  if (wave === 2) return "Saw";
  if (wave === 3) return "Square/PWM";
  return "Sine";
}

export function ratioName(ratio) {
  const names = [
    "Semitones",
    "1:1",
    "2:1",
    "3:2",
    "4:3",
    "5:4",
    "6:5",
    "7:4",
    "9:8",
  ];
  return names[ratio] || "Semitones";
}

export function scaleName(scale) {
  const names = [
    "Minor pentatonic",
    "Dorian",
    "Phrygian",
    "Major",
    "Minor",
    "Whole tone",
    "User",
  ];
  return names[scale] || "Minor pentatonic";
}

export function diagnosticGroups(state) {
  if (!state) {
    return [];
  }
  const cpu = (state.cpuPermille / 10).toFixed(1);
  const clock = formatDuration(state.clock / SAMPLE_RATE);
  return [
    {
      title: "Harmonic",
      rows: [
        { label: "Note", value: state.harmonicNote > 127 ? "—" : `${noteName(state.harmonicNote)} (${state.harmonicNote})` },
        { label: "Velocity", value: String(state.harmonicVelocity) },
        { label: "Gate", value: state.harmonicFlags & HARMONIC_FLAGS.GATE ? "On" : "Off" },
        { label: "Active", value: state.harmonicFlags & HARMONIC_FLAGS.ACTIVE ? "Yes" : "No" },
        { label: "Level", value: `${levelPercent(state.harmonicLevel)}%` },
        { label: "Pan", value: `${Math.round((state.harmonicPan / 32768) * 100)}%` },
        { label: "Attack / release", value: `${state.attackMs} / ${state.releaseMs} ms` },
        { label: "Osc A", value: `${waveName(state.osc1Wave)} ${levelPercent(state.osc1Level)}%` },
        { label: "Osc B", value: `${waveName(state.osc2Wave)} ${levelPercent(state.osc2Level)}%, ${ratioName(state.osc2Ratio)} ${state.osc2Coarse >= 0 ? "+" : ""}${state.osc2Coarse} st ${state.osc2FineCents >= 0 ? "+" : ""}${state.osc2FineCents} ct` },
        { label: "Dissonance", value: `${state.harmonicDissonanceCents} ct` },
        { label: "Field", value: `${NOTE_NAMES[state.harmonicRoot]} ${scaleName(state.harmonicScale)}${state.harmonicQuantize ? ", quantized" : ", chromatic"}` },
        { label: "Register", value: `${noteName(state.harmonicRangeLow)}..${noteName(state.harmonicRangeHigh)}` },
        { label: "Pitch bend", value: String(state.pitchBend) },
      ],
    },
    {
      title: "Transport",
      rows: [
        { label: "State", value: state.flags & FLAGS.PLAYING ? "Playing" : "Stopped" },
        { label: "Tempo", value: `${state.bpm} BPM` },
        { label: "Beat", value: String(state.beat) },
        { label: "Clicks", value: String(state.clicks) },
        { label: "Metronome level", value: `${levelPercent(state.level)}%` },
        { label: "Diagnostic tone", value: state.flags & FLAGS.TONE ? "On" : "Off" },
      ],
    },
    {
      title: "Sequencer",
      rows: [
        { label: "Lane", value: state.laneEnabled ? "Enabled" : "Disabled" },
        { label: "Pattern", value: `${state.laneStep + 1}/${state.laneLength}` },
        { label: "Division", value: divisionName(state.laneDivision) },
        { label: "Direction", value: directionName(state.laneDirection) },
        { label: "Chord", value: String(state.laneNotes) + (state.laneNotes === 1 ? " note" : " notes") },
      ],
    },
    {
      title: "Texture",
      rows: [
        { label: "Level", value: `${levelPercent(state.textureLevel)}%` },
        { label: "Width", value: `${Math.round((state.textureWidth / 32767) * 200)}%` },
        { label: "FX send", value: `${levelPercent(state.textureFxSend)}%` },
        { label: "Colour", value: ["White", "Pink", "Brown"][state.textureColor] || "White" },
        { label: "Filter", value: `${["LP", "BP", "HP"][state.textureFilterMode] || "LP"} ${state.textureFilterRouting ? "parallel" : "serial"}` },
        { label: "Cutoff / resonance", value: `${state.textureCutoffHz} Hz / ${Math.round((state.textureResonance / 32767) * 100)}%` },
        { label: "Decorrelation", value: `${Math.round((state.textureDecorrelation / 32767) * 100)}%` },
        { label: "Dust", value: `${Math.round((state.textureDustDensity / 32767) * 100)}% / ${Math.round((state.textureDustLevel / 32767) * 100)}%` },
        { label: "Slow AM", value: `${Math.round((state.textureAmDepth / 32767) * 100)}% / ${(state.textureAmRateMillihz / 1000).toFixed(3)} Hz` },
        { label: "Gate / burst", value: `${state.textureFlags & TEXTURE_FLAGS.GATE ? "Gate" : "Off"}${state.textureFlags & TEXTURE_FLAGS.BURST ? " + burst" : ""}` },
        { label: "Texture lane 1", value: `${state.textureLaneEnabled[0] ? "on" : "off"}, ${state.textureLaneStep[0] + 1}/${state.textureLaneLength[0]}` },
        { label: "Texture lane 2", value: `${state.textureLaneEnabled[1] ? "on" : "off"}, ${state.textureLaneStep[1] + 1}/${state.textureLaneLength[1]}` },
      ],
    },
    {
      title: "Percussion",
      rows: [
        ...["Pulse", "Noise", "Metal", "Modal"].map((name, voice) => ({
          label: `Voice ${voice + 1} ${name}`,
          value: `${state.percussionTune[voice]} Hz, ${state.percussionDecay[voice]} ms, choke ${state.percussionChokeGroup[voice]}, ${state.percussionFlags[voice] & PERCUSSION_FLAGS.ACTIVE ? "active" : "idle"}`,
        })),
        { label: "Note map", value: state.percussionNote.join(" / ") },
        ...[0, 1, 2, 3].map((lane) => ({
          label: `Percussion lane ${lane + 1}`,
          value: `${state.percussionLaneEnabled[lane] ? "on" : "off"}, ${state.percussionLaneStep[lane] + 1}/${state.percussionLaneLength[lane]}`,
        })),
      ],
    },
    {
      title: "Delay",
      rows: [
        { label: "Mode", value: state.delayMode === DELAY_MODE.MULTITAP ? "Multi-tap" : "Ping-pong" },
        { label: "Time", value: `${state.delayTimeMs} ms / ${state.delaySamples} samples` },
        { label: "Taps", value: String(state.delayTaps) },
        { label: "Sends", value: `H ${levelPercent(state.delayHarmonicSend)}% / T ${levelPercent(state.delayTextureSend)}% / P ${levelPercent(state.delayPercussionSend)}%` },
        { label: "Feedback / damping", value: `${Math.round((state.delayFeedback / 30000) * 100)}% / ${Math.round((state.delayDamping / 32767) * 100)}%` },
        { label: "Wet mix", value: `${levelPercent(state.delayWet)}%` },
        { label: "Modulation", value: `${state.delayModDepthMs} ms / ${(state.delayModRateMillihz / 1000).toFixed(3)} Hz` },
        { label: "Activity", value: state.delayFlags & DELAY_FLAGS.ACTIVE ? "Active" : "Idle" },
      ],
    },
    {
      title: "Reverb",
      rows: [
        { label: "Size", value: `${state.reverbSize}%` },
        { label: "Feedback", value: `${Math.round((state.reverbFeedback / 31000) * 100)}%` },
        { label: "Damping", value: `${Math.round((state.reverbDamping / 32767) * 100)}%` },
        { label: "Sends", value: `H ${levelPercent(state.reverbHarmonicSend)}% / T ${levelPercent(state.reverbTextureSend)}% / P ${levelPercent(state.reverbPercussionSend)}%` },
        { label: "Wet", value: `${levelPercent(state.reverbWet)}%` },
        { label: "Modulation", value: `${state.reverbModDepthMs} ms / ${(state.reverbModRateMillihz / 1000).toFixed(3)} Hz` },
        { label: "Lines", value: `${state.reverbLineSamples} samples` },
        { label: "Activity", value: state.reverbFlags & REVERB_FLAGS.ACTIVE ? "Active" : "Idle" },
      ],
    },
    {
      title: "Master",
      rows: [
        { label: "Volume", value: `${levelPercent(state.masterVolume)}%` },
        { label: "Peak", value: String(state.masterPeak) },
        { label: "Saturated samples", value: String(state.masterSaturated) },
        { label: "Activity", value: state.masterFlags & MASTER_FLAGS.ACTIVE ? "Active" : "Idle" },
      ],
    },
    {
      title: "Audio clock",
      rows: [
        { label: "Running for", value: clock },
        { label: "Frames", value: String(state.clock) },
        { label: "Blocks", value: String(state.blocks) },
        { label: "DMA buffers", value: String(state.dmaSent) },
        { label: "Render average", value: `${state.renderAvg} us` },
        { label: "Render maximum", value: `${state.renderMax} us` },
        { label: "CPU", value: `${cpu}%` },
      ],
    },
    {
      title: "Memory and tasks",
      rows: [
        { label: "Heap free", value: formatBytes(state.heapFree) },
        { label: "Heap minimum", value: formatBytes(state.heapMin) },
        { label: "Largest block", value: formatBytes(state.heapLargest) },
        { label: "Stack audio", value: formatBytes(state.stackAudio) },
        { label: "Stack serial", value: formatBytes(state.stackSerial) },
        { label: "Stack diagnostics", value: formatBytes(state.stackDiag) },
        { label: "Stack link", value: formatBytes(state.stackLink) },
      ],
    },
    {
      title: "Fault counters",
      rows: [
        { label: "Underruns", value: String(state.underruns), bad: state.underruns > 0 },
        { label: "Queue overflows", value: String(state.queueOverflows), bad: state.queueOverflows > 0 },
        { label: "Deadline misses", value: String(state.deadline), bad: state.deadline > 0 },
        { label: "Events dropped", value: String(state.dropped), bad: state.dropped > 0 },
        { label: "Events coalesced", value: String(state.coalesced) },
        { label: "Control drops", value: String(state.controlDropped), bad: state.controlDropped > 0 },
        { label: "Control coalesced", value: String(state.controlCoalesced) },
        { label: "Control overflows", value: String(state.controlOverflows), bad: state.controlOverflows > 0 },
        { label: "Pending events", value: String(state.pending) },
      ],
    },
  ];
}
