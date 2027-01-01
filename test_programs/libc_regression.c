#include <errno.h>
#include <stdio.h>
#define __USE_CLIB2_ALLOCA
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <proto/dos.h>

static int cleanup_state;
static int failures;

void clib3_configure(void)
{
    const char *args = (const char *)GetArgStr();

    if (args) {
        args += strspn(args, " \t");
        if (strncmp(args, "slab", 4) == 0 &&
            (args[4] == '\0' || strchr(" \t\r\n", args[4])))
            __slab_max_size = 4096;
    }
}

#ifdef CLIB3_TEST_TRACE
#define TRACE(condition) puts(condition)
#else
#define TRACE(condition) ((void)0)
#endif

#define CHECK(condition) \
    do { \
        TRACE(#condition); \
        if (!(condition)) { \
            printf("FAIL %s:%d: %s (errno %d)\n", __func__, __LINE__, #condition, errno); \
            ++failures; \
        } \
    } while (0)

static void check_strings(void)
{
    char text[32];
    char transformed[32];
    char tokens[] = "alpha,,beta gamma";
    char other_tokens[] = "red:blue";
    char *duplicate;
    char *limited;
    char *state = NULL;
    char *token;
    const char *repeated = "abca";

    CHECK(strcpy(text, "abc") == text);
    CHECK(strcat(text, "def") == text);
    CHECK(strlen(text) == 6);
    CHECK(strnlen(text, 3) == 3 && strnlen(text, sizeof(text)) == 6);
    CHECK(strcmp(text, "abcdef") == 0 && strcmp(text, "abcdeg") < 0);
    CHECK(strncmp(text, "abcXYZ", 3) == 0);
    CHECK(strchr(text, 'd') == text + 3 && strchr(text, 0) == text + 6);
    CHECK(strrchr(repeated, 'a') == repeated + 3);
    CHECK(index(repeated, 'a') == repeated && rindex(repeated, 'a') == repeated + 3);
    CHECK(strstr(text, "cde") == text + 2 && strstr(text, "xyz") == NULL);
    CHECK(strspn(text, "cba") == 3 && strcspn(text, "ed") == 3);
    CHECK(strpbrk(text, "ed") == text + 3);

    CHECK(memmove(text + 1, text, 7) == text + 1);
    CHECK(memcmp(text, "aabcdef", 8) == 0);
    CHECK(memmove(text, text + 1, 7) == text);
    CHECK(memchr(text, 'f', 6) == text + 5);
    CHECK(memcpy(transformed, text, 7) == transformed);
    bcopy(transformed, text + 1, 7);
    CHECK(bcmp(text + 1, "abcdef", 7) == 0);
    bzero(transformed, 7);
    CHECK(memcmp(transformed, "\0\0\0\0\0\0", 7) == 0);
    CHECK(memset(transformed, 'x', 4) == transformed && memcmp(transformed, "xxxx", 4) == 0);

    CHECK(strncpy(text, "ab", 4) == text && memcmp(text, "ab\0", 4) == 0);
    CHECK(strncat(text, "cdef", 2) == text && strcmp(text, "abcd") == 0);
    CHECK(strlcpy(text, "abcdef", 4) == 6 && strcmp(text, "abc") == 0);
    CHECK(strlcat(text, "def", 5) == 6 && strcmp(text, "abcd") == 0);
    CHECK(strcasecmp(text, "ABCD") == 0 && strncasecmp(text, "ABxy", 2) == 0);
    CHECK(ffs(0x10) == 5 && ffs(0) == 0);
    CHECK(strcoll("abc", "abd") < 0);
    CHECK(strxfrm(transformed, "abc", sizeof(transformed)) == 3 && strcmp(transformed, "abc") == 0);

    CHECK(strerror(ENOENT) != NULL && *strerror(ENOENT) != '\0');
    CHECK(strerror_r(ENOENT, text, sizeof(text)) == 0 && strcmp(text, strerror(ENOENT)) == 0);
    duplicate = strdup("duplicate");
    limited = strndup("limited", 3);
    CHECK(duplicate && strcmp(duplicate, "duplicate") == 0);
    CHECK(limited && strcmp(limited, "lim") == 0);
    free(duplicate);
    free(limited);

    token = strtok(tokens, ", ");
    CHECK(token && strcmp(token, "alpha") == 0);
    token = strtok_r(other_tokens, ":", &state);
    CHECK(token && strcmp(token, "red") == 0);
    token = strtok(NULL, ", ");
    CHECK(token && strcmp(token, "beta") == 0);
    token = strtok_r(NULL, ":", &state);
    CHECK(token && strcmp(token, "blue") == 0);
    token = strtok(NULL, ", ");
    CHECK(token && strcmp(token, "gamma") == 0 && strtok(NULL, ", ") == NULL);
    CHECK(strtok_r(NULL, ":", &state) == NULL);
}

static void check_vformat(FILE *stream, const char *format, ...)
{
    char buffer[12];
    char *allocated = NULL;
    va_list args;

    va_start(args, format);
    CHECK(vsprintf(buffer, format, args) == 3 && strcmp(buffer, "42\n") == 0);
    va_end(args);

    va_start(args, format);
    CHECK(vsnprintf(buffer, sizeof(buffer), format, args) == 3 && strcmp(buffer, "42\n") == 0);
    va_end(args);

    va_start(args, format);
    CHECK(vasprintf(&allocated, format, args) == 3 && allocated && strcmp(allocated, "42\n") == 0);
    va_end(args);
    free(allocated);

    va_start(args, format);
    CHECK(vfprintf(stream, format, args) == 3);
    va_end(args);

    va_start(args, format);
    CHECK(vprintf(format, args) == 3);
    va_end(args);
}

static int scan_file(FILE *stream, const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vfscanf(stream, format, args);
    va_end(args);
    return count;
}

static int scan_string(const char *text, const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vsscanf(text, format, args);
    va_end(args);
    return count;
}

static int scan_input(const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vscanf(format, args);
    va_end(args);
    return count;
}

static void check_stdio_format(void)
{
    static const char expected[] = "clib3 -17 1234567890123 1.25\n";
    char text[64];
    char short_text[5];
    char word[8];
    char *allocated = NULL;
    int number;
    long long wide;
    double fraction;
    FILE *stream;

    CHECK(snprintf(text, sizeof(text), "%s %d %lld %.2f\n", "clib3", -17,
                   1234567890123LL, 1.25) == sizeof(expected) - 1);
    CHECK(strcmp(text, expected) == 0);
    CHECK(snprintf(short_text, sizeof(short_text), "%s", "abcdef") == 6);
    CHECK(strcmp(short_text, "abcd") == 0);
    CHECK(sscanf(text, "%7s %d %lld %lf", word, &number, &wide, &fraction) == 4 &&
          strcmp(word, "clib3") == 0 && number == -17 && wide == 1234567890123LL && fraction == 1.25);
    CHECK(sprintf(text, "%d", 42) == 2 && strcmp(text, "42") == 0);
    CHECK(scan_string(text, "%d", &number) == 1 && number == 42);
    CHECK(asprintf(&allocated, "%s%d", "value=", 42) == 8 && allocated && strcmp(allocated, "value=42") == 0);
    free(allocated);

    stream = tmpfile();
    CHECK(stream != NULL);
    if (!stream)
        return;

    check_vformat(stream, "%d\n", 42);
    CHECK(fprintf(stream, "%s %d\n", "value", 73) == 9);
    rewind(stream);
    CHECK(scan_file(stream, "%d", &number) == 1 && number == 42);
    CHECK(fscanf(stream, "%7s %d", word, &number) == 2 && strcmp(word, "value") == 0 && number == 73);
    CHECK(fclose(stream) == 0);
}

static void check_stdio_stream(void)
{
    FILE *stream = tmpfile();
    char text[16];
    char buffer[BUFSIZ];
    char *line = NULL;
    size_t capacity = 0;
    fpos_t position = { 0 };

    CHECK(stream != NULL);
    if (!stream)
        return;

    CHECK(setvbuf(stream, buffer, _IOFBF, sizeof(buffer)) == 0);
    CHECK(fputc('a', stream) == 'a');
    CHECK((putc)('b', stream) == 'b');
    CHECK((putc_unlocked)('c', stream) == 'c');
    CHECK(__flush(stream) == 'c');
    CHECK(fputs(",de\n", stream) >= 0);
    CHECK(fwrite("fgh", 1, 3, stream) == 3);
    CHECK(fflush(stream) == 0 && ftell(stream) == 10);
    CHECK(fseek(stream, 0, SEEK_SET) == 0);
    CHECK(fgetc(stream) == 'a' && ungetc('X', stream) == 'X');
    CHECK((getc)(stream) == 'X' && (getc_unlocked)(stream) == 'b');
    CHECK(__unlockfile(stream, fgetc(stream)) == 'c');
    CHECK(fgetpos(stream, &position) == 0);
    CHECK(fread(text, 1, 4, stream) == 4 && memcmp(text, ",de\n", 4) == 0);
    CHECK(fsetpos(stream, &position) == 0);
    CHECK(fgets(text, sizeof(text), stream) == text && strcmp(text, ",de\n") == 0);

    CHECK(fseeko(stream, 0, SEEK_SET) == 0 && ftello(stream) == 0);
    CHECK(getdelim(&line, &capacity, ',', stream) == 4 && line && strcmp(line, "abc,") == 0);
    CHECK(getline(&line, &capacity, stream) == 3 && line && strcmp(line, "de\n") == 0);
    CHECK(getline(&line, &capacity, stream) == 3 && line && strcmp(line, "fgh") == 0);
    CHECK(getline(&line, &capacity, stream) == -1 && (feof)(stream) && !(ferror)(stream));
    (clearerr)(stream);
    CHECK(!(feof)(stream) && !(ferror)(stream));
    free(line);
    CHECK(fclose(stream) == 0);
}

static void check_stdio_files(void)
{
    char path[L_tmpnam];
    char renamed[L_tmpnam];
    char text[32];
    FILE *stream;
    int fd;
    int number;

#if CLIB3_WITH_UNIX
    CHECK(ctermid(text) == text && strcmp(text, "CONSOLE:") == 0);
#endif
    if (!tmpnam(path) || !tmpnam(renamed)) {
        CHECK(0 && "tmpnam");
        return;
    }
    CHECK(strcmp(path, renamed) != 0);

    stream = fopen(path, "w");
    CHECK(stream != NULL);
    if (!stream)
        return;
    setbuf(stream, NULL);
    CHECK(fputs("ABC\n17 42\n", stream) >= 0);
    CHECK(fclose(stream) == 0);
    CHECK(rename(path, renamed) == 0);

    stream = fopen(renamed, "r");
    CHECK(stream != NULL);
    if (!stream)
        return;
    fd = dup(fileno(stream));
    CHECK(fd >= 0);
    CHECK(fclose(stream) == 0);
    if (fd >= 0) {
        stream = fdopen(fd, "r");
        CHECK(stream != NULL);
        if (stream) {
            CHECK(fgetc(stream) == 'A');
            CHECK(fputc('X', stream) == EOF && (ferror)(stream));
            (clearerr)(stream);
            CHECK(!(ferror)(stream));
            CHECK(pclose(stream) == 0);
        } else {
            close(fd);
        }
    }

    /* Read gets() only from this fixed, bounded test fixture. */
    stream = freopen(renamed, "r", stdin);
    CHECK(stream == stdin && stream != NULL);
    if (stream) {
        CHECK((getchar)() == 'A' && (getchar_unlocked)() == 'B');
        CHECK(gets(text) == text && strcmp(text, "C") == 0);
        CHECK(scanf("%d", &number) == 1 && number == 17);
        CHECK(scan_input("%d", &number) == 1 && number == 42);
        CHECK(fclose(stream) == 0);
    }
    CHECK(remove(renamed) == 0);

    CHECK(putchar('X') == 'X' && (putchar)('Y') == 'Y');
    CHECK((putchar_unlocked)('\n') == '\n');
    CHECK(printf("%s\n", "printf OK") == 10);
    errno = ENOENT;
    perror("clib3 expected perror");
    errno = 0;
    stream = popen("Echo clib3-pipe", "r+");
    CHECK(!stream && errno == EINVAL);
    if (stream)
        pclose(stream);
}

static int compare_ints(const void *left, const void *right)
{
    return *(const int *)left - *(const int *)right;
}

static int count_slab_line(void *context, const char *line, size_t length)
{
    unsigned int *count = context;

    CHECK(line && length > 0);
    ++*count;
    return 0;
}

static int check_slab(const struct __slab_usage_information *info)
{
    CHECK(info != NULL);
    return 0;
}

static int check_slab_allocation(const struct __slab_allocation_information *info)
{
    CHECK(info != NULL);
    return 0;
}

static int check_slab_api(void)
{
    unsigned int slab_lines = 0;
    void *small = malloc(16);
    void *large = malloc(8192);

    CHECK(small && large);
    CHECK(__slab_max_size == 4096);
    __get_slab_usage(check_slab);
    __get_slab_allocations(check_slab_allocation);
    __get_slab_stats(&slab_lines, count_slab_line);
    CHECK(slab_lines > 0);
    free(small);
    free(large);
    __decay_unused_slabs();
    __free_unused_slabs();
    if (failures)
        return 20;
    puts("slab allocator OK");
    return 0;
}

static void check_stdlib(void)
{
    unsigned char *data = calloc(32, 1);
    unsigned char *heap = malloc(16);
    unsigned char *stack = alloca(16);
    unsigned char *resized;
    const unsigned char zero[32] = { 0 };
    unsigned int seed = 42;
    unsigned int same_seed = 42;
    int values[] = { 9, -4, 3, 0 };
    const int key = 3;
    int number;
    char *end;
    char multibyte[8];
    wchar_t wide[8];
    wchar_t character;
    void *aligned = NULL;
    div_t parts = div(-17, 5);
    ldiv_t long_parts = ldiv(17L, 5L);
    lldiv_t big_parts = lldiv(1234567890123LL, 10LL);

    CHECK(data && memcmp(data, zero, sizeof(zero)) == 0);
    CHECK(heap && stack);
    if (heap && stack) {
        memset(heap, 42, 16);
        memcpy(stack, heap, 16);
        CHECK(stack[0] == 42 && stack[15] == 42);
    }
    free(heap);
    if (data) {
        memset(data, 0x5a, sizeof(zero));
        resized = realloc(data, 8192);
        CHECK(resized != NULL);
        if (resized) {
            unsigned char expected[sizeof(zero)];
            memset(expected, 0x5a, sizeof(expected));
            CHECK(memcmp(resized, expected, sizeof(expected)) == 0);
            data = resized;
        }
        free(data);
    }
    heap = aligned_alloc(32, 64);
    CHECK(heap && (size_t)heap % 32 == 0);
    free(heap);
    CHECK(posix_memalign(&aligned, 32, 47) == 0);
    CHECK(aligned && (size_t)aligned % 32 == 0);
    free(aligned);

    qsort(values, sizeof(values) / sizeof(values[0]), sizeof(values[0]), compare_ints);
    CHECK(values[0] == -4 && values[1] == 0 && values[2] == 3 && values[3] == 9);
    CHECK(bsearch(&key, values, sizeof(values) / sizeof(values[0]), sizeof(values[0]), compare_ints) == &values[2]);
    CHECK(abs(-17) == 17 && labs(-17L) == 17L && llabs(-1234567890123LL) == 1234567890123LL);
    CHECK(parts.quot == -3 && parts.rem == -2);
    CHECK(long_parts.quot == 3 && long_parts.rem == 2);
    CHECK(big_parts.quot == 123456789012LL && big_parts.rem == 3);

    CHECK(strtol(" -0x2ax", &end, 0) == -42 && strcmp(end, "x") == 0);
    CHECK(strtoul("52x", &end, 8) == 42 && strcmp(end, "x") == 0);
    CHECK(strtoll("-1234567890123x", &end, 10) == -1234567890123LL && strcmp(end, "x") == 0);
    CHECK(strtoull("1234567890123x", &end, 10) == 1234567890123ULL && strcmp(end, "x") == 0);
    CHECK(atoi(" -42") == -42 && atol("42") == 42L && atoll("-1234567890123") == -1234567890123LL);
    CHECK(atof("1.5") == 1.5);
    CHECK(strtod(" 1.25tail", &end) == 1.25 && strcmp(end, "tail") == 0);
    CHECK(strtof("1.5tail", &end) == 1.5f && strcmp(end, "tail") == 0);

    srand(67);
    number = rand();
    srand(67);
    CHECK(number == rand() && number >= 0 && number <= RAND_MAX);
    number = rand_r(&seed);
    CHECK(number == rand_r(&same_seed) && seed == same_seed);

    CHECK(mblen("A", 1) == 1);
    CHECK(mbtowc(&character, "A", 1) == 1 && character == L'A');
    CHECK(wctomb(multibyte, L'B') == 1 && multibyte[0] == 'B');
    CHECK(mbstowcs(wide, "abc", 8) == 3 && wide[2] == L'c' && wide[3] == 0);
    CHECK(wcstombs(multibyte, L"abc", sizeof(multibyte)) == 3 && strcmp(multibyte, "abc") == 0);
    CHECK(system(NULL) != 0);
}

static void check_stdlib_files(void)
{
    char temporary[] = "clib3-file-XXXXXX";
    char directory[] = "clib3-dir-XXXXXX";
    char name[] = "clib3-name-XXXXXX";
    const char *value;
    int fd;

    CHECK(mktemp(name) == name && strcmp(name, "clib3-name-XXXXXX") != 0);
    fd = mkstemp(temporary);
    CHECK(fd >= 0);
    if (fd >= 0) {
        CHECK(close(fd) == 0);
        CHECK(remove(temporary) == 0);
    }
    if (mkdtemp(directory)) {
        CHECK(strcmp(directory, "clib3-dir-XXXXXX") != 0 && remove(directory) == 0);
    } else {
        CHECK(0 && "mkdtemp");
    }

    CHECK(setenv("CLIB3_TEST_ENV", "first", 1) == 0);
    CHECK(setenv("CLIB3_TEST_ENV", "ignored", 0) == 0);
    value = getenv("CLIB3_TEST_ENV");
    CHECK(value && strcmp(value, "first") == 0);
    CHECK(putenv("CLIB3_TEST_ENV=second") == 0);
    value = getenv("CLIB3_TEST_ENV");
    CHECK(value && strcmp(value, "second") == 0);
    CHECK(unsetenv("CLIB3_TEST_ENV") == 0 && getenv("CLIB3_TEST_ENV") == NULL);
}

static void first_registered(void)
{
    if (cleanup_state == 1)
        cleanup_state = 2;
}

static void second_registered(void)
{
    if (cleanup_state == 0)
        cleanup_state = 1;
}

__attribute__((destructor))
static void verify_cleanup(void)
{
    if (cleanup_state == 2)
        puts("atexit LIFO and destructor OK");
}

static void unexpected_cleanup(void)
{
    puts("FAIL atexit ran on immediate termination");
}

static int check_shell(void)
{
    char text[32];
    FILE *stream;

    CHECK(system("Echo clib3-system >NIL:") == 0);
    stream = popen("Echo clib3-pipe", "r");
    CHECK(stream != NULL);
    if (stream) {
        CHECK(fgets(text, sizeof(text), stream) && strcmp(text, "clib3-pipe\n") == 0);
        CHECK(pclose(stream) == 0);
    }
    if (failures)
        return 20;
    puts("system, popen and pclose OK");
    return 0;
}

int main(int argc, char **argv)
{
    const char *mode = argc == 2 ? argv[1] : "";
    int returning = !*mode;
    int previous_failures;

    setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
    puts("clib3 test started");
    if (strcmp(mode, "shell") == 0)
        return check_shell();
    if (strcmp(mode, "slab") == 0)
        return check_slab_api();

    if (strcmp(mode, "_exit") == 0 || strcmp(mode, "_Exit") == 0 || strcmp(mode, "abort") == 0) {
        if (atexit(unexpected_cleanup) != 0)
            return 21;
        printf("Calling %s\n", mode);
        fflush(stdout);
        if (strcmp(mode, "_exit") == 0)
            _exit(6);
        if (strcmp(mode, "_Exit") == 0)
            _Exit(7);
        abort();
        puts("FAIL termination function returned");
        return 21;
    }

    if (returning || strcmp(mode, "string") == 0) {
        check_strings();
        if (!failures)
            puts("string.h OK");
    }

    if (returning || strcmp(mode, "stdio") == 0) {
        previous_failures = failures;
        check_stdio_format();
        check_stdio_stream();
        check_stdio_files();
        if (failures == previous_failures)
            puts("stdio.h OK");
    }

    if (returning || strcmp(mode, "stdlib") == 0) {
        previous_failures = failures;
        check_stdlib();
        check_stdlib_files();
        if (failures == previous_failures)
            puts("stdlib.h OK");
    }

    CHECK(atexit(first_registered) == 0);
    CHECK(atexit(second_registered) == 0);

    if (failures)
        return 20;
    if (strcmp(mode, "exit") == 0) {
        puts("Calling exit");
        exit(5);
    }
    return 0;
}
