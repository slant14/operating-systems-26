## 01BackgroundDog
```bash
jobs
```
```bash
fg /usr/local/bin/background_dog /tmp/bgdog
```
flag - /regular_paw_storage/8f344647c7ac7de1/Background_dog.png
## 01CatDog 
```bash
cd Pictures
cat ./Cat_dog_top ./Cat_dog_bottom > ./Cat_dog.png
```
## 01CompileDog
```bash
cd Programs
gcc compile_dog.c -o output
./output
```
## 01EditDog 
```bash
cd Doguments
nano ./EDITME
```
"add some symbols"
## 01HelloDog
flag - /home/ctf/go_to_opt/hoi_:3.png
## 01TailheadedDog
```bash
cd Downloads
# check start of path 
nano dog.log
# check end of path
cat dog.log
```
## 02Mute_Dog
```bash
cd Programs
./mute_dog &> err.txt
cat err.txt
```
## 02Rem_Dog
```bash
cd Doguments/unsorted
grep -l -i "d8888888888b." * | xargs rm
# d8888888888b. is a part of angry dog ascii art
```
## 02ScatteredDog
```bash
cd Videos/'Scattered dog'
seq -50 49 | xargs -I {} cat -- "{}" > merged.png
```
## 02ShyDog
```bash
cd Videos/'Shy dog'
file * | head -20
```
choose file which is an actual image - Backup_Maybe_Dog_4e73ebe1.png
## 02SpitoonDog
```bash
cd Programs
man ./spitoon
# Follow manual
./spitoon
```