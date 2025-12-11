## Student Information
- Name: Aureliane Tchamdja
- Email: mtchamd1@umbc.edu
- Student ID: FB62491
- Class Section: 1pm class

## Project Description
simple single level FUSE filesystem

## How to Compile Your Project 
1. make driver and make build_img (based on the given Makefile)
2. ./simplefs_main simplefs.img -f -s -d  mnt (i ran it with debug mode on to keep an eye on it, personal preference)

## Sample Run of the Project, Demonstrate how to use it.
```
(in a seperate terminal window, assuming you're in the root of the project)
cd mnt
echo "some words" > file1
cat file1
>> some words
echo "more words" >> file1
cat file1
>> some words
>> more words
echo "evennnnnn morrreeeeee wordssssss" >> file1
>> some words
>> more words
>> evennnnnn morrreeeeee wordssssss
ls -l
>> -rw-r--r-- 1 root root 55 Dec 11 00:00 file1
touch file2
ls -l
>> -rw-r--r-- 1 root root 55 Dec 11 00:00 file1
>> -rw-r--r-- 1 root root  0 Dec 11 00:00 file2
echo "hello and goodbye" >> file2
cat file2
>> hello and goodbye
stat file2
>>  File: file2
>>  Size: 18        	Blocks: 0          IO Block: 4096   regular file
>> Device: 23h/35d	Inode: 5           Links: 1
>> Access: (0644/-rw-r--r--)  Uid: (    0/    root)   Gid: (    0/    root)
>> Access: 2025-12-11 00:00:00.000000000 -0500
>> Modify: 2025-12-11 00:00:00.000000000 -0500
>> Change: 2025-12-11 00:00:00.000000000 -0500
>>  Birth: -
rm file2
ls -l
>> -rw-r--r-- 1 root root 55 Dec 11 00:00 file1
echo "hello again" >> file2
cat file2
>> hello again
```

## Known Project Issues
1. I used htons() every time I updated inuse because when I didnt the parser made num_files 256x more than it was

## LLM/AI Prompts Used
1. asked it to break down errors and tried to solve them myself
2. what is in fuse_file_info: found it insightful to understand my arguments better
3. what if i want to assign the file without looking for it: made me realize i could use fi->fh as a shortcut
4. returning pointers: refresher on how to return pointers
5. how do i get emacs on vm: tried to code using emacs at some point but I ultimately I am too used to nano
6. breakdown how mmap works: helped me create my img
7. what is 0644: clarified what mode this was
8. where does statbuf come from: gave me a better understanding of statbuf
9. flags for mounting filesystem: gave clarity on what types of flags were available to use when mounting the filesystem
10. what is /etc/mtab: helped me understand an error message i was receiving
11. getuid: gave me more understanding on how getuid() works
12. does uint16_t act like regular int: clarification
13. how many characters is 1024 bytes: silly question but clarification
14. what is the difference between size_t and int: clarification

## Sources Used
1. https://www.w3schools.com/c/c_date_time.php
2. https://www.cs.nmsu.edu/~pfeiffer/fuse-tutorial/html/unclear.html
3. https://github.com/libfuse/libfuse/blob/master/example/hello.c
4. Lecture Notes on Filesystem
5. Error Code Table
6. https://linux.die.net/man/3/htons
