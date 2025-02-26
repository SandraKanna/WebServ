<?php
session_start();

$users = [
    "admin" => "password",
    "user"  => "1234"
];

$postData = file_get_contents('php://input');
parse_str($postData, $_POST);

$username = trim($_POST['username'] ?? '');
$password = trim($_POST['password'] ?? '');

error_log("Valor de Username: $username");
error_log("Valor de Password: $password");

if (!isset($users[$username]) || ($users[$username] !== $password)) {
    header("HTTP/1.1 401 Unauthorized");
    error_log("Invalid login");
    exit;
}

$_SESSION['username'] = $username;

header("Set-Cookie: PHPSESSID=" . session_id() . "; HttpOnly; Path=/; Max-Age=30");
header("Content-Type: text/html");
header("Location: /upload.html");

error_log("Session: " . session_id());
exit;
?>
