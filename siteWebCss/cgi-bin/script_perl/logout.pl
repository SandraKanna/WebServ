#!/usr/bin/perl
use strict;
use warnings;
use CGI;
use CGI::Cookie;

my $cgi = CGI->new;
my %cookies = CGI::Cookie->fetch;
my $session_id = $cookies{'sessionID'} ? $cookies{'sessionID'}->value : "";

# Supprimer la session
unlink "/tmp/session_$session_id" if $session_id;

# Supprimer le cookie
my $cookie = CGI::Cookie->new(
    -name   => 'sessionID',
    -value  => '',
    -expires => '-1d',
    -path   => '/'
);

print $cgi->header(-type => 'text/html', -cookie => $cookie);
print "<h2>Déconnexion réussie</h2>";
