(function (global) {
  "use strict";

  const CONTROL_SIZES = Object.freeze(["large", "medium", "compact"]);

  function clampValue(value, min, max) {
    return Math.max(min, Math.min(max, value));
  }

  function snapToStep(value, min, max, step) {
    const snapped =
      Number((min + Math.round((value - min) / step) * step).toFixed(6));
    return clampValue(snapped, min, max);
  }

  function createControl(kind, options) {
    if (!options || typeof options.id !== "string" || !options.id ||
        typeof options.label !== "string" || !options.label) {
      throw new TypeError("controls require an id and a label");
    }
    const min = options.min ?? 0;
    const max = options.max ?? 100;
    const step = options.step ?? 1;
    if (!Number.isFinite(min) || !Number.isFinite(max) || max <= min ||
        !Number.isFinite(step) || step <= 0) {
      throw new RangeError(`invalid range for control ${options.id}`);
    }
    const span = max - min;
    const size = CONTROL_SIZES.includes(options.size) ? options.size : "medium";
    const neutral = Number.isFinite(options.neutral) ? options.neutral : null;
    const resetValue =
      Number.isFinite(options.resetValue) ? options.resetValue : null;
    const format = typeof options.format === "function"
      ? options.format
      : (value) => String(value);
    const keyStep = options.keyStep ?? Math.max(step, Math.round(span / 50));
    const fineStep = options.fineStep ?? step;
    const pageStep = Math.max(keyStep, Math.round(span / 10));
    const dragSpanPixels = options.dragSpanPixels ?? 150;
    const fineDragScale = 0.2;
    const toFraction = typeof options.toFraction === "function" &&
      typeof options.fromFraction === "function"
      ? options.toFraction
      : null;
    const fromFraction = toFraction !== null ? options.fromFraction : null;

    let value = snapToStep(options.value ?? min, min, max, step);
    let disabled = Boolean(options.disabled);
    let dragging = false;
    let entryOpen = false;
    let activePointerId = null;
    let dragFine = false;
    let dragStartY = 0;
    let dragStartValue = 0;

    const root = document.createElement("div");
    root.id = options.id;
    root.className = `ctl ctl-${kind} ctl-size-${size}`;
    root.dataset.size = size;

    const surface = document.createElement("div");
    surface.className = "ctl-surface";
    surface.setAttribute("role", "slider");
    surface.setAttribute("aria-label", options.label);
    surface.setAttribute("aria-valuemin", String(min));
    surface.setAttribute("aria-valuemax", String(max));
    if (kind === "fader") {
      surface.setAttribute("aria-orientation", "vertical");
      if (typeof global.matchMedia === "function") {
        const narrowViewport = global.matchMedia("(max-width: 768px)");
        const applyOrientation = () => {
          surface.setAttribute("aria-orientation",
            narrowViewport.matches ? "horizontal" : "vertical");
        };
        applyOrientation();
        if (typeof narrowViewport.addEventListener === "function") {
          narrowViewport.addEventListener("change", applyOrientation);
        } else if (typeof narrowViewport.addListener === "function") {
          narrowViewport.addListener(applyOrientation);
        }
      }
    }

    const dial = document.createElement("div");
    dial.className = kind === "knob" ? "ctl-dial" : "ctl-track";
    let pointer = null;
    let handle = null;
    let fill = null;
    if (kind === "knob") {
      pointer = document.createElement("div");
      pointer.className = "ctl-pointer";
      dial.append(pointer);
    } else {
      fill = document.createElement("div");
      fill.className = "ctl-fill";
      handle = document.createElement("div");
      handle.className = "ctl-handle";
      dial.append(fill, handle);
    }
    if (neutral !== null) {
      root.dataset.neutral = String(neutral);
      if (kind === "knob") {
        const neutralMark = document.createElement("div");
        neutralMark.className = "ctl-neutral-mark";
        neutralMark.style.transform =
          `rotate(${(-135 + ((neutral - min) / span) * 270).toFixed(2)}deg)`;
        dial.append(neutralMark);
      } else {
        root.style.setProperty("--ctl-neutral",
          String(Number((1 - (neutral - min) / span).toFixed(4))));
        const neutralMark = document.createElement("div");
        neutralMark.className = "ctl-neutral-mark";
        dial.append(neutralMark);
      }
    }
    surface.append(dial);

    const valueButton = document.createElement("button");
    valueButton.type = "button";
    valueButton.className = "ctl-value";
    valueButton.setAttribute("aria-label", `${options.label} value`);

    const entry = document.createElement("input");
    entry.type = "number";
    entry.className = "ctl-entry";
    entry.hidden = true;
    entry.setAttribute("aria-label", `${options.label} exact value`);
    entry.min = String(min);
    entry.max = String(max);
    entry.step = String(step);

    const name = document.createElement("div");
    name.className = "ctl-name";
    name.textContent = options.label;
    root.append(surface, name, valueButton, entry);

    function fraction() {
      return (value - min) / span;
    }

    function render() {
      surface.setAttribute("aria-valuenow", String(value));
      surface.setAttribute("aria-valuetext", format(value));
      valueButton.textContent = format(value);
      const position = toFraction
        ? Math.max(0, Math.min(1, toFraction(value)))
        : fraction();
      if (kind === "knob") {
        pointer.style.transform =
          `rotate(${(-135 + position * 270).toFixed(2)}deg)`;
      } else {
        root.style.setProperty("--ctl-pos", String(position));
      }
      root.classList.toggle("is-non-neutral",
        neutral !== null && value !== neutral);
    }

    function applyValue(next, send, force) {
      const snapped = snapToStep(next, min, max, step);
      const changed = snapped !== value;
      value = snapped;
      render();
      if ((changed || force) && send &&
          typeof options.onInput === "function") {
        options.onInput(value);
      }
    }

    function endDrag() {
      if (!dragging) {
        return;
      }
      dragging = false;
      const captured = activePointerId;
      activePointerId = null;
      root.classList.remove("is-dragging");
      if (captured !== null &&
          typeof surface.releasePointerCapture === "function") {
        try {
          surface.releasePointerCapture(captured);
        } catch (error) {
          /* capture already released */
        }
      }
    }

    surface.addEventListener("pointerdown", (event) => {
      if (disabled) {
        return;
      }
      if (event.button !== undefined && event.button !== 0) {
        return;
      }
      event.preventDefault();
      dragging = true;
      dragFine = Boolean(event.shiftKey);
      dragStartY = event.clientY ?? 0;
      dragStartValue = value;
      activePointerId = event.pointerId ?? null;
      root.classList.add("is-dragging");
      if (activePointerId !== null &&
          typeof surface.setPointerCapture === "function") {
        try {
          surface.setPointerCapture(activePointerId);
        } catch (error) {
          /* capture is best effort */
        }
      }
    });

    surface.addEventListener("pointermove", (event) => {
      if (!dragging) {
        return;
      }
      if (activePointerId !== null && event.pointerId !== undefined &&
          event.pointerId !== activePointerId) {
        return;
      }
      dragFine = Boolean(event.shiftKey);
      if (fromFraction !== null) {
        const startFraction = toFraction(dragStartValue);
        const deltaFraction = ((dragStartY - (event.clientY ?? 0)) /
          Math.max(1, dragSpanPixels)) * (dragFine ? fineDragScale : 1);
        const candidate = fromFraction(startFraction + deltaFraction);
        if (Number.isFinite(candidate)) {
          applyValue(candidate, true);
        }
        return;
      }
      const scale = (span / Math.max(1, dragSpanPixels)) *
        (dragFine ? fineDragScale : 1);
      const delta = (dragStartY - (event.clientY ?? 0)) * scale;
      applyValue(dragStartValue + delta, true);
    });

    surface.addEventListener("pointerup", endDrag);
    surface.addEventListener("pointercancel", endDrag);
    surface.addEventListener("lostpointercapture", endDrag);

    surface.addEventListener("keydown", (event) => {
      if (disabled) {
        return;
      }
      const fine = Boolean(event.shiftKey);
      let delta = 0;
      switch (event.key) {
        case "ArrowUp":
        case "ArrowRight":
          delta = fine ? fineStep : keyStep;
          break;
        case "ArrowDown":
        case "ArrowLeft":
          delta = -(fine ? fineStep : keyStep);
          break;
        case "PageUp":
          delta = pageStep;
          break;
        case "PageDown":
          delta = -pageStep;
          break;
        case "Home":
          event.preventDefault();
          applyValue(min, true);
          return;
        case "End":
          event.preventDefault();
          applyValue(max, true);
          return;
        default:
          return;
      }
      event.preventDefault();
      applyValue(value + delta, true);
    });

    root.addEventListener("wheel", (event) => {
      if (disabled) {
        return;
      }
      if (!dragging && document.activeElement !== surface) {
        return;
      }
      event.preventDefault();
      const direction = (event.deltaY ?? 0) < 0 ? 1 : -1;
      applyValue(value + direction * (event.shiftKey ? fineStep : keyStep),
        true);
    }, { passive: false });

    function openEntry() {
      if (disabled || entryOpen) {
        return;
      }
      entryOpen = true;
      root.classList.add("is-entry");
      valueButton.hidden = true;
      entry.hidden = false;
      entry.value = String(value);
      entry.focus();
      if (typeof entry.select === "function") {
        entry.select();
      }
    }

    function closeEntry(commitEntryValue) {
      if (!entryOpen) {
        return;
      }
      entryOpen = false;
      root.classList.remove("is-entry");
      let accepted = false;
      if (commitEntryValue) {
        const raw = entry.value.trim();
        const parsed = raw === "" ? NaN : Number(raw);
        if (Number.isFinite(parsed) && parsed >= min && parsed <= max) {
          const snapped = snapToStep(parsed, min, max, step);
          if (Math.abs(snapped - parsed) < 1e-9) {
            applyValue(snapped, true, true);
            accepted = true;
          }
        }
      }
      entry.hidden = true;
      valueButton.hidden = false;
      render();
    }

    valueButton.addEventListener("click", openEntry);
    entry.addEventListener("keydown", (event) => {
      if (event.key === "Enter") {
        event.preventDefault();
        closeEntry(true);
        valueButton.focus();
      } else if (event.key === "Escape") {
        event.preventDefault();
        closeEntry(false);
        valueButton.focus();
      }
    });
    entry.addEventListener("blur", () => closeEntry(false));

    surface.addEventListener("dblclick", (event) => {
      if (disabled || resetValue === null) {
        return;
      }
      event.preventDefault();
      applyValue(resetValue, true);
    });

    function setDisabled(next) {
      disabled = Boolean(next);
      surface.setAttribute("aria-disabled", disabled ? "true" : "false");
      surface.tabIndex = disabled ? -1 : 0;
      root.classList.toggle("is-disabled", disabled);
      if (disabled) {
        endDrag();
        closeEntry(false);
      }
    }

    function setValueExternal(next) {
      if (dragging || entryOpen || document.activeElement === surface) {
        return;
      }
      value = snapToStep(next, min, max, step);
      render();
    }

    function setValueRebind(next) {
      if (dragging || entryOpen) {
        return;
      }
      value = snapToStep(next, min, max, step);
      render();
    }

    render();
    setDisabled(disabled);
    const control = {
      root,
      surface,
      valueButton,
      entry,
      get value() {
        return value;
      },
      get disabled() {
        return disabled;
      },
      setDisabled,
      setValueExternal,
      setValueRebind,
      focus() {
        surface.focus();
      },
    };
    root.driftControl = control;
    return control;
  }

  global.DriftControls = Object.freeze({
    createKnob(options) {
      return createControl("knob", options);
    },
    createFader(options) {
      return createControl("fader", options);
    },
  });
})(window);
