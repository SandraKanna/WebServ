#!/usr/bin/php
<?php
session_start();

// Simuler une base de données d'utilisateurs
$users = [
    "admin" => "password",
    "user" => "1234"
];

// Lire les données POST
parse_str(file_get_contents("php://stdin"), $_POST);

$username = $_POST['username'] ?? '';
$password = $_POST['password'] ?? '';

if (isset($_COOKIE["PHPSESSID"]) && ($_COOKIE["PHPSISSED"] == 'logged_in'))
    readfile("/team.html");
else {
    header("Location: /login.html");
    exit;
}
?>
