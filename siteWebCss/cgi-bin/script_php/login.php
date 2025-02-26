<?php
session_start();

// Simuler une base de données d'utilisateurs
$users = [
    "admin" => "password",
    "user"  => "1234"
];

// Leer los datos POST usando php://input
$postData = file_get_contents('php://input');
parse_str($postData, $_POST);

$username = trim($_POST['username'] ?? '');
$password = trim($_POST['password'] ?? '');

error_log("Valor de Username: $username");
error_log("Valor de Password: $password");

if (!isset($users[$username]) || ($users[$username] !== $password)) {
    header("HTTP/1.1 401 Unauthorized");
    echo "Credenciales inválidas.";
    exit;
}

// Crear la sesión
$_SESSION['username'] = $username;

// Enviar el cookie de sesión
header("Set-Cookie: PHPSESSID=" . session_id() . "; HttpOnly; Path=/");
header("Content-Type: text/html");
header("Location: /upload.html");

error_log("Session: " . session_id());
exit;
?>
