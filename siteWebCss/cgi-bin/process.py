#!/usr/bin/env python3
import os
import cgi
import sys

def main():
    # works for GET and POST
    form = cgi.FieldStorage()
    firstname = form.getvalue("firstname", "Guest")

    # get data for customized response
    query_string   = os.environ.get("QUERY_STRING", "")
    path_info      = os.environ.get("PATH_INFO", "")
    http_accept    = os.environ.get("HTTP_ACCEPT", "")
    content_length = os.environ.get("CONTENT_LENGTH", "0")

    print("This is a personalized message")
    print()

    # generate dynamic HTML content
    print("<html>")
    print("<head><title>Webserv CGI response</title></head>")
    print("<body>")
    print("<h1>Hello, {}!</h1>".format(firstname))
    print('<a href="/index.html">Home</a>')
    print("</body>")
    print("</html>")
    

    sys.stdout.flush()

if __name__ == "__main__":
    main()
