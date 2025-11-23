#include "proj5structs.h"


static void *fuse_init(struct fuse_conn_info *conn, struct fuse_config *cfg){

	(void) conn;
	(void) cfg;
	
	return NULL;
}


static int fuse_getattr(const char *path, struct stat *buf, struct simfs_file *fi){

	(void) fi;
	int res = 0;

	memset(buf, 0, sizeof(struct stat));
	if(strcmp(path, "/") == 0){
		buf->st_mode = S_IFDIR | 0755;
		buf->st_nlink = 2;
	}

	else if(strcmp(path + 1, fi->name) == 0){
		buf->st_mode = S_IFREG | 0444;
		buf->st_nlink = 1;
		buf->st_size = fi->data_bytes;
	}

	else{
		res = -ENOENT;
	}

	return res;
}

static int fuse_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct simfs_file *fi, enum fuse_readdir_flags flags){

	(void) offset;
	(void) fi;
	(void) flags;

	if(strcmp(path, "/") != 0){
		return -ENOENT;
	}

	filler(buf, ".", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
	filler(buf, "..", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
	filler(buf, fi->name, NULL, 0, FUSE_FILL_DIR_DEFAULTS);

	return 0;

}

static int fuse_read(const char *path, char *buf, size_t size, off_t offset, struct simfs_filen *fi){

	size_t len;
	(void) fi;

	if(strcmp(path + 1, fi->name) != 0){
		return -ENOENT;
	}

	len = strlen(fi->name);
	if(offset < len){
		if(offset + size > len){
			size = len - offset;
		}
		memcpy(buf, fi->data + offset, size);
	}else{
		size = 0;
	}

	return size;
}

static int fuse_open(const char *path, struct simfs_file *fi){

	if(strcmp(path + 1, fi->name) != 0){
		return -ENOENT;
	}

	if(fi->inuse & O_ACCMODE) != O_RDONLY){
		return -EACCES;
	}

	return 0;
}


// TODO: fill out each of these!
static struct fuse_operations simfs_operations = {
  .init       = fuse_init,
  .getattr    = fuse_getattr,
  .readdir    = fuse_readdir,
  .read       = fuse_read,
  .open       = fuse_open,
  .create     = NULL,
  .write      = NULL,
  .unlink     = NULL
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

  // FUSE doesnt care about the filesystem image.
  // hence, knowing that the first argument isnt valid we skip over it.
  return fuse_main(--argc, ++argv, &simfs_operations, NULL);
}
