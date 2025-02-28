#!/usr/bin/env python3
import os
import cgi
import sys

def main():
    # works for GET and POST
    form = cgi.FieldStorage()
    firstname = form.getvalue("firstname", "Guest")

    # generate dynamic HTML content
    print('<!DOCTYPE html>')
    print('<html lang="en">')
    print('<head>')
    print('<meta charset="UTF-8">')
    print('<meta name="viewport" content="width=device-width, initial-scale=1.0">')
    print('<title>WebServ Home</title>')
    print('<link rel="stylesheet" href="/style.css">')
    print("<nav>")
    print('<a href="/index.html">Home</a>')
    print('<a href="/form.html">Form</a>')
    print('<a href="/upload.html">Media</a>')
    print('<a href="/team.html">Team</a>')
    print('</nav>')
    print('<div class="container">')
    print('<h2>WebServ CGI Response</h2>')
    print('<p>This is a personalized message</p>')
    print('<ul>')
    print("<li>Hello, {}!</li>".format(firstname))
    print('<a href="/index.html">Home</a>')
    print('</ul>')
    print('</div>')
    print('</body>')
    print('</html>')
    

    sys.stdout.flush()

if __name__ == "__main__":
    main()
