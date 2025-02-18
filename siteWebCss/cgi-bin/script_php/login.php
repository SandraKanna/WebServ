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

if (!isset($users[$username]) || $users[$username] !== $password) {
    header("HTTP/1.1 401 Unauthorized");
    echo "Identifiants incorrects.";
    exit;
}

// Créer la session
$_SESSION['username'] = $username;

// Envoyer le cookie de session
header("Set-Cookie: PHPSESSID=" . session_id() . "; HttpOnly; Path=/");
header("Content-Type: text/html");

echo "<h2>Connexion réussie</h2>";
?>
