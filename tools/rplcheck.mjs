// Finds world objects that can kick clients with "RplCreationError: Number of items mismatch" (REPLICATION SYSTEM_FAILURE).
// Items, characters and vehicles placed in a world become runtime-networked ("Rpl State Override Runtime" in their prefab chain):
// clients build them from the prefab, so a layer that switches off one of their components, or adds a component the prefab
// lacks, makes server and client disagree. Objects whose own RplComponent is switched off are local-only and safe.
// Usage: node rplcheck.mjs <layer file>...   (lists offenders; exit code 1 when any are left in play)
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const pak = join(dirname(fileURLToPath(import.meta.url)), "pak.mjs");
const cache = new Map();
function prefabInfo(path) {
  // { runtime, guids:Set } for a prefab and all its parents
  if (cache.has(path)) return cache.get(path);
  let text = "";
  try { text = execFileSync("node", [pak, "read", path], { encoding: "utf8", stdio: ["ignore", "pipe", "ignore"] }); } catch { }
  const info = { runtime: /"Rpl State Override" Runtime/.test(text), guids: new Set(text.match(/"\{[0-9A-F]{16}\}"/g) || []) };
  const parent = (text.split("\n")[0].match(/"\{[0-9A-F]{16}\}([^"]+)"/) || [])[1];
  if (parent) { const p = prefabInfo(parent); info.runtime ||= p.runtime; p.guids.forEach(g => info.guids.add(g)); }
  cache.set(path, info);
  return info;
}

const strip = s => s.replace(/"[^"\n]*"/g, "");
const HDR = /^(\$grp\s+)?(\w+)(?:\s+(\w+))?\s*:\s*"\{[0-9A-F]{16}\}([^"]+)"\s*\{$/;
let offenders = 0;
for (const file of process.argv.slice(2)) {
  const L = readFileSync(file, "utf8").split(/\r?\n/);
  // names removed at runtime by the mission (SF DeleteEntity) don't reach players after the start
  const deleted = new Set([...readFileSync(file, "utf8").matchAll(/ActionDeleteEntity[\s\S]{0,200}?m_s(?:Entity|Area|LayerBase)Name "([^"]+)"/g)].map(m => m[1]));
  const blockEnd = i => { let d = 0; for (let j = i; ; j++) { const t = strip(L[j]); d += (t.match(/\{/g) || []).length - (t.match(/\}/g) || []).length; if (d === 0) return j; } };
  const found = [];
  const walk = (i, end, path, grpPrefab) => {
    while (i < end) {
      const s = L[i].trim();
      if (!strip(L[i]).trimEnd().endsWith("{")) { i++; continue; }
      const j = blockEnd(i);
      const m = s.match(HDR);
      if (m && m[1]) { walk(i + 1, j, path, m[4]); i = j + 1; continue; }
      let name = null, prefab = null;
      if (m) { name = m[3] || "(unnamed)"; prefab = m[4]; }
      else if (grpPrefab && /^\w+\s*\{$/.test(s)) { name = s.split(/\s/)[0]; prefab = grpPrefab; }
      else if (/^\w+\s*\{$/.test(s) && !/^(components|m_\w+)$/.test(s.split(/\s/)[0])) { name = s.split(/\s/)[0]; }   // plain named group
      if (name) {
        const ind = L[i].length - L[i].trimStart().length + 1;
        const comps = [];   // [class, guid, disabled]
        let children = null;
        for (let k = i + 1; k < j; k++) {
          const b = L[k], bi = b.length - b.trimStart().length;
          if (bi === ind && b.trim() === "components {") {
            const ce = blockEnd(k);
            for (let q = k + 1; q < ce; q++) {
              const c = L[q], ci = c.length - c.trimStart().length;
              const cm = c.trim().match(/^(\w+)\s+("\{[0-9A-F]{16}\}")\s*\{$/);
              if (ci === ind + 1 && cm) {
                const cend = blockEnd(q);
                const disabled = L.slice(q + 1, cend).some(x => x.length - x.trimStart().length === ind + 2 && x.trim() === "Enabled 0");
                comps.push([cm[1], cm[2], disabled]); q = cend;
              }
            }
            k = ce;
          } else if (bi === ind && b.trim() === "{") { children = k; k = blockEnd(k); }
        }
        const here = [...path, name];
        if (prefab) {
          const info = prefabInfo(prefab);
          const rplOff = comps.some(([c, , d]) => c === "RplComponent" && d);
          if (info.runtime && !rplOff) {
            const off = comps.filter(([c, , d]) => d).map(([c]) => c);
            const added = comps.filter(([, g]) => !info.guids.has(g)).map(([c]) => c);
            if (off.length || added.length) {
              const coords = (L.slice(i, j).find(x => /^\s*coords /.test(x)) || "").trim().slice(7);
              const gone = here.some(p => deleted.has(p));
              found.push({ gone, line: i + 1, name: here.join("/"), prefab: prefab.split("/").pop(), off, added, coords });
            }
          }
        }
        if (children !== null) walk(children + 1, blockEnd(children), here, null);
      }
      i = j + 1;
    }
  };
  walk(0, L.length, [], null);
  const live = found.filter(f => !f.gone);
  console.log(`== ${file.split(/[\/]Worlds[\/]/).pop()}: ${live.length} in play, ${found.length - live.length} removed at start`);
  for (const f of found) console.log(`${f.gone ? "  (deleted at start)" : "  IN PLAY"} line ${f.line}  ${f.name}  ${f.prefab}  at ${f.coords}` +
    (f.off.length ? `\n      switched off: ${f.off.join(", ")}` : "") + (f.added.length ? `\n      added (not in prefab): ${f.added.join(", ")}` : ""));
  offenders += live.length;
}
process.exitCode = offenders ? 1 : 0;
