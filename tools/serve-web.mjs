// Serves the built artifact for browser development. Web Bluetooth and Web
// Serial need a secure context, so localhost must be used rather than opening
// web/dist/index.html from the file system.
import { createServer } from "node:http";
import { readFile } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const distDir = path.resolve(here, "..", "web", "dist");
const port = Number(process.env.PORT ?? 8080);

const server = createServer(async (request, response) => {
  try {
    const urlPath = new URL(request.url ?? "/", "http://localhost").pathname;
    const file = path.join(distDir, urlPath === "/" ? "index.html" : urlPath);
    if (!file.startsWith(distDir)) throw new Error("outside dist");
    const body = await readFile(file);
    const type = file.endsWith(".html")
      ? "text/html; charset=utf-8"
      : "application/octet-stream";
    response.writeHead(200, { "content-type": type, "cache-control": "no-store" });
    response.end(body);
  } catch {
    response.writeHead(404, { "content-type": "text/plain; charset=utf-8" });
    response.end("Not found. Run npm run build first.\n");
  }
});

server.listen(port, "127.0.0.1", () => {
  console.log(`DRIFT surface: http://localhost:${port}/`);
});
