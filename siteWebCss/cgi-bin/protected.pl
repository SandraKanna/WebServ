#!/usr/bin/perl
use strict;
use warnings;
use CGI;
use CGI::Cookie;

my $cgi = CGI->new;
my %cookies = CGI::Cookie->fetch;
my $session_id = $cookies{'sessionID'} ? $cookies{'sessionID'}->value : "";

# Vérifier si le fichier de session existe
if (!$session_id || !-e "/tmp/session_$session_id") {
    print $cgi->redirect("/login.html");
    exit;
}

# Lire l'utilisateur stocké en session
open my $fh, '<', "/tmp/session_$session_id";
my $username = <$fh>;
close $fh;
chomp $username;

print $cgi->header(-type => 'text/html');
print "<h2>Bienvenue, $username !</h2>";
