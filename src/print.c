#include "../include/print.h"

static void set_perm_str(mode_t, char[10]);
static char get_filetype_chr(mode_t);
static void print_username_from_uid(uid_t, size_t);
static size_t get_username_length_from_uid(uid_t);
static void print_groupname_from_gid(gid_t, size_t);
static size_t get_groupname_length_from_gid(gid_t);
static void print_mtime(time_t);
static void set_width(const t_filelist *, size_t *, size_t *, size_t *, size_t *);

void print_filelist(const t_filelist *fl, const t_options *options) {
  size_t nlink_width = 0, owner_width = 0, group_width = 0, filesize_width = 0;

  if (options->long_listing_format)
    set_width(fl, &nlink_width, &owner_width, &group_width, &filesize_width);

  if (options->long_listing_format) {
    blkcnt_t total = 0;

    for (size_t i = 0; i < fl->count; ++i)
      total += fl->files[i].stat.st_blocks;
    printf("total %jd\n", (intmax_t)total / 2);
  }

  for (size_t i = 0; i < fl->count; ++i) {
    const t_fileinfo *file = &fl->files[i];
    if (options->long_listing_format) {
      mode_t perm =
          file->stat.st_mode & (S_ISUID | S_ISGID | S_ISVTX | S_IRWXU | S_IRWXG | S_IRWXO);
      char perm_str[10];
      set_perm_str(perm, perm_str);
      printf("%c%s ", get_filetype_chr(file->stat.st_mode), perm_str);
      printf("%*ju ", (int)nlink_width, (uintmax_t)file->stat.st_nlink);
      print_username_from_uid(file->stat.st_uid, owner_width);
      print_groupname_from_gid(file->stat.st_gid, group_width);
      printf("%*jd ", (int)filesize_width, (intmax_t)file->stat.st_size);
      print_mtime(file->stat.st_mtime);
    }
    printf("%s", fl->files[i].name);
    if (i == fl->count - 1 || options->long_listing_format)
      printf("\n");
    else
      printf("  ");
  }
}

static void set_perm_str(mode_t perm, char str[10]) {
  memset(str, '-', 9);
  str[9] = '\0';

  if (perm & S_IRUSR)
    str[0] = 'r';
  if (perm & S_IWUSR)
    str[1] = 'w';
  if (perm & S_IXUSR)
    str[2] = 'x';

  if (perm & S_IRGRP)
    str[3] = 'r';
  if (perm & S_IWGRP)
    str[4] = 'w';
  if (perm & S_IXGRP)
    str[5] = 'x';

  if (perm & S_IROTH)
    str[6] = 'r';
  if (perm & S_IWOTH)
    str[7] = 'w';
  if (perm & S_IXOTH)
    str[8] = 'x';

  if (perm & S_ISUID)
    str[2] = (perm & S_IXUSR) ? 's' : 'S';
  if (perm & S_ISGID)
    str[5] = (perm & S_IXGRP) ? 's' : 'S';
  if (perm & S_ISVTX)
    str[8] = (perm & S_IXOTH) ? 't' : 'T';
}

static char get_filetype_chr(mode_t mode) {
  if (S_ISREG(mode))
    return '-';
  if (S_ISDIR(mode))
    return 'd';
  if (S_ISLNK(mode))
    return 'l';
  if (S_ISCHR(mode))
    return 'c';
  if (S_ISBLK(mode))
    return 'b';
  if (S_ISFIFO(mode))
    return 'p';
  if (S_ISSOCK(mode))
    return 's';
  return '?';
}

static void print_username_from_uid(uid_t uid, size_t width) {
  struct passwd *pw = getpwuid(uid);
  if (pw)
    printf("%-*s ", (int)width, pw->pw_name);
  else
    printf("%-*ju ", (int)width, (uintmax_t)uid);
}

static size_t get_username_length_from_uid(uid_t uid) {
  struct passwd *pw = getpwuid(uid);
  size_t len;
  if (pw)
    len = (size_t)snprintf(NULL, 0, "%s", pw->pw_name);
  else
    len = (size_t)snprintf(NULL, 0, "%ju", (uintmax_t)uid);
  return len;
}

static void print_groupname_from_gid(gid_t gid, size_t width) {
  struct group *gr = getgrgid(gid);
  if (gr)
    printf("%-*s ", (int)width, gr->gr_name);
  else
    printf("%-*ju ", (int)width, (uintmax_t)gid);
}

static size_t get_groupname_length_from_gid(gid_t gid) {
  struct group *gr = getgrgid(gid);
  size_t len;
  if (gr)
    len = (size_t)snprintf(NULL, 0, "%s", gr->gr_name);
  else
    len = (size_t)snprintf(NULL, 0, "%ju", (uintmax_t)gid);
  return len;
}

static void print_mtime(time_t mtime) {
  char buf[64];

  // TODO: 半年の判定をして表示を変える
  if (strftime(buf, sizeof(buf), "%b %e %H:%M", localtime(&mtime)) == 0)
    printf("%jd ", (intmax_t)mtime);
  else
    printf("%s ", buf);
}

static void set_width(const t_filelist *fl, size_t *nlink_width, size_t *owner_width,
                      size_t *group_width, size_t *filesize_width) {
  for (size_t i = 0; i < fl->count; ++i) {
    const t_fileinfo *file = &fl->files[i];
    *nlink_width =
        max(*nlink_width, (size_t)snprintf(NULL, 0, "%ju", (uintmax_t)file->stat.st_nlink));
    *owner_width = max(*owner_width, get_username_length_from_uid(file->stat.st_uid));
    *group_width = max(*group_width, get_groupname_length_from_gid(file->stat.st_gid));
    *filesize_width =
        max(*filesize_width, (size_t)snprintf(NULL, 0, "%jd", (intmax_t)file->stat.st_size));
  }
}
