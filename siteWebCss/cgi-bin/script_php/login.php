<?php
session_start();

// Improved: removed password logging and replaced hardcoded creds with demo/demo for public repo safety
$users = [
    "demo" => "demo"
];

$postData = file_get_contents('php://input');
parse_str($postData, $_POST);

$username = trim($_POST['username'] ?? '');
$password = trim($_POST['password'] ?? '');

error_log("Username: $username");

if (!isset($users[$username]) || ($users[$username] !== $password)) {
    header("HTTP/1.1 401 Unauthorized");
    error_log("Invalid login");
    // Improved: give the 401 an actual HTML body so the browser shows our page,
    // not its own generic "problem loading page" screen
    echo "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\">";
    echo "<title>Login Failed</title><link rel=\"stylesheet\" href=\"/style.css\"></head><body>";
    echo "<div class=\"container\"><h2>Invalid credentials</h2>";
    echo "<p>Incorrect username or password.</p>";
    echo "<a href=\"/login.html\">Try again</a></div></body></html>";
    exit;
}

$_SESSION['username'] = $username;

header("Set-Cookie: PHPSESSID=" . session_id() . "; HttpOnly; Path=/; Max-Age=3600");
header("Content-Type: text/html");
header("Location: /upload.html");

error_log("Session: " . session_id());
exit;
?>
