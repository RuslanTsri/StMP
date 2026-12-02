// File: helper.ts
// TypeScript/Node CLI: generates test JSON/CSV data for report tables only.
// Author: Цимбалюк Р. І.
import { writeFileSync } from "fs";

interface Row { n: number; value: number; }

function main(): void {
  const rows: Row[] = [];
  for (let i = 0; i < 25; i++) rows.push({ n: i + 1, value: 10 + Math.floor(Math.random() * 91) });
  writeFileSync("test_data.json", JSON.stringify(rows, null, 2));
  const csv = "n,value\n" + rows.map(r => `${r.n},${r.value}`).join("\n") + "\n";
  writeFileSync("test_data.csv", csv);
  console.log("Generated test_data.json and test_data.csv");
}

main();
// End of file: helper.ts