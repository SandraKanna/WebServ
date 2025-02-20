#!/usr/bin/env python3
import cgi
import cgitb
import os
import sys

# enable tracking of error for DEBUG
cgitb.enable()

UPLOAD_DIR = "./siteWebCss/medias"

# make sure the directory exists
if not os.path.exists(UPLOAD_DIR):
    try:
        os.makedirs(UPLOAD_DIR)
    except Exception as e:
        print("<html>")
        print("<body>")
        print("<h1>Error: failed to create directory to upload files</h1>")
        print('<a href="/index.html">Home</a>')
        print(f"<p>{e}</p></body></html>")
        sys.exit(1)

# Use sys.stdin.buffer o read binary data correctly
form = cgi.FieldStorage(fp=sys.stdin.buffer, environ=os.environ, keep_blank_values=True)

if "file" not in form:
    print("<html><body><h1>Error: unable to find the file</h1></body></html>")
    sys.exit(1)

file_item = form["file"]

if file_item.filename:
    filename = os.path.basename(file_item.filename)
    filepath = os.path.join(UPLOAD_DIR, filename)
    try:
        with open(filepath, "wb") as f:
            f.write(file_item.file.read())
        print("<html>")
        print("<body>")
        print("<h1>File uploaded successully!</h1>")
        print('<a href="/index.html">Home</a></body></html>')
    except Exception as e:
        print("<html>")
        print("<body>")
        print("<h1>Failed to upload the file :( </h1>")
        print('<a href="/index.html">Home</a>')
        print(f"<p>{e}</p></body></html>")
else:
    print("<html>")
    print("<body>")
    print("<h1>Error: could not find the file name</h1>")
    print('<a href="/index.html">Home</a></body></html>')


