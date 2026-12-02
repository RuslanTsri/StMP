/**
 * Файл: lab2.ts
 * Призначення: TypeScript/Node CLI-обгортка для lab2.cmd.
 * Автор: Цимбалюк Р. І.
 * Використання: npx ts-node src/lab2.ts <log> <dir> <process> <archiveDir> <ip> <maxLogKb> [--execute]
 */
import { spawnSync } from "node:child_process";
import * as path from "node:path";

interface Args {
  logFile: string;
  workDir: string;
  processName: string;
  archiveDir: string;
  remoteIp: string;
  maxLogKb: number;
  execute: boolean;
}

function usage(): never {
  console.error("Використання:");
  console.error("  lab2.ts <logFile> <workDir> <processName> <archiveDir> <remoteIp> <maxLogKb> [--execute]");
  console.error("Приклад:");
  console.error("  lab2.ts lab.log d:\\baza xx.exe d:\\archive 192.168.1.2 500");
  process.exit(1);
}

function validateIp(ip: string): boolean {
  const parts = ip.split(".");
  if (parts.length !== 4) return false;
  return parts.every((p) => /^\d{1,3}$/.test(p) && Number(p) >= 0 && Number(p) <= 255);
}

function parseArgs(argv: string[]): Args {
  const rest = argv.slice(2);
  const execute = rest.includes("--execute");
  const positional = rest.filter((a) => a !== "--execute");
  if (positional.length !== 6) usage();
  const maxLogKb = Number(positional[5]);
  if (!Number.isInteger(maxLogKb) || maxLogKb <= 0) {
    console.error("[ERROR] Параметр 6 має бути додатним цілим числом KB.");
    process.exit(2);
  }
  if (!validateIp(positional[4])) {
    console.error("[ERROR] Параметр 5 має бути коректною IPv4-адресою.");
    process.exit(2);
  }
  return {
    logFile: positional[0],
    workDir: positional[1],
    processName: positional[2],
    archiveDir: positional[3],
    remoteIp: positional[4],
    maxLogKb,
    execute,
  };
}

function printPlan(a: Args): void {
  console.log("=== ПЛАН ВИКОНАННЯ LAB2 ===");
  console.log(`1. Log-файл: ${a.logFile}`);
  console.log(`2. Каталог для архівування: ${a.workDir}`);
  console.log(`3. Процес для завершення: ${a.processName}`);
  console.log(`4. Каталог копіювання архівів: ${a.archiveDir}`);
  console.log(`5. Віддалений IP: ${a.remoteIp}`);
  console.log(`6. Максимальний розмір log: ${a.maxLogKb} KB`);
  console.log("Кроки 1-16 виконуються скриптом src/lab2.cmd.");
  console.log("Деструктивні дії за замовчуванням вимкнені (dry-run).");
  console.log("Для реального виконання встановіть LAB2_ALLOW_DESTRUCTIVE=1 та передайте --execute.");
}

function main(): void {
  const args = parseArgs(process.argv);
  printPlan(args);
  if (!args.execute) {
    console.log("Режим плану: lab2.cmd не запускається. Додайте --execute для запуску.");
    return;
  }
  const cmdPath = path.resolve(__dirname, "lab2.cmd");
  const res = spawnSync("cmd.exe", ["/c", cmdPath, args.logFile, args.workDir, args.processName, args.archiveDir, args.remoteIp, String(args.maxLogKb)], {
    stdio: "inherit",
    env: { ...process.env },
  });
  if (res.error) {
    console.error("[ERROR] Не вдалося запустити lab2.cmd:", res.error.message);
    process.exit(1);
  }
  process.exit(res.status ?? 0);
}

main();

// REM ===== КІНЕЦЬ ФАЙЛУ =====
