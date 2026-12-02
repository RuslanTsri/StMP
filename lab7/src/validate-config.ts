// File: src/validate-config.ts
// Validates the required stages and jobs in this project's GitLab pipeline.
// Author: Цимбалюк Р. І.

import * as fs from "fs";
import * as path from "path";

const REQUIRED_STAGES = ["validate", "test", "build", "package", "deploy"];
const REQUIRED_JOBS: Record<string, string> = {
  "validate:typescript": "validate",
  "test:config": "test",
  "build:docker": "build",
  "package:tarball": "package",
  "deploy:staging": "deploy",
};

function topLevelBlock(lines: string[], key: string): string[] | undefined {
  const escaped = key.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
  const start = lines.findIndex((line) => new RegExp(`^${escaped}:\\s*$`).test(line));
  if (start < 0) return undefined;
  let end = start + 1;
  while (end < lines.length && !/^\S/.test(lines[end])) end++;
  return lines.slice(start + 1, end);
}

function readStages(lines: string[]): string[] {
  const block = topLevelBlock(lines, "stages");
  if (!block) return [];
  return block
    .map((line) => line.match(/^\s+-\s+([A-Za-z0-9_-]+)\s*(?:#.*)?$/)?.[1])
    .filter((stage): stage is string => Boolean(stage));
}

function readJobStage(lines: string[], jobName: string): string | undefined {
  const block = topLevelBlock(lines, jobName);
  if (!block) return undefined;
  return block.find((line) => /^\s{2}stage:\s*/.test(line))?.match(/^\s{2}stage:\s*([A-Za-z0-9_-]+)/)?.[1];
}

function main(): void {
  const ciPath = path.join(process.cwd(), ".gitlab-ci.yml");
  if (!fs.existsSync(ciPath)) {
    console.error(`Missing CI configuration: ${ciPath}`);
    process.exit(1);
  }
  const lines = fs.readFileSync(ciPath, "utf8").split(/\r?\n/);
  const stages = readStages(lines);
  const missingStages = REQUIRED_STAGES.filter((stage) => !stages.includes(stage));
  const wrongJobs: string[] = [];
  for (const [jobName, expectedStage] of Object.entries(REQUIRED_JOBS)) {
    if (readJobStage(lines, jobName) !== expectedStage) wrongJobs.push(`${jobName} (expected stage: ${expectedStage})`);
  }

  console.log("GitLab CI configuration validation");
  console.log(`Stages found: ${stages.join(", ") || "none"}`);
  console.log(`Missing stages: ${missingStages.join(", ") || "none"}`);
  console.log(`Missing or misplaced jobs: ${wrongJobs.join(", ") || "none"}`);
  if (missingStages.length || wrongJobs.length) {
    console.log("RESULT: FAIL");
    process.exit(1);
  }
  console.log("RESULT: PASS");
}

main();
// End of file: src/validate-config.ts
