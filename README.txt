README.txt

Name: Jonathan Self
BlazerId: YOUR_BLAZER_ID
Project #: 2

Description
-----------
This project implements a recursive file search program similar to the UNIX
find command. The program traverses a directory hierarchy and displays files
and directories. It supports command-line options to display additional file
information, filter files by size, filter files by name and depth, and combine
multiple options together. Symbolic links are displayed along with the file
they point to.

Files Included
--------------
search.c
Makefile
README.txt

Compiling
----------
To compile the program, open a terminal in the project directory and run:

    make

This creates an executable named:

    search

Running
-------
List all files in the current directory:

    ./search

Search another directory:

    ./search ../programs

Display file size, permissions, and last access time:

    ./search -S

Display files less than or equal to 1024 bytes:

    ./search -s 1024

Display files containing "jpg" with depth less than or equal to 1:

    ./search -f jpg 1

Combine options:

    ./search -S -s 1024 -f jpg 1

Cleaning
--------
To remove the executable and object file:

    make clean

Testing
-------
The program was tested by:

1. Compiling with:
       make

2. Running:
       ./search

3. Running:
       ./search -S

4. Running:
       ./search -s 1024

5. Running:
       ./search -f jpg 1

6. Running:
       ./search -S -s 1024 -f jpg 1

7. Verifying that symbolic links display the link name and target.

Notes
-----
The program uses recursive directory traversal, lstat(), function pointers,
and getopt() to process command-line options. The order of files displayed
depends on the order returned by readdir(), so output order may vary.

Submit only:

- search.c
- Makefile
- README.txt