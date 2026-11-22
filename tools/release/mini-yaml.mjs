// Small YAML reader for the GitHub workflow files.
//
// The repository has no YAML dependency: the frontend bundle is deliberately
// dependency-free and the tests must run offline. This reader covers the block
// mappings, block sequences, flow sequences, quoted scalars and literal block
// scalars used by .github/workflows/*.yml, and throws on malformed
// indentation instead of silently accepting a broken workflow.

function indentOf(line) {
  let indent = 0;
  while (line[indent] === " ") indent += 1;
  if (line[indent] === "\t") {
    throw new Error("YAML indentation must use spaces, not tabs");
  }
  return indent;
}

function stripComment(text) {
  let quote = null;
  let escaped = false;
  for (let index = 0; index < text.length; index += 1) {
    const character = text[index];
    if (quote === '"') {
      if (escaped) escaped = false;
      else if (character === "\\") escaped = true;
      else if (character === '"') quote = null;
    } else if (quote === "'") {
      if (character === "'" && text[index + 1] === "'") index += 1;
      else if (character === "'") quote = null;
    } else if (character === '"' || character === "'") {
      quote = character;
    } else if (character === "#" && (index === 0 || /\s/.test(text[index - 1]))) {
      return text.slice(0, index).trimEnd();
    }
  }
  return text.trimEnd();
}

function unquote(text) {
  if (text.length < 2) return text;
  if (text.startsWith('"') && text.endsWith('"')) {
    return JSON.parse(text);
  }
  if (text.startsWith("'") && text.endsWith("'")) {
    return text.slice(1, -1).replaceAll("''", "'");
  }
  return text;
}

function splitFlow(text) {
  const parts = [];
  let start = 0;
  let quote = null;
  let depth = 0;
  for (let index = 0; index < text.length; index += 1) {
    const character = text[index];
    if (quote === '"') {
      if (character === "\\") index += 1;
      else if (character === '"') quote = null;
    } else if (quote === "'") {
      if (character === "'" && text[index + 1] === "'") index += 1;
      else if (character === "'") quote = null;
    } else if (character === '"' || character === "'") {
      quote = character;
    } else if (character === "[" || character === "{") {
      depth += 1;
    } else if (character === "]" || character === "}") {
      depth -= 1;
    } else if (character === "," && depth === 0) {
      parts.push(text.slice(start, index).trim());
      start = index + 1;
    }
  }
  const tail = text.slice(start).trim();
  if (tail) parts.push(tail);
  return parts;
}

export function parseScalar(text) {
  const trimmed = text.trim();
  if (trimmed === "") return null;
  if (trimmed.startsWith("[") && trimmed.endsWith("]")) {
    return splitFlow(trimmed.slice(1, -1)).map(parseScalar);
  }
  if (trimmed === "{}") return {};
  if (trimmed === "true") return true;
  if (trimmed === "false") return false;
  if (trimmed === "null" || trimmed === "~") return null;
  if (/^-?\d+$/.test(trimmed)) return Number.parseInt(trimmed, 10);
  if (/^-?\d+\.\d+$/.test(trimmed)) return Number.parseFloat(trimmed);
  return unquote(trimmed);
}

function splitKeyValue(text) {
  let quote = null;
  for (let index = 0; index < text.length; index += 1) {
    const character = text[index];
    if (quote === '"') {
      if (character === "\\") index += 1;
      else if (character === '"') quote = null;
    } else if (quote === "'") {
      if (character === "'" && text[index + 1] === "'") index += 1;
      else if (character === "'") quote = null;
    } else if (character === '"' || character === "'") {
      quote = character;
    } else if (
      character === ":" &&
      (index + 1 === text.length || text[index + 1] === " ")
    ) {
      const key = unquote(text.slice(0, index).trim());
      if (!key) return null;
      return { key, value: text.slice(index + 1).trim() };
    }
  }
  return null;
}

function looksLikeMapping(text) {
  return splitKeyValue(text) !== null;
}

/**
 * @param {string} source
 * @returns {unknown}
 */
export function parseYaml(source) {
  const lines = source
    .replace(/^\uFEFF/, "")
    .replace(/\r\n?/g, "\n")
    .split("\n")
    .map((raw, number) => {
      const text = stripComment(raw).trimStart();
      return {
        raw: raw.replace(/\s+$/, ""),
        text,
        number: number + 1,
        blank: text.trim() === "",
      };
    });

  const state = { index: 0 };

  function peek() {
    while (state.index < lines.length && lines[state.index].blank) {
      state.index += 1;
    }
    return state.index < lines.length ? lines[state.index] : null;
  }

  function parseBlockScalar(parentIndent, indicator) {
    const folded = indicator.startsWith(">");
    const chomp = indicator.includes("-")
      ? "strip"
      : indicator.includes("+")
        ? "keep"
        : "clip";
    const collected = [];
    let blockIndent = null;

    while (state.index < lines.length) {
      const line = lines[state.index];
      if (line.raw.trim() === "") {
        collected.push("");
        state.index += 1;
        continue;
      }
      const indent = indentOf(line.raw);
      if (indent <= parentIndent) break;
      if (blockIndent === null) blockIndent = indent;
      if (indent < blockIndent) {
        throw new Error(`line ${line.number}: bad block scalar indentation`);
      }
      collected.push(line.raw.slice(blockIndent));
      state.index += 1;
    }

    if (chomp !== "keep") {
      while (collected.length > 0 && collected[collected.length - 1] === "") {
        collected.pop();
      }
    }

    let value = folded ? collected.join(" ") : collected.join("\n");
    if (chomp !== "strip") value += "\n";
    return value;
  }

  function parsePairInto(target, text, indent) {
    const pair = splitKeyValue(text);
    if (!pair) {
      throw new Error(`line ${lines[state.index - 1].number}: expected key: value`);
    }
    if (pair.value === "") {
      const next = peek();
      if (next && indentOf(next.raw) > indent) {
        target[pair.key] = parseNode(indentOf(next.raw));
      } else {
        target[pair.key] = null;
      }
    } else if (/^[|>][-+]?$/.test(pair.value)) {
      target[pair.key] = parseBlockScalar(indent, pair.value);
    } else {
      target[pair.key] = parseScalar(pair.value);
    }
  }

  function parseMapping(indent) {
    const mapping = {};
    while (true) {
      const line = peek();
      if (!line) break;
      const lineIndent = indentOf(line.raw);
      if (lineIndent < indent) break;
      if (lineIndent > indent) {
        throw new Error(
          `line ${line.number}: unexpected indentation (indent ${lineIndent}, expected ${indent})`,
        );
      }
      if (line.text.startsWith("- ") || line.text === "-") break;
      if (!looksLikeMapping(line.text)) {
        throw new Error(`line ${line.number}: expected a mapping entry`);
      }
      state.index += 1;
      parsePairInto(mapping, line.text, indent);
    }
    return mapping;
  }

  function parseSequence(indent) {
    const sequence = [];
    while (true) {
      const line = peek();
      if (!line) break;
      const lineIndent = indentOf(line.raw);
      if (lineIndent < indent) break;
      if (lineIndent > indent) {
        throw new Error(`line ${line.number}: unexpected indentation`);
      }
      if (!(line.text.startsWith("- ") || line.text === "-")) break;
      const rest = line.text === "-" ? "" : line.text.slice(2).trim();
      state.index += 1;

      if (rest === "") {
        const next = peek();
        if (next && indentOf(next.raw) > indent) {
          sequence.push(parseNode(indentOf(next.raw)));
        } else {
          sequence.push(null);
        }
      } else if (looksLikeMapping(rest)) {
        const item = {};
        parsePairInto(item, rest, indent);
        const next = peek();
        if (next && indentOf(next.raw) > indent) {
          Object.assign(item, parseMapping(indentOf(next.raw)));
        }
        sequence.push(item);
      } else {
        sequence.push(parseScalar(rest));
        const next = peek();
        if (next && indentOf(next.raw) > indent) {
          throw new Error(`line ${next.number}: unexpected indentation`);
        }
      }
    }
    return sequence;
  }

  function parseNode(indent) {
    const line = peek();
    if (!line) return null;
    if (indentOf(line.raw) !== indent) {
      throw new Error(`line ${line.number}: inconsistent indentation`);
    }
    if (line.text.startsWith("- ") || line.text === "-") {
      return parseSequence(indent);
    }
    return parseMapping(indent);
  }

  while (state.index < lines.length && lines[state.index].blank) state.index += 1;
  if (state.index < lines.length && lines[state.index].text === "---") {
    state.index += 1;
  }
  const value = parseNode(0);
  const trailing = peek();
  if (trailing) {
    throw new Error(`line ${trailing.number}: unexpected content after document`);
  }
  return value;
}
