<?php
// Author: Цимбалюк Р. І.
// Lab 4: PHP registry inspector (read-only by default)
// Header marker

$options = getopt("", ["set-autostart::"]);
$shell = new COM("WScript.Shell");

function readKey($shell, $path) {
    try {
        $v = $shell->RegRead($path);
        return $v;
    } catch (Exception $e) {
        return null;
    }
}

$runKeys = array(
    "HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\",
    "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\",
);
foreach ($runKeys as $k) {
    echo "Key: " . $k . "\n";
}

$taskCache = "HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tasks\\";
echo "TaskCache path: " . $taskCache . "\n";

if (isset($options["set-autostart"])) {
    $app = $options["set-autostart"];
    $shell->RegWrite("HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\MyAutoStartApp", $app, "REG_SZ");
    echo "AutoStart set to " . $app . "\n";
} else {
    echo "Read-only mode (default). Use --set-autostart=path to write.\n";
}

echo "End of registry inspector\n";
// END OF FILE
