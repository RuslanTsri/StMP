// parse_capture.ts
// Node built-ins only. Parses a text capture/log and summarizes packet counts.
// Author: Цимбалюк Р. І.
import * as fs from "fs";

interface Stats {
  total: number;
  byProto: Record<string, number>;
  srcIp: Record<string, number>;
  dstIp: Record<string, number>;
}

function main(): void {
  const file = process.argv[2];
  if (!file) {
    console.error("Usage: npx ts-node tools/parse_capture.ts <capture.txt>");
    process.exit(1);
  }
  const text = fs.readFileSync(file, "utf8");
  const lines = text.split(/\r?\n/);
  const stats: Stats = { total: 0, byProto: {}, srcIp: {}, dstIp: {} };

  for (const line of lines) {
    const m = line.match(/\[IP\]\s*SRC[=:]\s*(\S+)\s+DST[=:]\s*(\S+)/);
    if (!m) continue;
    stats.total++;
    const protoMatch = line.match(/PROTO:\s*(\w+)/);
    const proto = protoMatch ? protoMatch[1] : "UNKNOWN";
    stats.byProto[proto] = (stats.byProto[proto] || 0) + 1;
    const src = m[1];
    const dst = m[2];
    stats.srcIp[src] = (stats.srcIp[src] || 0) + 1;
    stats.dstIp[dst] = (stats.dstIp[dst] || 0) + 1;
  }

  console.log("Total IP packets:", stats.total);
  console.log("By protocol:");
  for (const k of Object.keys(stats.byProto)) console.log("  ", k, stats.byProto[k]);
  console.log("Top source IPs:");
  Object.entries(stats.srcIp).sort((a, b) => b[1] - a[1]).slice(0, 10).forEach(([ip, n]) => console.log("  ", ip, n));
  console.log("Top destination IPs:");
  Object.entries(stats.dstIp).sort((a, b) => b[1] - a[1]).slice(0, 10).forEach(([ip, n]) => console.log("  ", ip, n));
}

main();
// END OF FILE
