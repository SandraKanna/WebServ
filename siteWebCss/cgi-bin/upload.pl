#!/usr/bin/perl
use CGI;
use File::Basename;

my $query = CGI->new;
my $file = $query->param('file');  # get file
my $filename = $file;
my $upload_dir = './siteWebCss/media/';

# read data from file and store it
if (open(my $out, '>', "$upload_dir/$filename")) {
    print $out $file;
    close $out;
    print $query->header('text/html');
    print "<h1>File uploaded successfully!</h1>";
} else {
    print $query->header('text/html');
    print "<h1>Error uploading file</h1>";
}
