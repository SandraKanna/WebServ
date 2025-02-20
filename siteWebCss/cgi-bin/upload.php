<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);

$uploadDir = "./siteWebCss/medias";

if (!is_dir($uploadDir)) {
    if (!mkdir($uploadDir, 0777, true)) {
        header("Content-Type: text/html");
        echo "<html><body><h1>Error: No se pudo crear el directorio para subir archivos.</h1></body></html>";
        exit;
    }
}

// ce script ne marche pas grrrrrr le fichier n'est jamais trouvE
if (!isset($_FILES['file'])) {
    header("Content-Type: text/html");
    echo "<html><body><h1>Error: No se encontró el archivo.</h1></body></html>";
    exit;
}

$file = $_FILES['file'];

if ($file['error'] !== UPLOAD_ERR_OK) {
    header("Content-Type: text/html");
    echo "<html><body><h1>Error: Ocurrió un error al subir el archivo.</h1></body></html>";
    exit;
}

$filename = basename($file['name']);
$filepath = $uploadDir . "/" . $filename;

if (move_uploaded_file($file['tmp_name'], $filepath)) {
    header("Content-Type: text/html");
    echo "<html><body><h1>¡Archivo subido exitosamente!</h1>";
    echo '<a href="/index.html">Home</a>';
    echo "</body></html>";
} else {
    header("Content-Type: text/html");
    echo "<html><body><h1>Error: No se pudo guardar el archivo.</h1></body></html>";
}
?>
