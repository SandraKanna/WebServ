#!/usr/bin/env python3
import os
import sys
import urllib.parse
import mimetypes

UPLOAD_DIR = "./siteWebCss/medias"
ALLOWED_EXTENSIONS = ['.jpg', '.jpeg', '.png', '.gif', '.svg']
ALLOWED_MIMETYPES = ['image/jpeg', 'image/png', 'image/gif', 'image/svg+xml']

# Vérifier que le dossier d'upload existe
os.makedirs(UPLOAD_DIR, exist_ok=True)

def parse_post_data():
    # Récupérer la taille des données POST
    content_length = int(os.environ.get('CONTENT_LENGTH', 0))
    if content_length == 0:
        return None, None
    
    content_type = os.environ.get('CONTENT_TYPE', '')
    if content_length <= 0:
        return None, None
    
    # Lire les données brutes depuis stdin en binaire
    post_data = sys.stdin.buffer.read(content_length)
    return post_data, content_type

def save_upload_file(post_data, content_type):
    # Extraire le boundary depuis le content-type
    if "boundary=" not in content_type:
        sys.exit(1)
    boundary = "--" + content_type.split("boundary=")[1]
    parts = post_data.split(boundary.encode())
    
    for part in parts:
        if b"Content-Disposition" in part:
            if b"\r\n\r\n" not in part:
                continue
            headers, file_data = part.split(b"\r\n\r\n", 1)

            # Extraire le nom de fichier depuis les headers
            headers = headers.decode(errors="ignore")
            filename_line = [line for line in headers.split("\r\n") if "filename=" in line]
            if not filename_line:
                continue

            import re
            match = re.search(r'filename="([^"]+)"', filename_line[0])
            if not match:
                continue
            filename = match.group(1)

            # Extraire l'extension du fichier
            _, ext = os.path.splitext(filename.lower())
            mime_type = mimetypes.guess_type(filename)[0]

            if ext not in ALLOWED_EXTENSIONS or (mime_type and mime_type not in ALLOWED_MIMETYPES):
                return False
            
            # Sauvegarder le fichier
            file_path = os.path.join(UPLOAD_DIR, os.path.basename(filename))
            with open(file_path, "wb") as f:
                f.write(file_data)

            return True
        
    return False

# Récupérer les données POST
post_data, content_type = parse_post_data()
if not post_data:
    sys.exit(1)

# Sauvegarder le fichier uploadé si valide
if save_upload_file(post_data, content_type):
    print("Status: 302 Found")
    print("Location: /upload.html")
    print("Content-Length: 0")
    print("")
else:
    print("Status: 405 Bad Request")
    print("Content-Type: text/plain")
    print("")
    print("File upload failed.")