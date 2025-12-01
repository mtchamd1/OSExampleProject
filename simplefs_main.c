#include "proj5structs.h"
#include <errno.h>


typedef struct img {
  simfs_superblock_t msb;
  simfs_file_t files[256];
  simfs_superblock_t bsb;
} img_t;


static struct simfs_file *find_file(const char *path){

	const char *filename = path;
	if(path[0] == '/'){
		filename = path + 1;
	}

	for(int i = 0; i < 256; i++){
		if(strcmp(files[i]->name, filename) == 0){
			return files[i];
		}
	}
	return NULL;
}

static void *fuse_init(struct fuse_conn_info *conn, struct fuse_config *cfg){

	(void) conn;
	(void) cfg;

	return NULL;
}


static int fuse_getattr(const char *path, struct stat *buf, struct fuse_file_info *fi){

	struct simfs_file *file = find_file(path); 

        if (file == NULL){ 
                return -ENOENT;
        }

	fi->fh = (uint64_t)(uintptr_t)file;

	(void) fi;
	int res = 0;

	memset(buf, 0, sizeof(struct stat));
	if(strcmp(path, "/") == 0){
		buf->st_mode = S_IFDIR | 0755;
		buf->st_nlink = 2;
	}

	else if(strcmp(path + 1, file->name) == 0){
		buf->st_mode = S_IFREG | 0444;
		buf->st_nlink = 1;
		buf->st_size = file->data_bytes;
	}

	else{
		res = -ENOENT;
	}

	return res;
}

static int fuse_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi, enum fuse_readdir_flags flags){

	struct simfs_file *file = (struct simfs_file *)(uintptr_t)fi->fh;
	(void) offset;
	(void) fi;
	(void) flags;

	if(strcmp(path, "/") != 0){
		return -ENOENT;
	}

	filler(buf, ".", NULL, 0, FUSE_FILL_DIR_PLUS);
	filler(buf, "..", NULL, 0, FUSE_FILL_DIR_PLUS);
	filler(buf, file->name, NULL, 0, FUSE_FILL_DIR_PLUS);

	return 0;

}

static int fuse_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi){

	size_t len;
	(void) fi;

	struct simfs_file *file = (struct simfs_file *)(uintptr_t)fi->fh;

	if(strcmp(path + 1, file->name) != 0){
		return -ENOENT;
	}

	len = strlen(file->name);
	if((size_t)offset < len){
		if(offset + size > len){
			size = len - offset;
		}
		memcpy(buf, file->data + offset, size);
	}else{
		size = 0;
	}

	return size;
}

static int fuse_open(const char *path, struct fuse_file_info *fi){

	struct simfs_file *file = find_file(path);

	if (file == NULL){
		return -ENOENT;
	}

	fi->fh = (uint64_t)(uintptr_t)file;

	if(strcmp(path + 1, file->name) != 0){
		return -ENOENT;
	}

	if((fi->flags & O_ACCMODE) != O_RDONLY){
		return -EACCES;
	}

	return 0;
}

static int fuse_create(const char *path, mode_t mode, struct fuse_file_info *fi){
  return NULL;
}

static int fuse_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi){
  struct simfs_file *file = (struct simfs_file *)(uintptr_t)fi->fh;

  if((size_t)offset + size > 1024){
    return -EFBIG;
  }

  memcpy(file->data + offset, buf, size);
  if((size_t)offset + size > file->data_bytes){
    file->data_bytes = offset + size;
  } 

  return size;
}

static int fuse_unlink(const char *path){
  struct simfs_file *file = find_file(path);
  if(file == NULL){
    return -ENOENT;
  }

  memset(file, 0, sizeof(struct simfs_file));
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

	img_t *current_img;
	files = current_img->files;
  // FUSE doesnt care about the filesystem image.
  // hence, knowing that the first argument isnt valid we skip over it.
  return fuse_main(--argc, ++argv, &simfs_operations, NULL);
}
