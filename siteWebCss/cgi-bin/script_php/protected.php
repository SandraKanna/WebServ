<?php
session_start();

if (!isset($_SESSION['username'])) {
    header("HTTP/1.1 302 Found");
    header("Location: /login.html");
    exit;
}

header("Content-Type: text/html");
echo "<h2>Bienvenue, " . htmlspecialchars($_SESSION['username']) . " !</h2>";
?>
