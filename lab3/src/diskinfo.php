<?php
// File: diskinfo.php
// PHP CLI adapter for disk/memory/user info (read-only)
// Author: Цимбалюк Р. І.
// End of file: diskinfo.php

$drives = [];
foreach (range('A','Z') as $d) {
  $root = $d . ':\\';
  if (is_dir($root)) $drives[] = $root;
}
echo "Drives: " . implode(', ', $drives) . "\n";
echo "Memory: " . (memory_get_usage(true)/1024/1024) . " MB used\n";
echo "User: " . get_current_user() . "\n";
echo "Temp: " . sys_get_temp_dir() . "\n";
echo "END\n";