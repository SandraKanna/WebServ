<?php
session_start();
session_destroy();

header("Set-Cookie: PHPSESSID=; Max-Age=0; Path=/");
header("Content-Type: text/html");

echo "<h2>Déconnexion réussie</h2>";
?>
