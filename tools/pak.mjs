// Reads files straight out of Arma Reforger's .pak archives (enfusion-mcp 0.6.1 can't: wrong folder + double offset).
// Usage: node pak.mjs find <regex> | read <path> | dump <outDir> <path>... | grep <text regex> [<path regex>]
import { openSync, readSync, closeSync, readdirSync, writeFileSync, mkdirSync, existsSync } from "node:fs";
import { join, dirname } from "node:path"; import { inflateSync } from "node:zlib"; import { pathToFileURL } from "node:url";

// Uses enfusion-mcp's pak index parser from the npx cache (run `npx -y enfusion-mcp` once if it is missing)
const cache = join(process.env.LOCALAPPDATA, "npm-cache", "_npx");
const vfsJs = readdirSync(cache).map(d => join(cache, d, "node_modules/enfusion-mcp/dist/pak/vfs.js")).find(existsSync);
if (!vfsJs) throw new Error("enfusion-mcp not found in " + cache);
const { PakVirtualFS } = await import(pathToFileURL(vfsJs).href);

// Game data folder: REFORGER_PAKS, or REFORGER_GAME + /addons/data, or the default Steam install
const dir = process.env.REFORGER_PAKS || join(process.env.REFORGER_GAME || "C:/Program Files (x86)/Steam/steamapps/common/Arma Reforger", "addons/data");
const vfs = new PakVirtualFS(readdirSync(dir).filter(f => f.endsWith(".pak")).sort().map(f => join(dir, f)));
const idx = new Map([...vfs.fileIndex].map(([k, v]) => [k.toLowerCase(), v]));
function read(p) {
  const ref = idx.get(p.toLowerCase().replaceAll("\\", "/")); if (!ref) throw new Error("not found " + p);
  // Entry offsets are already absolute in the pak file
  const e = ref.entry, n = e.compressed ? e.compressedLen : e.decompressedLen, b = Buffer.alloc(n);
  const fd = openSync(ref.pakPath, "r"); readSync(fd, b, 0, n, e.offset); closeSync(fd);
  return e.compressed ? inflateSync(b) : b;
}
const [cmd, ...args] = process.argv.slice(2);
if (cmd === "find") { const re = new RegExp(args[0], "i"); for (const p of vfs.allFilePaths()) if (re.test(p)) console.log(p); }
else if (cmd === "read") process.stdout.write(read(args[0]));
else if (cmd === "dump") { for (const p of args.slice(1)) { const o = join(args[0], p); mkdirSync(dirname(o), { recursive: true }); try { writeFileSync(o, read(p)); } catch (e) { console.error(p, e.message); } } }
else if (cmd === "grep") {
  const re = new RegExp(args[0]), pathRe = new RegExp(args[1] || "[.]c$", "i");
  for (const p of vfs.allFilePaths()) {
    if (!pathRe.test(p)) continue;
    let text; try { text = read(p).toString("utf8"); } catch { continue; }
    text.split(/\r?\n/).forEach((l, i) => { if (re.test(l)) console.log(`${p}:${i + 1}: ${l.trim().slice(0, 200)}`); });
  }
}
else console.log("usage: node pak.mjs find <regex> | read <path> | dump <outDir> <path>... | grep <text regex> [<path regex>]");
