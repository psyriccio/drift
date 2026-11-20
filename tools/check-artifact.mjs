// Self-containment check for the built DRIFT surface artifact.
//
// The shipped document must be one file: no external stylesheets, scripts,
// fonts, images, CSS imports or absolute URLs. `tools/build-web.mjs` applies
// these same rules before writing web/dist/index.html, and CI runs this script
// after the build, so local and gate commands report the same regression.
//
// Usage: node tools/check-artifact.mjs [path-to-index.html]
import { readFile } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..");
const defaultArtifactPath = path.join(root, "web", "dist", "index.html");

// Attributes that make a tag load another file. A same-document fragment
// (`#id`) or an inline `data:` payload stays self-contained; anything else,
// including a relative path, is an external reference.
const resourceAttributes = {
  script: ["src"],
  link: ["href"],
  img: ["src"],
  iframe: ["src"],
  frame: ["src"],
  audio: ["src"],
  video: ["src", "poster"],
  source: ["src"],
  track: ["src"],
  embed: ["src"],
  object: ["data"],
  input: ["src"],
  image: ["href", "xlink:href"],
  use: ["href", "xlink:href"],
  base: ["href"],
  form: ["action"],
  body: ["background"],
  table: ["background"],
  td: ["background"],
};

const urlAttributes = new Set([
  "src",
  "href",
  "xlink:href",
  "poster",
  "action",
  "data",
  "background",
]);

const inlineReference = /^(?:data:|#)/i;
const absoluteReference = /^(?:[a-z][a-z0-9+.-]*:|\/\/)/i;

function lineOf(text, index) {
  let line = 1;
  for (let i = 0; i < index && i < text.length; i += 1) {
    if (text[i] === "\n") line += 1;
  }
  return line;
}

function describe(reference) {
  const collapsed = reference.replace(/\s+/g, " ").trim();
  return collapsed.length > 160 ? `${collapsed.slice(0, 157)}...` : collapsed;
}

function resourceRule(tag, attribute) {
  if (tag === "script") return "external script";
  if (tag === "link") return "external stylesheet or linked resource";
  if (tag === "img" || tag === "image") return "external image";
  if (tag === "base") return "external base URL";
  if (tag === "form") return "external form action";
  return `external ${tag} ${attribute}`;
}

function scanCss(css, offset, html, add) {
  for (const match of css.matchAll(/@import\b[^;]*;?/gi)) {
    add("CSS import", match[0], offset + match.index);
  }

  for (const match of css.matchAll(
    /url\(\s*(?:"([^"]*)"|'([^']*)'|([^)]*?))\s*\)/gi,
  )) {
    const target = (match[1] ?? match[2] ?? match[3] ?? "").trim();
    if (!target || inlineReference.test(target)) continue;
    add("external CSS url() reference", match[0], offset + match.index);
  }

  for (const match of css.matchAll(/@font-face\b[^}]*}/gi)) {
    const block = match[0];
    if (/\bsrc\s*:/i.test(block) && !/url\(\s*['"]?data:/i.test(block)) {
      add("external font face", block, offset + match.index);
    }
  }
}

/**
 * Return every reference that would make the artifact depend on another file
 * or URL. An empty array means the document is self-contained.
 *
 * @param {string} html
 * @returns {Array<{ rule: string, reference: string, line: number }>}
 */
export function findExternalReferences(html) {
  const issues = [];
  const seen = new Set();
  const add = (rule, reference, index) => {
    const line = lineOf(html, index);
    const key = `${line}:${rule}:${reference}`;
    if (seen.has(key)) return;
    seen.add(key);
    issues.push({ rule, reference: describe(reference), line });
  };

  // Script bodies may contain string literals that look like markup. They are
  // runtime data, not document references, so blank them without changing any
  // offset or line number.
  const markup = html.replace(
    /(<script\b[^>]*>)([\s\S]*?)(<\/script>)/gi,
    (_match, open, body, close) =>
      open + body.replace(/[^\n]/g, " ") + close,
  );

  for (const tag of markup.matchAll(/<([a-z][a-z0-9:-]*)\b([^>]*)>/gi)) {
    const tagName = tag[1].toLowerCase();
    const attributes = tag[2];
    const tagIndex = tag.index ?? 0;

    for (const attribute of attributes.matchAll(
      /\b([a-z][a-z0-9_:.-]*)\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s"'=<>`]+))/gi,
    )) {
      const name = attribute[1].toLowerCase();
      const value = attribute[2] ?? attribute[3] ?? attribute[4] ?? "";
      if (!value) continue;
      const index = tagIndex + (attribute.index ?? 0);

      const expected = resourceAttributes[tagName];
      if (expected && expected.includes(name)) {
        if (inlineReference.test(value)) continue;
        add(resourceRule(tagName, name), `${name}="${value}"`, index);
        continue;
      }

      if (
        urlAttributes.has(name) &&
        !inlineReference.test(value) &&
        absoluteReference.test(value)
      ) {
        add("absolute URL reference", `${name}="${value}"`, index);
      }
    }
  }

  for (const style of html.matchAll(/<style\b[^>]*>([\s\S]*?)<\/style>/gi)) {
    const css = style[1];
    const offset = (style.index ?? 0) + style[0].indexOf(css);
    scanCss(css, offset, html, add);
  }

  for (const style of markup.matchAll(
    /\bstyle\s*=\s*(?:"([^"]*)"|'([^']*)')/gi,
  )) {
    const css = style[1] ?? style[2] ?? "";
    scanCss(css, style.index ?? 0, html, add);
  }

  return issues;
}

/** Build a human-readable failure report, one offending reference per line. */
export function formatIssues(artifactPath, issues) {
  const lines = [...issues]
    .sort((left, right) => left.line - right.line)
    .map(
      (issue) => `  line ${issue.line}: ${issue.rule}: ${issue.reference}`,
    );
  return [
    `artifact check failed: ${artifactPath} is not self-contained`,
    ...lines,
    "The shipped document must not reference any external file or URL.",
  ].join("\n");
}

const invokedDirectly =
  process.argv[1] !== undefined &&
  path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);

if (invokedDirectly) {
  const artifactPath = process.argv[2]
    ? path.resolve(process.argv[2])
    : defaultArtifactPath;
  let html;
  try {
    html = await readFile(artifactPath, "utf8");
  } catch (error) {
    console.error(
      `artifact check failed: cannot read ${artifactPath} (${error.code ?? error.message})`,
    );
    console.error("Run `npm run build` first.");
    process.exit(1);
  }

  const issues = findExternalReferences(html);
  if (issues.length > 0) {
    console.error(formatIssues(artifactPath, issues));
    process.exit(1);
  }

  console.log(
    `artifact check passed: ${path.relative(root, artifactPath)} is self-contained ` +
      `(${(html.length / 1024).toFixed(0)} KiB)`,
  );
}
