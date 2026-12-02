# DogCTF

The main working directory in the container is:

```text
/home/ctf/go_to_opt
```

The important subdirectories are:

```text
Doguments/  Downloads/  Pictures/  Programs/  Videos/
```

Paths below contain identifiers generated for this container. They may change after a complete challenge reset.

## Copying a picture from the container

If direct `scp` access is available, I can copy a known file with:

```bash
scp user@server:/full/path/to/file.png ./file.png
```

If the challenge gateway only provides an interactive shell, I can encode the file inside the container:

```bash
base64 -w0 /full/path/to/file.png
```

I save the printed text locally and decode it on macOS with:

```bash
base64 -D -i file.b64 -o file.png
```

I verify every downloaded or reconstructed image:

```bash
file file.png
od -An -tx1 -N8 file.png
tail -c 12 file.png | od -An -tx1
```

A PNG starts with:

```text
89 50 4e 47 0d 0a 1a 0a
```

Its last chunk contains `IEND`:

```text
49 45 4e 44 ae 42 60 82
```

Checking the end is useful because `file` can recognize a PNG from its header even if the file is incomplete.

## 01BackgroundDog

### Finding the process

Immediately after login, the shell reports a stopped background job. I inspect the jobs and the login profile:

```bash
jobs -l
cat ~/.bash_profile
```

The profile contains:

```bash
set -m
echo 'suppa_seeccreet_kiy' > /tmp/bgdog
/usr/local/bin/background_dog /tmp/bgdog &
```

`set -m` enables job control. The program is started in the background, but it tries to interact with the terminal. A background process that tries to read from the controlling terminal is stopped by `SIGTTIN`, which explains the `Stopped` state.

### Solution

I move the job to the foreground:

```bash
fg %1
```

The program can now use the terminal and repeatedly prints:

```text
/regular_paw_storage/6d85bcd6f79e8125/Background_dog.png
```

After recording the path, I stop it with `Ctrl+C`.

### Result

```text
/regular_paw_storage/6d85bcd6f79e8125/Background_dog.png
```

## 01CatDog

### Inspecting the parts

The `Pictures` directory contains two files without PNG extensions:

```bash
cd /home/ctf/go_to_opt/Pictures
ls -l
file Cat_dog_top Cat_dog_bottom
```

`Cat_dog_top` is recognized as PNG data because it contains the PNG header. `Cat_dog_bottom` is reported as generic data because it starts in the middle of the image.

I confirm that the first file starts with the PNG signature and the second one ends with `IEND`:

```bash
od -An -tx1 -N24 Cat_dog_top
tail -c 12 Cat_dog_bottom | od -An -tx1
```

### Solution

The names indicate the correct order:

```bash
cat Cat_dog_top Cat_dog_bottom > /tmp/Cat_dog.png
file /tmp/Cat_dog.png
```

The result is:

```text
PNG image data, 223 x 300, 8-bit/color RGBA, non-interlaced
```

Source files:

```text
/home/ctf/go_to_opt/Pictures/Cat_dog_top
/home/ctf/go_to_opt/Pictures/Cat_dog_bottom
```

## 01CompileDog

### Inspecting the source

The `Programs` directory contains `compile_dog.c`:

```bash
cd /home/ctf/go_to_opt/Programs
sed -n '1,260p' compile_dog.c
```

The source implements a small virtual machine. Its `woofscript` array stores instructions and data. The `YAP_OUTPA` instruction eventually calls `putchar`, so running the compiled program should reveal a message.

### Solution

```bash
gcc compile_dog.c -o compile_dog
./compile_dog
```

The executable prints a path rather than raw PNG data:

```text
/regular_paw_storage/6b7064ddfd846b32/Compile_dog.png
```

### Result

```text
/regular_paw_storage/6b7064ddfd846b32/Compile_dog.png
```

## 01EditDog

### Reading the task file

```bash
sed -n '1,30p' /home/ctf/go_to_opt/Doguments/EDITME
```

The file asks me to make the ASCII dog exactly 10 characters longer and warns me not to modify anything outside the safety lines.

The important part originally looks like this:

```text
                                .-.
     (_________________________()6 `-,
     (   _____________________   /''"`
     //\\                    //\\
jgs  "" ""                   "" ""
```

### Editing the dog

I make the following changes only inside the safety area:

1. Add 10 underscores to the first body line.
2. Add 10 underscores to the second body line.
3. Move the head 10 columns to the right.
4. Add 10 spaces before the right legs.
5. Add 10 spaces before the right pair of quotation marks.
6. Move the `.-.` above the head by the same amount.

The body change is:

```diff
-     (_________________________()6 `-,
+     (___________________________________()6 `-,

-     (   _____________________   /''"`
+     (   _______________________________   /''"`
```

I edit the file with:

```bash
vim /home/ctf/go_to_opt/Doguments/EDITME
```

### Checking the result

```bash
/usr/local/bin/checker_dog check
```

The checker responds:

```text
Woof! You have solved Edit_dog!
Here's your dog pic: /regular_paw_storage/13dc46c2b0a20333/Edit_dog.png
```

If the checker rejects the file, the most likely causes are an edit outside the safety lines or an incorrect horizontal shift.

### Result

```text
/regular_paw_storage/13dc46c2b0a20333/Edit_dog.png
```

## 01HelloDog

The image is already in the starting directory. I only need to identify it:

```bash
cd /home/ctf/go_to_opt
ls -l hoi_:3.png
file hoi_:3.png
```

The result is a valid `300 x 204` PNG.

### Result

```text
/home/ctf/go_to_opt/hoi_:3.png
```

## 03SpyDog

This challenge was initially associated with the Git-history task. The picture is no longer present in the current branch, but Git still stores unreachable objects.

### Finding the repository

```bash
find /home -maxdepth 5 -name .git -type d -printf '%h\n' 2>/dev/null
```

The relevant repository is:

```text
/home/dog/Doguments/cat_tracker
```

I inspect its history:

```bash
cd /home/dog/Doguments/cat_tracker
git log --oneline --all -8
```

The commit messages mention leaked camera frames, deleting frames, and rewriting history. This suggests that the current branch no longer references the required object.

### Finding unreachable commits

```bash
git fsck --full --no-reflogs --unreachable 2>/dev/null
```

Several unreachable commits are listed. I inspect their subjects and trees:

```bash
for c in 0c1d669 5775250 6259a6c d026bcd; do
  git show -s --format='%h %s' "$c"
  git ls-tree -r --name-only "$c"
done
```

Commit `5775250` contains both archived frames:

```text
cat_cam/frame_0043.png
cat_cam/frame_0044.png
```

### Extracting the image

I can read a file directly from an old commit without checking it out:

```bash
git show 5775250:cat_cam/frame_0044.png > /tmp/SpyDog.png
file /tmp/SpyDog.png
```

The output is a valid PNG.

### Git object path

```text
5775250:cat_cam/frame_0044.png
```

## 03InsecureDog

### Inspecting permissions

The directory exists, but a normal listing fails:

```bash
d=/home/ctf/go_to_opt/Doguments/secret_stuff/super_secret
ls -la "$d"
stat -c '%F %a %U:%G %n' "$d"
```

Its mode is `311` and its owner is `ctf`.

Directory permissions have special meanings:

- `r` allows listing names in the directory;
- `w` allows creating or removing directory entries;
- `x` allows traversing the directory when a filename is already known.

Mode `311` gives the owner write and execute access, but no read access. This is why the directory can be traversed but cannot be listed.

### Solution

Since the current user owns the directory, I temporarily add read permission:

```bash
chmod u+r "$d"
ls -la "$d"
```

The listing reveals:

```text
GODO.png
```

I restore the original permissions after recording the filename:

```bash
chmod 311 "$d"
```

### Result

```text
/home/ctf/go_to_opt/Doguments/secret_stuff/super_secret/GODO.png
```

## 01TailheadedDog

The challenge name suggests checking the head and tail of a file. The `Downloads` directory contains a large text log:

```bash
ls -lh /home/ctf/go_to_opt/Downloads/dog.log
file /home/ctf/go_to_opt/Downloads/dog.log
```

I inspect both ends:

```bash
head -20 /home/ctf/go_to_opt/Downloads/dog.log
tail -20 /home/ctf/go_to_opt/Downloads/dog.log
```

The beginning contains:

```text
/regular_paw_storage/debb091f
```

The end contains:

```text
a48065a8/tailheaded.png
```

Joining the two strings without spaces gives:

```text
/regular_paw_storage/debb091fa48065a8/tailheaded.png
```

## 02MuteDog

### Separating output streams

Running `mute_dog` normally fills the terminal with a large picture. The useful data is easier to see after redirecting stdout and stderr separately:

```bash
cd /home/ctf/go_to_opt/Programs
./mute_dog > /tmp/mute.out 2> /tmp/mute.err
wc -c /tmp/mute.out /tmp/mute.err
```

The two files are only 29 and 21 bytes. I display them with labels:

```bash
printf 'OUT=['; cat /tmp/mute.out; printf ']\n'
printf 'ERR=['; cat /tmp/mute.err; printf ']\n'
```

Output:

```text
OUT=[/regular_paw_storage/3b82ac34]
ERR=[36c95664/Mute_dog.png]
```

The program deliberately splits the path between the two standard streams.

### Result

```text
/regular_paw_storage/3b82ac3436c95664/Mute_dog.png
```

## 02PetDog

### Inspecting the project

```bash
cd /home/ctf/go_to_opt/Doguments/auto_petter
git status --short --branch
cat README.md
sed -n '1,160p' tools/assemble_mascot.sh
```

The README says that the official mascot is assembled from files in `frames`. The assembly script provides the exact order:

```bash
cat frames/part3.bin frames/part1.bin frames/part2.bin > mascot.png
```

I inspect the current parts:

```bash
wc -c frames/*
file frames/*
```

`part2.bin` and `part3.bin` are approximately 38 KB each. The current `part1.bin` is only 88 bytes, which is clearly wrong.

### Using Git history

```bash
git log --oneline --all
```

Several commit messages explicitly describe bad versions:

```text
wip: hi-bitrate re-encode of part1 (adds artifacts, parking this)
wip: new dithering filter on part3 (mangles the output)
wip: experimental resampler on part2 (produces junk, do not ship)
```

The original import commit `d25c430` has a complete `part1.bin`. I extract it:

```bash
git show d25c430:frames/part1.bin > /tmp/part1-original.bin
wc -c /tmp/part1-original.bin
```

The recovered part is 38152 bytes.

### Reassembling the mascot

I keep the current repaired `part2` and `part3`, but replace the short placeholder `part1` with the version from Git:

```bash
{
  cat frames/part3.bin
  cat /tmp/part1-original.bin
  cat frames/part2.bin
} > /tmp/PetDog.png
```

I verify both the format and the final PNG chunk:

```bash
file /tmp/PetDog.png
wc -c /tmp/PetDog.png
tail -c 12 /tmp/PetDog.png | od -An -tx1
```

The result is a complete `300 x 200` PNG with a total size of 114456 bytes.

## 02RemDog

### Grouping the drawings

The README in `Doguments/unsorted` says:

```text
I need to remove all the angry dogs from this folder some day...
```

I inspect the file sizes:

```bash
cd /home/ctf/go_to_opt/Doguments/unsorted
find . -maxdepth 1 -type f -printf '%s %f\n' | sort
```

There are two groups:

- 19 files of 1678 bytes;
- 13 files of 1937 bytes.

I compare one representative from each group:

```bash
cat 093e2a55
cat 0b140ef8
```

The 1937-byte group contains the angry dog. I can also confirm that the files inside each group are duplicates by checking their hashes:

```bash
sha256sum [0-9a-f]* | sort
```

### Removing only the angry group

```bash
find . -maxdepth 1 -type f -size 1937c -delete
```

I verify the number of remaining pictures:

```bash
find . -maxdepth 1 -type f ! -name README | wc -l
```

The answer should be `19`.

Then I run the checker:

```bash
/usr/local/bin/checker_dog check
```

The checker reveals:

```text
/regular_paw_storage/8f9550b9e66002f7/Rem_dog.png
```

## 02ScatteredDog

The `Scattered dog` directory contains 100 small files whose names range from `-50` to `49`.

```bash
cd '/home/ctf/go_to_opt/Videos/Scattered dog'
ls -la
```

Using `cat *` would be incorrect:

1. Names beginning with `-` can be interpreted as command options.
2. Shell globbing sorts names as text, so `1`, `10`, and `11` come before `2`.

I generate the correct numeric order with `seq` and use `--` to stop option parsing:

```bash
for i in $(seq -50 49); do
  cat -- "$i"
done > /tmp/ScatteredDog.png
```

Verification:

```bash
file /tmp/ScatteredDog.png
wc -c /tmp/ScatteredDog.png
tail -c 12 /tmp/ScatteredDog.png | od -An -tx1
```

The result is a complete `300 x 195` PNG with a size of 44259 bytes.

## 02ShyDog

The directory contains almost one thousand files. Their extensions are misleading, so checking names such as `*.png` is not enough.

```bash
cd '/home/ctf/go_to_opt/Videos/Shy dog'
file -b -- ./* | sort | uniq -c | sort -nr | head -20
```

Most entries are generic data. Some random byte sequences are misidentified as other exotic formats, but exactly one file has a normal PNG signature:

```bash
file -- ./* | grep 'PNG image data'
```

Output:

```text
./Backup_Maybe_Dog_87ff754c.png: PNG image data, 150 x 200, 8-bit colormap, non-interlaced
```

### Result

```text
/home/ctf/go_to_opt/Videos/Shy dog/Backup_Maybe_Dog_87ff754c.png
```

## 02SpitoonDog

### Finding the instructions

The executable has execute permission but no read permission. Instead of reverse engineering it, I check whether it has a manual page:

```bash
man -w spitoon
MANPAGER=cat man spitoon
```

The man page describes the complete dialogue and explains that the program expects a raw `SIGINT` during the second response.

### Correct interaction

```bash
cd /home/ctf/go_to_opt/Programs
./spitoon
```

For the first prompt, I enter this line and press Enter:

```text
How tough am I? How tough am I?! I ran 75 of linux programs this lab
```

The program responds with:

```text
Yea, so?
```

I type the following text:

```text
Without 75 errors
```

I do not press Enter. I immediately press `Ctrl+C`. The terminal sends `SIGINT`, and the program's signal handler accepts the response.

The program prints:

```text
Right this way sir: /regular_paw_storage/4adb966dc73b1e12/Spitoon_dog.png
```

### Result

```text
/regular_paw_storage/4adb966dc73b1e12/Spitoon_dog.png
```

## 03RestoreDog

### Finding the recovery data

```bash
ls -la /home/ctf/go_to_opt/Doguments
cat /home/ctf/go_to_opt/Doguments/crashed.txt
```

The directory contains `.crashed.txt.swp`, a Vim swap file. `crashed.txt` provides the encryption key:

```text
d1e73a1e47da6d43
```

### Recovering the Vim buffer

```bash
cd /home/ctf/go_to_opt
vim -r Doguments/crashed.txt
```

Vim reports that it found `Doguments/.crashed.txt.swp` and asks for the encryption key. I enter:

```text
d1e73a1e47da6d43
```

After the `Recovery completed` message, I press Enter to view the restored buffer. It contains:

```text
/regular_paw_storage/zv6cm92/Restore_dog.png
```

I quit without overwriting the original file:

```vim
:q!
```

### Result

```text
/regular_paw_storage/zv6cm92/Restore_dog.png
```
