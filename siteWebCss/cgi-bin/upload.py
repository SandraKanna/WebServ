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
        print("<html>")
        print("<body>")
        print("<h1>Error: failed to create directory to upload files</h1>")
        print('<a href="/index.html">Home</a>')
        print(f"<p>{e}</p>")
        print("</body></html>")
        sys.exit(1)

# Use sys.stdin.buffer to read binary correctly
form = cgi.FieldStorage(fp=sys.stdin.buffer, environ=os.environ, keep_blank_values=True)

if "file" not in form:
    print("<html><body><h1>Error: unable to find the file</h1></body></html>")
    sys.exit(1)

file_item = form["file"]

# verify file extensions and MIME type (only images allowed)
if file_item.filename:
    filename = os.path.basename(file_item.filename)
    filepath = os.path.join(UPLOAD_DIR, filename)
    
    # extract extension and convert everything to lowercase
    _, ext = os.path.splitext(filename)
    ext = ext.lower()
    allowed_extensions = ['.jpg', '.jpeg', '.png', '.gif', '.svg']
    allowed_mimetypes = ['image/jpeg', 'image/png', 'image/gif', 'image/svg+xml']
    
    if ext not in allowed_extensions or file_item.type not in allowed_mimetypes:
        print("<html>")
        print("<body>")
        print("<h1>Error: Only images can be uploaded!</h1>")
        print('<a href="/index.html">Home</a>')
        print("</body></html>")
        sys.exit(1)
    
    try:
        with open(filepath, "wb") as f:
            f.write(file_item.file.read())
        print("<html>")
        print("<body>")
        print("<h1>File uploaded successfully!</h1>")
        print('<a href="/index.html">Home</a>')
        print("</body></html>")
    except Exception as e:
        print("<html>")
        print("<body>")
        print("<h1>Failed to upload the file :( </h1>")
        print('<a href="/index.html">Home</a>')
        print(f"<p>{e}</p>")
        print("</body></html>")
else:
    print("<html>")
    print("<body>")
    print("<h1>Error: could not find the file name</h1>")
    print('<a href="/index.html">Home</a>')
    print("</body></html>")
