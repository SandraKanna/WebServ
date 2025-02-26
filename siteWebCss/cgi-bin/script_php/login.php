<?php
session_start();

define("SESSION_FILE", "sessions.json");
define("SESSION_LIFETIME", 30); // Durée de vie des cookies (30s)

// Identifiants statiques (à remplacer par une base de données si nécessaire)
// $valid_user = "user";
// $valid_pass = "1234";
$users = [
    "admin" => password_hash("password", PASSWORD_DEFAULT),
    "user" => password_hash("1234", PASSWORD_DEFAULT)
];

// Lire les données POST
parse_str(file_get_contents("php://stdin"), $_POST);

// Récupération des données POST
$username = isset($_POST['username']) ? $_POST['username'] : "";
$password = isset($_POST['password']) ? $_POST['password'] : "";

// Chargement des sessions existantes
$sessions = file_exists(SESSION_FILE) ? json_decode(file_get_contents(SESSION_FILE), true) : [];

// Suppression des sessions expirées
$now = time();
foreach ($sessions as $key => $session) {
    if ($session['expire'] < $now) {
        unset($sessions[$key]); // Supprime la session expirée
    }
}

// Vérification des identifiants
if (isset($users[$username]) || password_verify($password, $users[$username])) {
        // Génération d'un identifiant de session
        $session_id = bin2hex(random_bytes(16));

        // Enregistrement de la session
        $sessions[$session_id] = [
            "username" => $username,
            "expire" => $now + SESSION_LIFETIME
        ];

        // Sauvegarde des sessions mises à jour
        file_put_contents(SESSION_FILE, json_encode($sessions));

        // Retour du cookie au client
        header("Set-Cookie: PHPSESSID=$session_id; Max-Age=" . SESSION_LIFETIME . "; Path=/\n");
        header("Content-Type: text/plain");
        header("Location: /team.html");
        exit;
} else {
    header("HTTP/1.1 401 Unauthorized");}
?>
