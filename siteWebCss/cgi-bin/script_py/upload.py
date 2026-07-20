#!/usr/bin/env python3
import cgi
import cgitb
import os
import sys

# enable tracking of errors for DEBUG
cgitb.enable()

UPLOAD_DIR = "./siteWebCss/medias"

# make sure the directoyr exists bfore uploading
if not os.path.exists(UPLOAD_DIR):
    try:
        os.makedirs(UPLOAD_DIR)
    except Exception as e:
        # if fail return without printing anything
        sys.exit(1)

# Use sys.stdin.buffer to read binary correctly
form = cgi.FieldStorage(fp=sys.stdin.buffer, environ=os.environ, keep_blank_values=True)

# if "file" not in form exit without prints
if "file" not in form:
    sys.exit(1)

file_item = form["file"]

if file_item.filename:
    filename = os.path.basename(file_item.filename)
    filepath = os.path.join(UPLOAD_DIR, filename)
    
    # extract extensions and MIMEs and convert everything to lowercase
    _, ext = os.path.splitext(filename)
    ext = ext.lower()
    allowed_extensions = ['.jpg', '.jpeg', '.png', '.gif', '.svg']
    allowed_mimetypes = ['image/jpeg', 'image/png', 'image/gif', 'image/svg+xml']
    
    if ext not in allowed_extensions or file_item.type not in allowed_mimetypes:
        sys.exit(1)
    
    try:
        with open(filepath, "wb") as f:
            f.write(file_item.file.read())
        # Redirect to /upload.html
        print("Status: 302 Found")
        print("Location: /upload.html")
        print("Content-Length: 0")
        print("") # headers end here
    except Exception as e:
        sys.exit(1)
else:
    sys.exit(1)