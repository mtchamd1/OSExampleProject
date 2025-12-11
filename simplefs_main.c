#include "proj5structs.h"
#include <errno.h>
#include <sys/mman.h>
#include <sys/stat.h>

typedef struct img {
  simfs_superblock_t msb;
  simfs_file_t files[256];
  simfs_superblock_t bsb;
} img_t;

img_t *img;
//img->msb.signature = htons("single-level-fs\0");
//img->msb.version = htons(1);

//helper to encode/decode
void magic_cpy(char *dest, const char *src, size_t size){
//	char * dest = (char*) dest;
//	const char *src = (const char *) src;
	printf("MAGIC NUMBR: %d\n", ntohs(img->msb.magic));
	for(size_t i = 0; i < size; i++){
		dest[i] = src[i] ^ ntohs(img->msb.magic);
	}
}

//helper to find specific file
static struct simfs_file *find_file(const char *path){

	const char *filename = path;
	if(path[0] == '/'){
		filename = path + 1;
	}

	for(int i = 0; i < 256; i++){
		if(img->files[i].inuse == 1 && strcmp(img->files[i].name, filename) == 0){
			return &img->files[i];
		}
	}
	return NULL;
}

//helper to update time
void update_time(const char *path){

	struct simfs_file *file = find_file(path);

	//get time
        time_t now = time(NULL);
        struct tm *t = localtime(&now);

        //variables to populate the date
        uint16_t year = htons(t->tm_year + 1900);
        uint16_t month = htons(t->tm_mon + 1);
        uint16_t day = htons(t->tm_mday);

     /*   year = htons(year);
        month = htons(month);
        day = htons(day);
*/
	//update file
	file->date_created[0] = year;
        file->date_created[1] = month;
        file->date_created[2] = day;

}

//helper for checking # inuse
uint16_t get_inuse(){

	uint16_t inuse = 0;
	for(int i = 0; i < 256; i++){
                if(img->files[i].inuse == 1){
                        inuse++;
                }
        }
        return inuse;
}


static void *fuse_init(struct fuse_conn_info *conn, struct fuse_config *cfg){

	(void) conn;
	(void) cfg;
	printf("Filesystem mounted.\n");

	uint8_t sign[16] = "single-level-fs\0";
        memcpy(img->msb.signature, sign, sizeof(img->msb.signature));
        //img->msb.signature = sign;
        img->msb.version = htons(1);

	return img;
}


static int fuse_getattr(const char *path, struct stat *buf, struct fuse_file_info *fi){

	(void) fi;
	int res = 0;

	memset(buf, 0, sizeof(struct stat));
	if(strcmp(path, "/") == 0){
		buf->st_mode = S_IFDIR | 0755;
		buf->st_nlink = 2;
		return res;
	}


	struct simfs_file *file = find_file(path);
        if (file == NULL){ 
                return -ENOENT;
        }

	//get time values
	struct tm t = {0};
	t.tm_year = ntohs(file->date_created[0] - 1900);
	t.tm_mon = ntohs(file->date_created[1] - 1);
	t.tm_mday = ntohs(file->date_created[2]);
//	printf("DEBUG: Year=%d, Mon=%d, Day=%d\n", file->date_created[0], file->date_created[1], file->date_created[2]);

	time_t time = mktime(&t);

	buf->st_mode = S_IFREG | 0644;
	buf->st_nlink = 1;
	buf->st_size = file->data_bytes;
	buf->st_mtime = time;
	buf->st_atime = time;
	buf->st_ctime = time;


	return res;
}

static int fuse_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi, enum fuse_readdir_flags flags){

	if(img == NULL) return -EIO;
	(void) offset;
	(void) fi;
	(void) flags;

	if(strcmp(path, "/") != 0){
		return -ENOENT;
	}

	filler(buf, ".", NULL, 0, FUSE_FILL_DIR_PLUS);
	filler(buf, "..", NULL, 0, FUSE_FILL_DIR_PLUS);
	for(int i = 0; i < 256; i++){
		if(img->files[i].inuse == 1){

			filler(buf, img->files[i].name, NULL, 0, FUSE_FILL_DIR_PLUS);
		}
	}

	return 0;

}

static int fuse_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi){

	size_t len;
	(void) fi;

	struct simfs_file *file = (struct simfs_file *)(uintptr_t)fi->fh;

	if(strcmp(path + 1, file->name) != 0){
		return -ENOENT;
	}

	len = strlen(file->data);
	if((size_t)offset < len){
		if(offset + size > len){
			size = len - offset;
		}
		magic_cpy(buf, file->data + offset, size);
	}else{
		size = 0;
	}
	printf("SIZE: %ld/n", size);
	return size;
}

static int fuse_open(const char *path, struct fuse_file_info *fi){

	struct simfs_file *file = find_file(path);
	fi->fh = (uint64_t)(uintptr_t)file;

	/*if (file == NULL){
		return -ENOENT;
	}


	if(strcmp(path + 1, file->name) != 0){
		return -ENOENT;
	}

	if((fi->flags & O_ACCMODE) != O_RDONLY){
		return -EACCES;
	}*/

	return 0;
}

static int fuse_create(const char *path, mode_t mode, struct fuse_file_info *fi){

	(void) mode;

	//length of filename
	size_t length = 24;

	//index of free space for file
	int fidx = -1;

	/*//get time
	time_t now = time(NULL);
	struct tm *t = localtime(&now);

	//variables to populate the date
        uint16_t year = t->tm_year + 1900;
        uint8_t month = t->tm_mon + 1;
        uint8_t day = t->tm_mday;

	year = htons(year);
	month = htons(month);
	day = htons(day);
*/
	//check if file exists
	struct simfs_file *file = find_file(path);
	if(file == NULL){
		for(int i = 0; i < 256; i++){
			if(img->files[i].inuse == 0){
				fidx = i;
				break;
			}
		}

		if(fidx == -1){
			return -ENOSPC;
		}

		file = &img->files[fidx];

		//metadata
		memset(file->name, 0, 24);
		memset(file->data, 0, 1024);
		if(strlen(path + 1) > 24){
			return -ENAMETOOLONG;
		}
		printf("MAGIC NUMBR: %d\n", ntohs(img->msb.magic));
		magic_cpy(file->name, path+1, length);
		file->inuse = 1;
		file->data_bytes = htons(0);
		file->uid = htons(getuid());
		file->gid = htons(getgid());
		update_time(path);
/*		file->date_created[0] = year;
		file->date_created[2] = month;
		file->date_created[3] = day;
*/
		fi->fh = (uint64_t)(uintptr_t)file;

		//update superblock
		img->msb.num_files = get_inuse();
		memcpy(&img->bsb, &img->msb, sizeof(simfs_superblock_t));
		printf("INUSE: %d\n", img->msb.num_files);
		printf("NAME: %s\n", file->name);
		return 0;
	}

	return -ENOSPC;
}


static int fuse_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi){

	(void) offset;
	struct simfs_file *file = (struct simfs_file *)(uintptr_t)fi->fh;


	if(fi->flags & O_APPEND){

	  	//check size
  		if(file->data_bytes + size > 1024){
    			return -EFBIG;
  		}

		//update
		magic_cpy(file->data + file->data_bytes, buf, size);
  		if(file->data_bytes + size > file->data_bytes){
    			file->data_bytes = file->data_bytes + size;
  		}


	} else{

		//overwrite
		if(size > 1024){
			return -EFBIG;
		}

		magic_cpy(file->data, buf, size);

		//update size
                file->data_bytes = size;
	}

	update_time(path);
	file->inuse = 1;
	img->msb.num_files = get_inuse();
	memcpy(&img->bsb, &img->msb, sizeof(simfs_superblock_t));
  	return size;
}

static int fuse_unlink(const char *path){

	struct simfs_file *file = find_file(path);
  	if(file == NULL){
    		return -ENOENT;
  	}

	//set everything to 0
  	memset(file, 0, sizeof(struct simfs_file));
	img->msb.num_files = get_inuse();
	memcpy(&img->bsb, &img->msb, sizeof(simfs_superblock_t));
//	printf("%d\n", img->msb.num_files);
  	return 0;
}

// TODO: fill out each of these!
static struct fuse_operations simfs_operations = {
  .init       = fuse_init,
  .getattr    = fuse_getattr,
  .readdir    = fuse_readdir,
  .read       = fuse_read,
  .open       = fuse_open,
  .create     = fuse_create,
  .write      = fuse_write,
  .unlink     = fuse_unlink
};


/**
 *  SimpleFS Main Loop. Objectives:
 *    1. load the file via the first argument passed to this program.
 *    2. store it somewhere in your program.
 *    3. fuse_main() will tell FUSE to start and readies your directory.
 *    4. this should return 1 if the filesystem image does not exist.
 *
 *  Syntax:
 *    simplefs_main <your_fs.img> <fuse_flags> <mount_point>
 *
 *  Where:
 *    - <your_fs.img> is the generated filesystem image you made.
 *    - <fuse_flags> are flags that FUSE recognizes. some may be -f for "foreground", and -d for "debug"
 *    - <mount_point> is a directory on your machine.
 * */
int main(int argc, char* argv[]) {

	int fd;
	fd = open(argv[1], O_RDWR);
	struct stat statbuf;
	fstat(fd, &statbuf);

	img = (img_t*)mmap(NULL, statbuf.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if(img == MAP_FAILED){
		perror("mmap didn't work");
		return 1;
	}

	img->bsb = img->msb;
  // FUSE doesnt care about the filesystem image.
  // hence, knowing that the first argument isnt valid we skip over it.
  return fuse_main(--argc, ++argv, &simfs_operations, NULL);
}

