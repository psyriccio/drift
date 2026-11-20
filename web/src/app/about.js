// About view: the application version matrix, licence identity and the
// warranty/hearing-safety statement.
//
// The view is a modal dialog in the shared shell, so it is reachable in every
// workspace and on every platform without adding a seventh workspace. While
// hidden it carries `hidden` and `inert`, so it is not in the tab order.
import * as Core from "../core/index.js";
import { APP_VERSION } from "./version.js";
import {
  LICENSE_TEXT, NOTICE_TEXT, THIRD_PARTY_NOTICES_TEXT,
} from "./legal.js";
import { helloInfo, ui } from "./session.js";

const FOCUSABLE = [
  "button:not([disabled])",
  "[href]",
  "input:not([disabled])",
  "select:not([disabled])",
  "textarea:not([disabled])",
  "[tabindex]:not([tabindex='-1'])",
].join(", ");

function firmwareText(hello) {
  if (!hello) {
    return "not connected";
  }
  return `${hello.major}.${hello.minor}.${hello.patch}`;
}

function rangeText(hello) {
  if (!hello) {
    return "not connected";
  }
  return `${hello.protocolMin}\u2013${hello.protocolMax}`;
}

function setText(element, text) {
  if (element && element.textContent !== text) {
    element.textContent = text;
  }
}

/**
 * Refresh every version row from the compiled constant and the latest hello
 * reply. Safe to call whether or not the dialog is open.
 */
export function renderAbout() {
  ui.aboutAppVersion.textContent = APP_VERSION;
  ui.aboutFirmwareVersion.textContent = firmwareText(helloInfo);
  ui.aboutProtocolRange.textContent = rangeText(helloInfo);
  ui.aboutAppProtocol.textContent = String(Core.VERSION);
  ui.aboutSceneSchema.textContent =
    `${Core.SCENE_SCHEMA_MAJOR}.${Core.SCENE_SCHEMA_MINOR}`;
  setText(ui.aboutLicenseText, LICENSE_TEXT);
  setText(
    ui.aboutNoticeText,
    [NOTICE_TEXT.trimEnd(), THIRD_PARTY_NOTICES_TEXT.trimEnd()]
      .filter(Boolean)
      .join("\n\n"),
  );
}

export function initAbout() {
  const trigger = ui.aboutOpen;
  const dialog = ui.aboutDialog;
  const panel = ui.aboutPanel;
  const closeButton = ui.aboutClose;
  const doc = globalThis.document;
  let returnFocus = null;
  let open = false;

  function openDialog() {
    if (open) {
      return;
    }
    open = true;
    const active = doc.activeElement;
    returnFocus = active && active !== doc.body ? active : trigger;
    renderAbout();
    dialog.hidden = false;
    panel.removeAttribute("inert");
    trigger.setAttribute("aria-expanded", "true");
    if (typeof closeButton.focus === "function") {
      closeButton.focus();
    }
  }

  function closeDialog() {
    if (!open) {
      return;
    }
    open = false;
    dialog.hidden = true;
    panel.setAttribute("inert", "");
    trigger.setAttribute("aria-expanded", "false");
    const target = returnFocus && returnFocus.isConnected
      ? returnFocus
      : trigger;
    if (target && typeof target.focus === "function") {
      target.focus();
    }
    returnFocus = null;
  }

  function onKeydown(event) {
    if (!open) {
      return;
    }
    if (event.key === "Escape") {
      event.preventDefault();
      closeDialog();
      return;
    }
    if (event.key !== "Tab") {
      return;
    }
    const items = [...panel.querySelectorAll(FOCUSABLE)]
      .filter((element) => !element.hidden && !element.closest("[hidden]"));
    if (items.length === 0) {
      return;
    }
    const first = items[0];
    const last = items[items.length - 1];
    const active = doc.activeElement;
    const inside = panel.contains(active);
    if (event.shiftKey && (!inside || active === first)) {
      event.preventDefault();
      last.focus();
    } else if (!event.shiftKey && (!inside || active === last)) {
      event.preventDefault();
      first.focus();
    }
  }

  trigger.addEventListener("click", openDialog);
  closeButton.addEventListener("click", closeDialog);
  panel.addEventListener("keydown", onKeydown);
  dialog.addEventListener("click", (event) => {
    if (event.target === dialog) {
      closeDialog();
    }
  });
  panel.setAttribute("inert", "");
  trigger.setAttribute("aria-expanded", "false");
  renderAbout();
  return {
    open: openDialog,
    close: closeDialog,
  };
}
