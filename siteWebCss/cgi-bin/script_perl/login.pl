#!/usr/bin/perl
use strict;
use warnings;
use CGI;
use CGI::Cookie;
use Digest::SHA qw(sha256_hex);
use Fcntl ':flock';

my $cgi = CGI->new;
my $username = $cgi->param('username');
my $password = $cgi->param('password');

# Base de données utilisateurs simulée
my %users = (
    "admin" => sha256_hex("password"),
    "user"  => sha256_hex("1234")
);

# Vérification des identifiants
if (!exists $users{$username} || $users{$username} ne sha256_hex($password)) {
    print $cgi->header(-status => '401 Unauthorized', -type => 'text/html');
    print "<h2>Identifiants incorrects.</h2>";
    exit;
}

# Génération d'un ID de session sécurisé
my $session_id = sha256_hex($username . time());

# Stocker la session dans un fichier
open my $fh, '>', "/tmp/session_$session_id" or die "Erreur de session";
flock $fh, LOCK_EX;
print $fh "$username\n";
close $fh;

# Création du cookie
my $cookie = CGI::Cookie->new(
    -name    => 'sessionID',
    -value   => $session_id,
    -httponly => 1,
    -path    => '/'
);

print $cgi->header(-type => 'text/html', -cookie => $cookie);
print "<h2>Connexion réussie</h2>";
