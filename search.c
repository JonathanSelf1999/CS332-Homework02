#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/*
Name: Jonathan Self
BlazerID: JCSELF
Project #: 02 
to compile: make 
to run: ./search 
 */

 #ifndef PATH_MAX
 #define PATH_MAX 4096
 #endif

 typedef struct {
    int show_details;
    int use_size_filter;
    off_t maximum_size;
    int use_name_filter;
    const char *pattern;
    int maximum_depth;
    int use_type_filter;
    char type_filter;
 } SearchOptions;

 /*
 A function pointer of this type is passed to traverse_directory().
 This follows the callback-style design that is requested.
 */
typedef int (*EntryHandler)(const char *path,
                            const char *display_name,
                            const struct stat *info,
                            int depth, 
                            const SearchOptions *options);
static void print_usage(const char *program_name);
static int parse_nonnegative_long_long(const char *text, long long *value);
static void build_permissions(mode_t, char permissions[11]);
static int entry_matches(const char *name,
                         const struct stat *info,
                         int depth,
                         const SearchOptions *options);
static void print_indentation(int depth);
static void print_entry_name(const char *path,
                             const char *display_name,
                             const struct stat *info);
static int print_entry(const char *path,
                        const char *display_name,
                        const struct stat *info,
                        int depth,
                        const SearchOptions *options);
static int traverse_directory(const char *path,
                              const char *display_name,
                              int depth,
                              EntryHandler handler,
                              const SearchOptions *options);

int main(int argc, char *argv[])
{
    SearchOptions options = {0};
    const char *starting_directory = ".";
    int option;

    /*
    A leading '+' prevents getopt() from reordering arguments.
    The assignment examples place the directory last, so this keeps 
    option processing predictable on Linux and macOS.
    */
   while ((option = getopt(argc, argv, "+Ss:f:t:")) != -1){
    switch (option){
        case 'S':
            options.show_details = 1;
            break;
        case 's':{
            long long size_value;

            if (parse_nonnegative_long_long(optarg, &size_value) != 0){
                fprintf(stderr, "Error: -s requires a nonnegative file size. \n");
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }

            options.use_size_filter = 1;
            options.maximum_size = (off_t)size_value;
            break;
        }
        case 'f':{
            long long depth_value;

            options.use_name_filter = 1;
            options.pattern = optarg;

            if (optind >= argc ||
                parse_nonnegative_long_long(argv[optind], &depth_value) != 0 ||
                depth_value > INT_MAX){
                    fprintf(stderr, "Error -f requires a string pattern and a nonnegative depth.\n");
                    print_usage(argv[0]);
                    return EXIT_FAILURE;
                }

                options.maximum_depth = (int)depth_value;
                optind++;
                break;
        }

        case 't':
            if (strcmp(optarg, "f") != 0 && strcmp(optarg, "d") != 0){
                fprintf(stderr, "Error: -t must be followed by f or d.\n");
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }

            options.use_type_filter = 1;
            options.type_filter = optarg[0];
            break;

        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;

    }
}

    if (optind < argc){
        starting_directory = argv[optind];
        optind++;
    }

    if (optind < argc){
        fprintf(stderr, "Error: only one starting directory may be supllied.\n");
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (traverse_directory(starting_directory, starting_directory, 0, print_entry, & options) != 0){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

static void print_usage(const char *program_name)
{
    fprintf(stderr, "Usage: %s [-S] [-s bytes] [-f pattern depth] [-t f|d] [starting_directory]\n", program_name);
}

static int parse_nonnegative_long_long(const char *text, long long *value)
{
    char *end_pointer;
    long long parsed_value;

    if (text == NULL || *text == '\0') {
        return -1;
    }

    errno = 0;
    parsed_value = strtoll(text, &end_pointer, 10);

    if (errno != 0 || *end_pointer != '\0' || parsed_value < 0) {
        return -1;
    }

    *value = parsed_value;
    return 0;
}

static void build_permissions(mode_t mode, char permissions[11])
{
    permissions[0] = S_ISDIR(mode) ? 'd' :
                     S_ISLNK(mode) ? 'l' :
                     S_ISREG(mode) ? '-' : '?';

    permissions[1] = (mode & S_IRUSR) ? 'r' : '-';
    permissions[2] = (mode & S_IWUSR) ? 'w' : '-';
    permissions[3] = (mode & S_IXUSR) ? 'x' : '-';
    permissions[4] = (mode & S_IRGRP) ? 'r' : '-';
    permissions[5] = (mode & S_IWGRP) ? 'w' : '-';
    permissions[6] = (mode & S_IXGRP) ? 'x' : '-';
    permissions[7] = (mode & S_IROTH) ? 'r' : '-';
    permissions[8] = (mode & S_IWOTH) ? 'w' : '-';
    permissions[9] = (mode & S_IXOTH) ? 'x' : '-';
    permissions[10] = '\0';
}

static int entry_matches(const char *name,
                         const struct stat *info,
                         int depth,
                         const SearchOptions *options)
{
    off_t comparison_size = S_ISDIR(info->st_mode) ? 0 : info->st_size;

    if (options->use_size_filter &&
        comparison_size > options->maximum_size) {
        return 0;
    }

    if (options->use_name_filter) {
        if (depth > options->maximum_depth) {
            return 0;
        }

        if (strstr(name, options->pattern) == NULL) {
            return 0;
        }
    }

    if (options->use_type_filter) {
        if (options->type_filter == 'f' && !S_ISREG(info->st_mode)) {
            return 0;
        }

        if (options->type_filter == 'd' && !S_ISDIR(info->st_mode)) {
            return 0;
        }
    }

    return 1;
}

static void print_indentation(int depth)
{
    int i;

    for (i = 0; i < depth; i++) {
        putchar('\t');
    }
}

static void print_entry_name(const char *path,
                             const char *display_name,
                             const struct stat *info)
{
    printf("%s", display_name);

    if (S_ISLNK(info->st_mode)) {
        char target[PATH_MAX + 1];
        ssize_t target_length = readlink(path, target, PATH_MAX);

        if (target_length >= 0) {
            target[target_length] = '\0';
            printf(" (%s)", target);
        } else {
            printf(" (unable to read link)");
        }
    }
}

static int print_entry(const char *path,
                       const char *display_name,
                       const struct stat *info,
                       int depth,
                       const SearchOptions *options)
{
    char permissions[11];
    char time_buffer[64];
    struct tm time_parts;
    off_t displayed_size;

    if (!entry_matches(display_name, info, depth, options)) {
        return 0;
    }

    print_indentation(depth);
    print_entry_name(path, display_name, info);

    if (options->show_details) {
        displayed_size = S_ISDIR(info->st_mode) ? 0 : info->st_size;
        build_permissions(info->st_mode, permissions);

        if (localtime_r(&info->st_atime, &time_parts) == NULL ||
            strftime(time_buffer,
                     sizeof(time_buffer),
                     "%Y-%m-%d %H:%M:%S",
                     &time_parts) == 0) {
            strcpy(time_buffer, "unknown");
        }

        printf(" (size: %lld bytes, permissions: %s, last access: %s)",
               (long long)displayed_size,
               permissions,
               time_buffer);
    }

    putchar('\n');
    return 0;
}

static int traverse_directory(const char *path,
                              const char *display_name,
                              int depth,
                              EntryHandler handler,
                              const SearchOptions *options)
{
    struct stat info;
    DIR *directory;
    struct dirent *entry;
    int result = 0;

    if (lstat(path, &info) == -1) {
        fprintf(stderr, "search: cannot access '%s': %s\n",
                path, strerror(errno));
        return -1;
    }

    if (handler(path, display_name, &info, depth, options) != 0) {
        return -1;
    }

    /*
     * Symbolic links are printed but never followed. This prevents cycles.
     */
    if (!S_ISDIR(info.st_mode) || S_ISLNK(info.st_mode)) {
        return 0;
    }

    directory = opendir(path);
    if (directory == NULL) {
        fprintf(stderr, "search: cannot open directory '%s': %s\n",
                path, strerror(errno));
        return -1;
    }

    errno = 0;
    while ((entry = readdir(directory)) != NULL) {
        char child_path[PATH_MAX];
        int written;

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        written = snprintf(child_path,
                           sizeof(child_path),
                           "%s/%s",
                           path,
                           entry->d_name);

        if (written < 0 || (size_t)written >= sizeof(child_path)) {
            fprintf(stderr, "search: path is too long: %s/%s\n",
                    path, entry->d_name);
            result = -1;
            continue;
        }

        if (traverse_directory(child_path,
                               entry->d_name,
                               depth + 1,
                               handler,
                               options) != 0) {
            result = -1;
        }

        errno = 0;
    }

    if (errno != 0) {
        fprintf(stderr, "search: error reading directory '%s': %s\n",
                path, strerror(errno));
        result = -1;
    }

    if (closedir(directory) == -1) {
        fprintf(stderr, "search: cannot close directory '%s': %s\n",
                path, strerror(errno));
        result = -1;
    }

    return result;
}

