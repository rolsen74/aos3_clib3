#
# $Id: GNUmakefile.68k,v 1.107 2010-10-20 13:50:16 obarthel Exp $
#
# :ts=8
#

##############################################################################

############################################
# find out the HOST operating system
# on which this makefile is run (default to AmigaOS)
HOST ?= $(shell uname)
ifeq ($(HOST),)
  HOST = AmigaOS
endif

BUILD_MAKEFILE = /makefile
ifneq ($(HOST), AmigaOS)
   BUILD_MAKEFILE = ../makefile
endif

# Keep the sources and build outputs together under src/.
ifneq ($(CLIB3_IN_SRC),1)
.DEFAULT_GOAL := all
.PHONY: all $(MAKECMDGOALS) build_src

all $(filter-out all shared shared-test,$(MAKECMDGOALS)): build_src ;

build_src:
	$(MAKE) -C src -f $(BUILD_MAKEFILE) CLIB3_IN_SRC=1 $(filter-out build_src shared shared-test,$(MAKECMDGOALS))
ifneq ($(and $(filter realclean,$(MAKECMDGOALS)),$(filter-out AmigaOS,$(HOST))),)
	$(MAKE) -C shared clean
endif

.PHONY: shared shared-test
ifneq ($(filter-out shared shared-test,$(MAKECMDGOALS)),)
shared: build_src
endif

shared:
	$(MAKE) -C src -f $(BUILD_MAKEFILE) CLIB3_IN_SRC=1 HUNK_LISTS=1 lib/libb/libm.a
	$(MAKE) -C shared

shared-test: shared
	$(MAKE) -C shared test

else

CC = gcc
AR = ar -q
RANLIB = ranlib
COPY = copy clone buf=0
DELETE = delete all quiet
MAKEDIR = makedir
INCLUDE_DIR = /include

# override certain things for non-native builds
ifneq ($(HOST), AmigaOS)
   CC = m68k-amigaos-gcc
   AR = m68k-amigaos-ar -q
   RANLIB = m68k-amigaos-ranlib
   COPY = cp -p
   DELETE = rm -rf
   MAKEDIR = mkdir -p
   INCLUDE_DIR = ../include
endif

##############################################################################

ifeq (,$(TYPE))
LIBC_OBJS	= libc_objs
LIBUNIX_OBJS	= libunix_objs
LIBM_OBJS	= libm_objs
LIBM881_OBJS	= libm881_objs
LIBNET_OBJS	= libnet_objs
LIBDEBUG_OBJS	= libdebug_objs
LIBAMIGA_OBJS	= libamiga_objs
else
LIBC_OBJS	= $(TYPE)/libc_objs
LIBUNIX_OBJS	= $(TYPE)/libunix_objs
LIBM_OBJS	= $(TYPE)/libm_objs
LIBM881_OBJS	= $(TYPE)/libm881_objs
LIBNET_OBJS	= $(TYPE)/libnet_objs
LIBDEBUG_OBJS	= $(TYPE)/libdebug_objs
LIBAMIGA_OBJS	= $(TYPE)/libamiga_objs
endif

##############################################################################

.c.o:
	@echo "Compiling $<"
	@$(CC) -c $(DEPFLAGS) $(CFLAGS) $<

$(LIBC_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):c]"
	@$(CC) -o $(LIBC_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) $<

$(LIBUNIX_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):unix]"
	@$(CC) -o $(LIBUNIX_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) -DUNIX_PATH_SEMANTICS $<

$(LIBM_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):m]"
	@$(CC) -o $(LIBM_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) -msoft-float -DIEEE_FLOATING_POINT_SUPPORT $<

$(LIBM881_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):m881]"
	@$(CC) -o $(LIBM881_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) -m68881 -DM68881_FLOATING_POINT_SUPPORT $<

$(LIBNET_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):net]"
	@$(CC) -o $(LIBNET_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) -DSOCKET_SUPPORT -DUSERGROUP_SUPPORT $<

$(LIBDEBUG_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):debug]"
	@$(CC) -o $(LIBDEBUG_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) $<

$(LIBAMIGA_OBJS)/%.o : %.c
	@echo "Compiling $< [$(TYPE):amiga]"
	@$(CC) -o $(LIBAMIGA_OBJS)/$*.o -c $(DEPFLAGS) $(CFLAGS) $<

##############################################################################

ifeq (small_data_020,$(TYPE))
CODE_TYPE	:= -m68020-60
CODE_FLAGS	:= -fbaserel -DSMALL_DATA -DM68020 -DUSE_64_BIT_INTS
endif

ifeq (small_data,$(TYPE))
CODE_TYPE	:= -m68000
CODE_FLAGS	:= -fbaserel -DSMALL_DATA -DUSE_64_BIT_INTS
endif

ifeq (small_data32,$(TYPE))
CODE_TYPE	:= -m68020-60
CODE_FLAGS	:= -fbaserel32 -DSMALL_DATA32 -DM68020 -DUSE_64_BIT_INTS
endif

ifeq (large_data_020,$(TYPE))
CODE_TYPE	:= -m68020-60
CODE_FLAGS	:= -DM68020 -DUSE_64_BIT_INTS
endif

ifeq (large_data,$(TYPE))
CODE_TYPE	:= -m68000
CODE_FLAGS	:= -DUSE_64_BIT_INTS
endif

##############################################################################

WARNINGS = \
	-Wall -W -Wpointer-arith -Wsign-compare -Wmissing-prototypes \
	-Wundef -Wbad-function-cast -Wmissing-declarations -Wunused

#	-Wconversion -Wshadow

INCLUDES = -I$(INCLUDE_DIR) -I. -Inetinclude
DEPFLAGS = -MMD -MP
#OPTIONS = -fno-builtin -fno-common -DDEBUG
 OPTIONS = -fno-builtin -fno-common -DNDEBUG

# Supported by the modern GNU Hunk linker and LLD. Legacy linkers can
# still generate the library's constructor lists from stabs records.
HUNK_LISTS ?= 1
ifeq ($(HUNK_LISTS),1)
OPTIONS += -DCLIB2_HUNK_LISTS
endif
#OPTIONS = -fno-builtin -fno-common -DNDEBUG -D__THREAD_SAFE
#OPTIONS = -fno-builtin -fno-common -D__MEM_DEBUG
#OPTIONS = -fno-builtin -fno-common -DDEBUG -D__MEM_DEBUG -DNO_INLINE_STDARG
#OPTIMIZE = -O3 -fomit-frame-pointer -funroll-loops    -finline-functions
OPTIMIZE = -O  -fomit-frame-pointer -fstrength-reduce -finline-functions
#OPTIMIZE = -O2 -fomit-frame-pointer
#DEBUG = -g

CFLAGS = \
	$(WARNINGS) $(OPTIMIZE) $(DEBUG) $(OPTIONS) \
	$(CODE_FLAGS) $(INCLUDES) $(CODE_TYPE)

##############################################################################

C_LIB = \
	c.lib_rev.o \
	ctype_isalnum.o \
	ctype_isalpha.o \
	ctype_isascii.o \
	ctype_isblank.o \
	ctype_iscntrl.o \
	ctype_isdigit.o \
	ctype_isgraph.o \
	ctype_islower.o \
	ctype_isprint.o \
	ctype_ispunct.o \
	ctype_isspace.o \
	ctype_isupper.o \
	ctype_isxdigit.o \
	ctype_table.o \
	ctype_tolower.o \
	ctype_toupper.o \
	dirent_closedir.o \
	dirent_opendir.o \
	dirent_readdir.o \
	dirent_rewinddir.o \
	errno_data.o \
	fcntl_close.o \
	fcntl_creat.o \
	fcntl_fcntl.o \
	fcntl_get_default_file.o \
	fcntl_lock.o \
	fcntl_lseek.o \
	fcntl_open.o \
	fcntl_read.o \
	fcntl_write.o \
	ftw_ftw.o \
	ftw_nftw.o \
	inttypes_imaxdiv.o \
	inttypes_imaxabs.o \
	inttypes_strtoimax.o \
	inttypes_strtoumax.o \
	inttypes_wcstoimax.o \
	inttypes_wcstoumax.o \
	libgen_basename.o \
	libgen_dirname.o \
	locale_init_exit.o \
	locale_localeconv.o \
	locale_open_locale.o \
	locale_setlocale.o \
	mount_convertinfo.o \
	mount_fstatfs.o \
	mount_statfs.o \
	signal_checkabort.o \
	signal_data.o \
	signal_kill.o \
	signal_mask.o \
	signal_raise.o \
	signal_sigaddset.o \
	signal_sigblock.o \
	signal_sigemptyset.o \
	signal_sigmask.o \
	signal_signal.o \
	signal_sigprocmask.o \
	signal_sigsetmask.o \
	stat_chmod.o \
	stat_convertfileinfo.o \
	stat_fchmod.o \
	stat_fstat.o \
	stat_lstat.o \
	stat_lock.o \
	stat_mkdir.o \
	stat_rmdir.o \
	stat_stat.o \
	stat_umask.o \
	stdio_asprintf.o \
	stdio_change_fd_action.o \
	stdio_change_fd_user_data.o \
	stdio_clearerr.o \
	stdio_dropiobreadbuffer.o \
	stdio_duplicate_fd.o \
	stdio_examine_fh.o \
	stdio_fclose.o \
	stdio_fdhookentry.o \
	stdio_feof.o \
	stdio_ferror.o \
	stdio_fflush.o \
	stdio_fgetc.o \
	stdio_fgetpos.o \
	stdio_fgets.o \
	stdio_filliobreadbuffer.o \
	stdio_findvacantfdentry.o \
	stdio_findvacantiobentry.o \
	stdio_flockfile.o \
	stdio_flush.o \
	stdio_flush_all_files.o \
	stdio_flushiobwritebuffer.o \
	stdio_fopen.o \
	stdio_fprintf.o \
	stdio_fputc.o \
	stdio_fputs.o \
	stdio_fread.o \
	stdio_freopen.o \
	stdio_fscanf.o \
	stdio_fseek.o \
	stdio_fseeko.o \
	stdio_fsetpos.o \
	stdio_ftell.o \
	stdio_ftello.o \
	stdio_ftrylockfile.o \
	stdio_funlockfile.o \
	stdio_fwrite.o \
	stdio_getc.o \
	stdio_getc_unlocked.o \
	stdio_getchar.o \
	stdio_getdelim.o \
	stdio_getline.o \
	stdio_getchar_unlocked.o \
	stdio_gets.o \
	stdio_get_fd.o \
	stdio_get_file_descriptor.o \
	stdio_growfdtable.o \
	stdio_growiobtable.o \
	stdio_grow_file.o \
	stdio_initializefd.o \
	stdio_initializeiob.o \
	stdio_init_exit.o \
	stdio_file_init.o \
	stdio_iobhookentry.o \
	stdio_lock.o \
	stdio_locksemaphorename.o \
	stdio_nostdio.o \
	stdio_openiob.o \
	stdio_parent_of_fh.o \
	stdio_perror.o \
	stdio_popen.o \
	stdio_printf.o \
	stdio_putc.o \
	stdio_putc_unlocked.o \
	stdio_putchar.o \
	stdio_putchar_unlocked.o \
	stdio_puts.o \
	stdio_remove.o \
	stdio_remove_fd_alias.o \
	stdio_rename.o \
	stdio_resolve_fd_file.o \
	stdio_rewind.o \
	stdio_scanf.o \
	stdio_setbuf.o \
	stdio_setvbuf.o \
	stdio_snprintf.o \
	stdio_sprintf.o \
	stdio_sscanf.o \
	stdio_sscanf_hook_entry.o \
	stdio_tmpfile.o \
	stdio_tmpnam.o \
	stdio_translateioerror.o \
	stdio_ungetc.o \
	stdio_unlockfile.o \
	stdio_vasprintf.o \
	stdio_vasprintf_hook_entry.o \
	stdio_vfprintf.o \
	stdio_vfscanf.o \
	stdio_vprintf.o \
	wchar_fwprintf.o \
	wchar_swprintf.o \
	wchar_vfwprintf.o \
	wchar_vswprintf.o \
	wchar_vwprintf.o \
	wchar_wprintf.o \
	stdio_vsnprintf.o \
	stdio_vsnprintf_hook_entry.o \
	stdio_vsprintf.o \
	stdio_vsprintf_hook_entry.o \
	stdio_vsscanf.o \
	stdio_vscanf.o \
	wchar_fwscanf.o \
	wchar_swscanf.o \
	wchar_vfwscanf.o \
	wchar_vswscanf.o \
	wchar_vwscanf.o \
	wchar_wscanf.o \
	stdlib_abort.o \
	stdlib_abs.o \
	stdlib_alloca.o \
	stdlib_alloca_cleanup.o \
	stdlib_alloca_trap.o \
	stdlib_assertion_failure.o \
	stdlib_atexit.o \
	stdlib_atoi.o \
	stdlib_atol.o \
	stdlib_atoll.o \
	stdlib_bsearch.o \
	stdlib_calloc.o \
	stdlib_checkdetach.o \
	stdlib_constructor.o \
	stdlib_constructor_begin.o \
	stdlib_default_pool_size.o \
	stdlib_default_puddle_size.o \
	stdlib_destructor.o \
	stdlib_detach.o \
	stdlib_disablerequesters.o \
	stdlib_div.o \
	stdlib_divsi3.o \
	stdlib_divsi4.o \
	stdlib_dosbase.o \
	stdlib_exit.o \
	stdlib_free.o \
	stdlib_free_unused_slabs.o \
	stdlib_decay_unused_slabs.o \
	stdlib_getdefstacksize.o \
	stdlib_getenv.o \
	stdlib_getmemstats.o \
	stdlib_getsp.o \
	stdlib_get_errno.o \
	stdlib_get_slab_usage.o \
	stdlib_get_slab_allocations.o \
	stdlib_get_slab_stats.o \
	stdlib_isresident.o \
	stdlib_labs.o \
	stdlib_llabs.o \
	stdlib_ldiv.o \
	stdlib_lldiv.o \
	stdlib_lib_main.o \
	stdlib_lib_startup.o \
	stdlib_machine_test.o \
	stdlib_main.o \
	stdlib_main_stub.o \
	stdlib_malloc.o \
	stdlib_math.o \
	stdlib_mblen.o \
	stdlib_mbstowcs.o \
	stdlib_mbtowc.o \
	stdlib_mkdtemp.o \
	stdlib_mkstemp.o \
	stdlib_mktemp.o \
	stdlib_modsi3.o \
	stdlib_mulsi3.o \
	stdlib_never_free.o \
	stdlib_osliberror.o \
	stdlib_oslibversion.o \
	stdlib_priority.o \
	stdlib_process_name.o \
	stdlib_program_name.o \
	stdlib_putenv.o \
	stdlib_qsort.o \
	stdlib_rand.o \
	stdlib_rand_r.o \
	stdlib_realloc.o \
	stdlib_red_black.o \
	stdlib_resetmemstats.o \
	stdlib_semaphore.o \
	stdlib_setenv.o \
	stdlib_setjmp.o \
	stdlib_set_errno.o \
	stdlib_set_process_window.o \
	stdlib_shell_escape.o \
	stdlib_showerror.o \
	stdlib_slab.o \
	stdlib_slab_max_size.o \
	stdlib_slab_purge_threshold.o \
	stdlib_srand.o \
	stdlib_stacksize.o \
	stdlib_stack_usage.o \
	stdlib_arg.o \
	stdlib_stdio_window_spec.o \
	stdlib_strtol.o \
	stdlib_strtoll.o \
	stdlib_strtoul.o \
	stdlib_strtoull.o \
	stdlib_swapstack.o \
	stdlib_sysbase.o \
	stdlib_system.o \
	stdlib_termination_message.o \
	stdlib_threshold.o \
	stdlib_utilitybase.o \
	stdlib_udivsi3.o \
	stdlib_udivsi4.o \
	stdlib_umodsi3.o \
	stdlib_unsetenv.o \
	stdlib_wcstombs.o \
	stdlib_wctomb.o \
	strings_ffs.o \
	strings_strcasecmp.o \
	strings_strncasecmp.o \
	string_bcmp.o \
	string_bcopy.o \
	string_bzero.o \
	string_index.o \
	string_memchr.o \
	string_memcmp.o \
	string_memcpy.o \
	string_memmove.o \
	string_memset.o \
	string_rindex.o \
	string_strcat.o \
	string_strchr.o \
	string_strcmp.o \
	string_strcoll.o \
	string_strcpy.o \
	string_strcspn.o \
	string_strdup.o \
	string_strerror.o \
	string_strerror_r.o \
	string_strlcat.o \
	string_strlcpy.o \
	string_strlen.o \
	string_strncat.o \
	string_strncmp.o \
	string_strncpy.o \
	string_strnlen.o \
	string_strndup.o \
	string_strpbrk.o \
	string_strrchr.o \
	string_strspn.o \
	string_strstr.o \
	string_strtok.o \
	string_strtok_r.o \
	string_strxfrm.o \
	time_asctime.o \
	time_asctime_r.o \
	time_clock.o \
	time_clock_gettime.o \
	time_converttime.o \
	time_convert_datestamp.o \
	time_convert_time.o \
	time_ctime.o \
	time_ctime_r.o \
	time_data.o \
	time_days_per_date.o \
	time_gettimeofday.o \
	time_gmtime.o \
	time_gmtime_r.o \
	time_localtime.o \
	time_localtime_r.o \
	time_nanosleep.o \
	time_mktime.o \
	time_numbertostring.o \
	time_strftime.o \
	time_time.o \
	time_tzset.o \
	time_weekday.o \
	uio_readv.o \
	uio_writev.o \
	ulimit_ulimit.o \
	unistd_access.o \
	unistd_chdir.o \
	unistd_chdir_exit.o \
	unistd_chown.o \
	unistd_currentpathname.o \
	unistd_dup.o \
	unistd_dup2.o \
	unistd_fchown.o \
	unistd_fdatasync.o \
	unistd_fdopen.o \
	unistd_fileno.o \
	unistd_fsync.o \
	unistd_ftruncate.o \
	unistd_getcwd.o \
	unistd_getopt.o \
	unistd_getpid.o \
	unistd_init_exit.o \
	unistd_isatty.o \
	unistd_lchown.o \
	unistd_link.o \
	unistd_lockf.o \
	unistd_readlink.o \
	unistd_realpath.o \
	unistd_sleep.o \
	unistd_symlink.o \
	unistd_sync_fd.o \
	unistd_timer.o \
	unistd_time_delay.o \
	unistd_truncate.o \
	unistd_unlink.o \
	unistd_unlink_retries.o \
	unistd_usleep.o \
	utime_utime.o \
	utsname_uname.o \
		wchar_btowc.o \
		wchar_fgetwc.o \
		wchar_fgetws.o \
		wchar_fputwc.o \
		wchar_fputws.o \
		wchar_fwide.o \
		wchar_getwc.o \
		wchar_getwchar.o \
		wchar_mbrlen.o \
		wchar_mbrtowc.o \
		wchar_mbsinit.o \
	wchar_mbsrtowcs.o \
	wchar_putwc.o \
	wchar_putwchar.o \
	wchar_ungetwc.o \
	wchar_wcrtomb.o \
	wchar_wcscat.o \
	wchar_wcschr.o \
	wchar_wcscmp.o \
	wchar_wcscoll.o \
	wchar_wcscpy.o \
	wchar_wcscspn.o \
	wchar_wcsftime.o \
	wchar_wcslen.o \
	wchar_wcsncat.o \
	wchar_wcsncmp.o \
	wchar_wcsncpy.o \
	wchar_wcspbrk.o \
	wchar_wcsrchr.o \
	wchar_wcsrtombs.o \
	wchar_wcsspn.o \
	wchar_wcsstr.o \
	wchar_wcstok.o \
	wchar_wcstol.o \
	wchar_wcstoll.o \
	wchar_wcstoul.o \
	wchar_wcstoull.o \
	wchar_wcsxfrm.o \
	wchar_wctob.o \
	wchar_wmemchr.o \
	wchar_wmemcmp.o \
	wchar_wmemcpy.o \
	wchar_wmemmove.o \
	wchar_wmemset.o \
	wchar_wscoll.o \
	wctype_iswalnum.o \
	wctype_iswalpha.o \
	wctype_iswblank.o \
	wctype_iswcntrl.o \
	wctype_iswctype.o \
	wctype_iswdigit.o \
	wctype_iswgraph.o \
	wctype_iswlower.o \
	wctype_iswprint.o \
	wctype_iswpunc.o \
	wctype_iswspace.o \
	wctype_iswupper.o \
	wctype_iswxdigit.o \
	wctype_towctrans.o \
	wctype_towlower.o \
	wctype_towupper.o \
	wctype_wctrans.o \
	wctype_wctype.o

UNIX_LIB = \
	unix.lib_rev.o \
	dirent_closedir.o \
	dirent_rewinddir.o \
	dirent_opendir.o \
	dirent_readdir.o \
	fcntl_creat.o \
	fcntl_fcntl.o \
	fcntl_open.o \
	fcntl_get_default_file.o \
	getopt_getopt_long.o \
	mount_convertinfo.o \
	mount_statfs.o \
	resource_getrlimit.o \
	resource_setrlimit.o \
	stat_chmod.o \
	stat_fstat.o \
	stat_lstat.o \
	stat_lock.o \
	stat_mkdir.o \
	stat_rmdir.o \
	stat_stat.o \
	stdio_ctermid.o \
	stdio_fdhookentry.o \
	stdio_fflush.o \
	stdio_fopen.o \
	stdio_init_exit.o \
	stdio_file_init.o \
	stdio_locksemaphorename.o \
	stdio_openiob.o \
	stdio_popen.o \
	stdio_record_locking.o \
	stdio_remove.o \
	stdio_rename.o \
	stdlib_alloca.o \
	stdlib_alloca_cleanup.o \
	stdlib_alloca_trap.o \
	stdlib_arg.o \
	stdlib_expand_wildcard.o \
	stdlib_expand_wildcard_check.o \
	stdlib_getmemstats.o \
	stdlib_main.o \
	stdlib_main_stub.o \
	stdlib_mkdtemp.o \
	stdlib_mkstemp.o \
	stdlib_mktemp.o \
	stdlib_malloc.o \
	stdlib_realloc.o \
	stdlib_resetmemstats.o \
	stdlib_system.o \
	systeminfo_sysinfo.o \
	termios_cfgetispeed.o \
	termios_cfgetospeed.o \
	termios_cfmakeraw.o \
	termios_cfsetispeed.o \
	termios_cfsetospeed.o \
	termios_console_fdhookentry.o \
	termios_tcdrain.o \
	termios_tcflow.o \
	termios_tcflush.o \
	termios_tcgetattr.o \
	termios_tcsendbreak.o \
	termios_tcsetattr.o \
	timeb_ftime.o \
	uio_readv.o \
	uio_writev.o \
	unistd_access.o \
	unistd_chdir.o \
	unistd_chdir_exit.o \
	unistd_chown.o \
	unistd_common_pathconf.o \
	unistd_def_path.o \
	unistd_def_path_delimiter.o \
	unistd_environ.o \
	unistd_execl.o \
	unistd_execle.o \
	unistd_execlp.o \
	unistd_execv.o \
	unistd_execve.o \
	unistd_execve_env_exit.o \
	unistd_execve_env_init.o \
	unistd_execve_exit.o \
	unistd_execvp.o \
	unistd_fpathconf.o \
	unistd_getcwd.o \
	unistd_lchown.o \
	unistd_link.o \
	unistd_lockf.o \
	unistd_pathconf.o \
	unistd_readlink.o \
	unistd_realpath.o \
	unistd_restorepathname.o \
	unistd_setcurrentpath.o \
	unistd_strip_double_slash.o \
	unistd_symlink.o \
	unistd_translatea2u.o \
	unistd_translaterel.o \
	unistd_translateu2a.o \
	unistd_truncate.o \
	unistd_ttyname.o \
	unistd_ttyname_r.o \
	unistd_unix_path_semantics.o \
	unistd_unlink.o \
	unistd_wildcard_expand.o \
	utime_utime.o

MATH_LIB = \
	complex_carg.o \
	complex_cargf.o \
	complex_cargl.o \
	complex_catrig.o \
	complex_clang.o \
	complex_extended.o \
	complex_extended_catrig.o \
	complex_extended_math.o \
	complex_extended_transcendental.o \
	complex_reduce_pi2.o \
	complex_float.o \
	complex_transcendental.o \
	complex_cimag.o \
	complex_cimagf.o \
	complex_cimagl.o \
	complex_conj.o \
	complex_conjf.o \
	complex_conjl.o \
	complex_creal.o \
	complex_crealf.o \
	complex_creall.o \
	fenv_feclearexcept.o \
	fenv_fegetenv.o \
	fenv_fegetexceptflag.o \
	fenv_fegetround.o \
	fenv_feholdexcept.o \
	fenv_feraiseexcept.o \
	fenv_fesetenv.o \
	fenv_fesetexceptflag.o \
	fenv_fetestexcept.o \
	fenv_fetestround.o \
	fenv_feupdateenv.o \
	math_d_acos.o \
	math_f_acos.o \
	math_d_acosh.o \
	math_f_acosh.o \
	math_d_asin.o \
	math_f_asin.o \
	math_d_asinh.o \
	math_f_asinh.o \
	math_d_atan.o \
	math_d_atan2.o \
	math_f_atan2.o \
	math_f_atan.o \
	math_d_atanh.o \
	math_f_atanh.o \
	math_d_cbrt.o \
	math_f_cbrt.o \
	math_d_ceil.o \
	math_f_ceil.o \
	math_d_copysign.o \
	math_f_copysign.o \
	math_d_cos.o \
	math_f_cos.o \
	math_d_cosh.o \
	math_f_cosh.o \
	math_d_erf.o \
	math_d_erfc.o \
	math_f_erfc.o \
	math_f_erf.o \
	math_d_exp.o \
	math_d_exp2.o \
	math_f_exp2.o \
	math_f_exp.o \
	math_d_expm1.o \
	math_f_expm1.o \
	math_d_fabs.o \
	math_f_fabs.o \
	math_d_fdim.o \
	math_f_fdim.o \
	math_d_floor.o \
	math_f_floor.o \
	math_d_fma.o \
	math_f_fma.o \
	math_d_fmax.o \
	math_f_fmax.o \
	math_d_fmin.o \
	math_f_fmin.o \
	math_d_fmod.o \
	math_f_fmod.o \
	math_fpclassify.o \
	math_d_frexp.o \
	math_f_frexp.o \
	math_d_huge_val.o \
	math_f_huge_val.o \
	math_d_hypot.o \
	math_f_hypot.o \
	math_d_ilogb.o \
	math_f_ilogb.o \
	math_d_inf.o \
	math_f_inf.o \
	math_init_exit.o \
	math_isfinite.o \
	math_isunordered.o \
	math_d_kernel_cos.o \
	math_f_kernel_cos.o \
	math_d_kernel_sin.o \
	math_f_kernel_sin.o \
	math_f_kernel_tan.o \
	math_d_ldexp.o \
	math_f_ldexp.o \
	math_d_lgamma.o \
	math_f_lgamma.o \
	math_d_llrint.o \
	math_f_llrint.o \
	math_d_llround.o \
	math_f_llround.o \
	math_d_log.o \
	math_d_log10.o \
	math_f_log10.o \
	math_d_log1p.o \
	math_f_log1p.o \
	math_d_log2.o \
	math_f_log2.o \
	math_d_logb.o \
	math_f_logb.o \
	math_f_log.o \
	math_d_lrint.o \
	math_f_lrint.o \
	math_d_lround.o \
	math_f_lround.o \
	math_d_modf.o \
	math_f_modf.o \
	math_d_nan.o \
	math_f_nan.o \
	math_d_nearbyint.o \
	math_f_nearbyint.o \
	math_d_nextafter.o \
	math_f_nextafter.o \
	math_d_pow.o \
	math_f_pow.o \
	math_d_remainder.o \
	math_f_remainder.o \
	math_d_remquo.o \
	math_f_remquo.o \
	math_f_rem_pio2.o \
	math_d_rint.o \
	math_f_rint.o \
	math_d_round.o \
	math_f_round.o \
	math_d_scalbn.o \
	math_f_scalbn.o \
	math_signbit.o \
	math_d_sin.o \
	math_f_sin.o \
	math_d_sinh.o \
	math_f_sinh.o \
	math_d_sqrt.o \
	math_f_sqrt.o \
	math_d_tan.o \
	math_f_tan.o \
	math_d_tanh.o \
	math_f_tanh.o \
	math_d_tgamma.o \
	math_f_tgamma.o \
	math_d_trunc.o \
	math_f_trunc.o \
	stdio_asprintf.o \
	stdio_flush.o \
	stdio_flush_all_files.o \
	stdio_fprintf.o \
	stdio_fscanf.o \
	stdio_printf.o \
	stdio_scanf.o \
	stdio_snprintf.o \
	stdio_sprintf.o \
	stdio_sscanf.o \
	stdio_vasprintf.o \
	stdio_vfprintf.o \
	stdio_vfscanf.o \
	stdio_vsscanf.o \
	stdio_vscanf.o \
	wchar_fwscanf.o \
	wchar_swscanf.o \
	wchar_vfwscanf.o \
	wchar_vswscanf.o \
	wchar_vwscanf.o \
	wchar_wscanf.o \
	stdio_vprintf.o \
	wchar_fwprintf.o \
	wchar_swprintf.o \
	wchar_vfwprintf.o \
	wchar_vswprintf.o \
	wchar_vwprintf.o \
	wchar_wprintf.o \
	stdio_vsnprintf.o \
	stdio_vsprintf.o \
	stdlib_atof.o \
	stdlib_strtod.o \
	stdlib_strtof.o \
	time_difftime.o \
	wchar_wcstod.o

MATH_LIB_881 = \
	m881.lib_rev.o \
	$(MATH_LIB)

MATH_LIB_IEEE = \
	m.lib_rev.o \
	$(MATH_LIB) \
	math_d_adddf3.o \
	math_f_addsf3.o \
	math_d_divdf3.o \
	math_f_divsf3.o \
	math_d_eqdf2.o \
	math_f_eqsf2.o \
	math_extendsfdf2.o \
	math_d_fixdfsi.o \
	math_f_fixsfsi.o \
	math_d_fixunsdfsi.o \
	math_f_fixunssfsi.o \
	math_d_floatsidf.o \
	math_f_floatsisf.o \
	math_d_gedf2.o \
	math_f_gesf2.o \
	math_d_gtdf2.o \
	math_f_gtsf2.o \
	math_d_ledf2.o \
	math_f_lesf2.o \
	math_d_ltdf2.o \
	math_f_ltsf2.o \
	math_d_muldf3.o \
	math_f_mulsf3.o \
	math_d_nedf2.o \
	math_d_negdf2.o \
	math_f_negsf2.o \
	math_f_nesf2.o \
	math_d_subdf3.o \
	math_f_subsf3.o \
	math_truncdfsf2.o

NET_LIB = \
	net.lib_rev.o \
	socket_accept.o \
	socket_bind.o \
	socket_check_daemon.o \
	socket_connect.o \
	socket_gethostbyaddr.o \
	socket_gethostbyname.o \
	socket_gethostid.o \
	socket_gethostname.o \
	socket_getnetbyaddr.o \
	socket_getnetbyname.o \
	socket_getpeername.o \
	socket_getprotobyname.o \
	socket_getprotobynumber.o \
	socket_getservbyname.o \
	socket_getservbyport.o \
	socket_getsockname.o \
	socket_getsockopt.o \
	socket_get_descriptor.o \
	socket_inet_addr.o \
	socket_inet_aton.o \
	socket_inet_lnaof.o \
	socket_inet_makeaddr.o \
	socket_inet_netof.o \
	socket_inet_network.o \
	socket_inet_ntoa.o \
	socket_init_exit.o \
	socket_ioctl.o \
	socket_isdaemon.o \
	socket_listen.o \
	socket_obtain_daemon.o \
	socket_recv.o \
	socket_recvfrom.o \
	socket_recvmsg.o \
	socket_select_signal.o \
	socket_select.o \
	socket_wait_select.o \
	socket_send.o \
	socket_sendmsg.o \
	socket_sendto.o \
	socket_setsockopt.o \
	socket_shutdown.o \
	socket_socket.o \
	socket_hook_entry.o \
	socket_hstrerror.o \
	socket_get_h_errno.o \
	socket_set_h_errno.o \
	stat_umask.o \
	systeminfo_sysinfo.o \
	usergroup_crypt.o \
	usergroup_data.o \
	usergroup_endgrent.o \
	usergroup_endpwent.o \
	usergroup_getegid.o \
	usergroup_geteuid.o \
	usergroup_getgid.o \
	usergroup_getgrent.o \
	usergroup_getgrgid.o \
	usergroup_getgrnam.o \
	usergroup_getgroups.o \
	usergroup_getpass.o \
	usergroup_getpwent.o \
	usergroup_getpwnam.o \
	usergroup_getpwuid.o \
	usergroup_getuid.o \
	usergroup_initgroups.o \
	usergroup_init_exit.o \
	usergroup_rootmode.o \
	usergroup_setegid.o \
	usergroup_seteuid.o \
	usergroup_setgid.o \
	usergroup_setgrent.o \
	usergroup_setgroups.o \
	usergroup_setpwent.o \
	usergroup_setregid.o \
	usergroup_setreuid.o \
	usergroup_setsid.o \
	usergroup_setuid.o \
	utsname_uname.o

DEBUG_LIB = \
	debug.lib_rev.o \
	debug.o \
	debug_cmpstrexec.o \
	debug_kcmpstr.o \
	debug_kdofmt.o \
	debug_kgetc.o \
	debug_kgetch1.o \
	debug_kgetch2.o \
	debug_kgetchar1.o \
	debug_kgetchar2.o \
	debug_kgetnum1.o \
	debug_kgetnum2.o \
	debug_kmaygetch.o \
	debug_kmaygetchar.o \
	debug_kprintf1.o \
	debug_kprintf2.o \
	debug_kputc.o \
	debug_kputch1.o \
	debug_kputch2.o \
	debug_kputchar1.o \
	debug_kputchar2.o \
	debug_kputfmt.o \
	debug_kputs1.o \
	debug_kputs2.o \
	debug_kputstr1.o \
	debug_kputstr2.o \
	debug_kvprintf1.o \
	debug_kvprintf2.o \
	debug_level.o

AMIGA_LIB = \
	amiga.lib_rev.o \
	amiga_acrypt.o \
	amiga_addtof.o \
	amiga_argarraydone.o \
	amiga_argarrayinit.o \
	amiga_argint.o \
	amiga_argstring.o \
	amiga_beginio.o \
	amiga_callhook.o \
	amiga_callhooka.o \
	amiga_coercemethod.o \
	amiga_createextio.o \
	amiga_createport.o \
	amiga_createstdio.o \
	amiga_createtask.o \
	amiga_deleteextio.o \
	amiga_deleteport.o \
	amiga_deletestdio.o \
	amiga_deletetask.o \
	amiga_domethod.o \
	amiga_dosupermethod.o \
	amiga_dotimer.o \
	amiga_fastrand.o \
	amiga_freeievents.o \
	amiga_hookentry.o \
	amiga_hotkey.o \
	amiga_invertstring.o \
	amiga_newlist.o \
	amiga_rangerand.o \
	amiga_remtof.o \
	amiga_rexxvars.o \
	amiga_setsuperattrs.o \
	amiga_timedelay.o \
	amiga_waitbeam.o

MEMDEBUG_LIB = \
	stdio_vasprintf_debug.o \
	stdio_vasprintf_debug.o \
	stdio_vasprintf_hook_entry_debug.o \
	stdlib_alloca_debug.o \
	stdlib_calloc_debug.o \
	stdlib_free_debug.o \
	stdlib_malloc_debug.o \
	string_strdup_debug.o \
	unistd_getcwd_debug.o

##############################################################################

LIBS_68K := $(LIBC_OBJS)/libc.a $(LIBUNIX_OBJS)/libunix.a \
            $(LIBNET_OBJS)/libnet.a $(LIBDEBUG_OBJS)/libdebug.a $(LIBAMIGA_OBJS)/libamiga.a \
            $(LIBM_OBJS)/libm.a
LIBS_020 := $(LIBM881_OBJS)/libm881.a $(LIBS_68K)

##############################################################################

# The 881 math library won't build in plain 68k mode
ifneq (,$(findstring 68020,$(CODE_FLAGS)))
LIBS := $(LIBS_020)
else
LIBS := $(LIBS_68K)
endif

##############################################################################

STARTUPS := nrcrt0.o nbcrt0.o nr32crt0.o nb32crt0.o ncrt0.o
HUNK_MODE := $(if $(filter 1,$(HUNK_LISTS)),1,0)
HUNK_CONFIG := $(if $(TYPE),$(TYPE)/).hunk-lists-$(HUNK_MODE)

##############################################################################

.PHONY: all clean realclean kitchen_sink libraries FORCE

all: \
	lib/nrcrt0.o \
	lib/nbcrt0.o \
	lib/ncrt0.o \
	lib/nb32crt0.o \
	lib/nr32crt0.o \
	lib/libm020/libm.a \
	lib/libm.a \
	lib/libb/libm.a \
	lib/libb/libm020/libm.a \
	lib/libb32/libm020/libm.a

##############################################################################

clean:
	-$(DELETE) $(TYPE) $(LIBS_020) $(STARTUPS) \
		$(LIBC_OBJS) $(LIBUNIX_OBJS) $(LIBM_OBJS) \
		$(LIBM881_OBJS) $(LIBNET_OBJS) $(LIBDEBUG_OBJS) \
		$(LIBAMIGA_OBJS) $(HUNK_CONFIG)

realclean:
	$(MAKE) -f $(BUILD_MAKEFILE) clean
	-$(DELETE) lib small_data_020 small_data small_data32 large_data_020 \
		large_data

##############################################################################

version:
	copy clone c.lib_rev.rev amiga.lib_rev.rev
	copy clone c.lib_rev.rev debug.lib_rev.rev
	copy clone c.lib_rev.rev m.lib_rev.rev
	copy clone c.lib_rev.rev m881.lib_rev.rev
	copy clone c.lib_rev.rev net.lib_rev.rev
	copy clone c.lib_rev.rev unix.lib_rev.rev
	bumprev 1 amiga.lib
	bumprev 1 c.lib
	bumprev 1 debug.lib
	bumprev 1 m.lib
	bumprev 1 m881.lib
	bumprev 1 net.lib
	bumprev 1 unix.lib

##############################################################################

cvs-tag:
	cvs -q tag V1_`type c.lib_rev.rev`

##############################################################################

kitchen_sink: libraries $(STARTUPS)

libraries: $(LIBS)

FORCE:

##############################################################################

ifneq (,$(TYPE))
$(TYPE):
	$(MAKEDIR) $@
endif

##############################################################################

lib:
	-$(MAKEDIR) $@

lib/libb : lib
	-$(MAKEDIR) $@

lib/libb/libm020 : lib lib/libb
	-$(MAKEDIR) $@

lib/libb32/libm020 : lib lib/libb32
	-$(MAKEDIR) $@

lib/libb32 : lib
	-$(MAKEDIR) $@

lib/libm020 : lib
	-$(MAKEDIR) $@

lib/libb/libm020/libm.a: FORCE | lib lib/libb/libm020
	$(MAKE) -f $(BUILD_MAKEFILE) TYPE=small_data_020 libraries
	@$(COPY) $(foreach file,$(LIBS_020),small_data_020/$(file)) lib/libb/libm020

lib/libb/libm.a: FORCE | lib lib/libb
	$(MAKE) -f $(BUILD_MAKEFILE) TYPE=small_data libraries
	@$(COPY) $(foreach file,$(LIBS_68K),small_data/$(file)) lib/libb

lib/libb32/libm020/libm.a: FORCE | lib lib/libb32 lib/libb32/libm020
	$(MAKE) -f $(BUILD_MAKEFILE) TYPE=small_data32 libraries
	@$(COPY) $(foreach file,$(LIBS_020),small_data32/$(file)) lib/libb32/libm020

lib/libm020/libm.a: FORCE | lib lib/libm020
	$(MAKE) -f $(BUILD_MAKEFILE) TYPE=large_data_020 libraries
	@$(COPY) $(foreach file,$(LIBS_020),large_data_020/$(file)) lib/libm020

lib/libm.a: FORCE | lib
	$(MAKE) -f $(BUILD_MAKEFILE) TYPE=large_data libraries
	@$(COPY) $(foreach file,$(LIBS_68K),large_data/$(file)) lib

lib/nrcrt0.o : nrcrt0.o | lib
	@$(COPY) nrcrt0.o lib

lib/nbcrt0.o : nbcrt0.o | lib
	@$(COPY) nbcrt0.o lib

lib/ncrt0.o : ncrt0.o | lib
	@$(COPY) ncrt0.o lib

lib/nb32crt0.o : nb32crt0.o | lib
	@$(COPY) nb32crt0.o lib

lib/nr32crt0.o : nr32crt0.o | lib
	@$(COPY) nr32crt0.o lib

##############################################################################

AMIGA_ASM_OBJECTS := $(addprefix $(LIBAMIGA_OBJS)/,amiga_callhooka.o amiga_hookentry.o)
LIBC_ASM_OBJECTS := $(addprefix $(LIBC_OBJS)/,stdlib_getsp.o stdlib_setjmp.o stdlib_swapstack.o)
ASM_OBJECTS := $(AMIGA_ASM_OBJECTS) $(LIBC_ASM_OBJECTS)

$(AMIGA_ASM_OBJECTS): $(LIBAMIGA_OBJS)/%.o: %.S
	@echo "Assembling $< [$(TYPE):amiga]"
	@$(CC) -o $@ -c $(CFLAGS) $<

$(LIBC_ASM_OBJECTS): $(LIBC_OBJS)/%.o: %.S
	@echo "Assembling $< [$(TYPE):c]"
	@$(CC) -o $@ -c $(CFLAGS) $<

##############################################################################

$(LIBC_OBJS)/c.lib_rev.o : c.lib_rev.c c.lib_rev.h

$(LIBUNIX_OBJS)/unix.lib_rev.o : unix.lib_rev.c unix.lib_rev.h

$(LIBM_OBJS)/m.lib_rev.o : m.lib_rev.c m.lib_rev.h

$(LIBM881_OBJS)/m881.lib_rev.o : m881.lib_rev.c m881.lib_rev.h

$(LIBNET_OBJS)/net.lib_rev.o : net.lib_rev.c net.lib_rev.h

$(LIBDEBUG_OBJS)/debug.lib_rev.o : debug.lib_rev.c debug.lib_rev.h

$(LIBAMIGA_OBJS)/amiga.lib_rev.o : amiga.lib_rev.c amiga.lib_rev.h

##############################################################################

$(LIBC_OBJS)/stdlib_stacksize.o : stdlib_stacksize.c stdlib_gcc_help.h

$(LIBC_OBJS)/stdlib_getdefstacksize.o : stdlib_getdefstacksize.c stdlib_gcc_help.h

$(LIBC_OBJS)/stdlib_shell_escape.o : stdlib_shell_escape.c stdlib_gcc_help.h

$(LIBC_OBJS)/stdlib_alloca.o : stdlib_alloca.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_calloc.o : stdlib_calloc.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_free.o : stdlib_free.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_malloc.o : stdlib_malloc.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_slab.o : stdlib_slab.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_slab_purge_threshold.o : stdlib_slab_purge_threshold.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_get_slab_stats.o : stdlib_get_slab_stats.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_free_unused_slabs.o : stdlib_free_unused_slabs.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_decay_unused_slabs.o : stdlib_decay_unused_slabs.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_get_slab_usage.o : stdlib_get_slab_usage.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_get_slab_allocations.o : stdlib_get_slab_allocations.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_realloc.o : stdlib_realloc.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

$(LIBC_OBJS)/stdlib_red_black.o : stdlib_red_black.c stdlib_memory.h $(INCLUDE_DIR)/stdlib.h

##############################################################################

# The -fbaserel32 option requires the CPU type to be 68020, too.
ifneq (,$(findstring fbaserel32,$(CODE_FLAGS)))
LOCAL_CODE_FLAGS := $(CODE_FLAGS) $(CODE_TYPE)
else
LOCAL_CODE_FLAGS := $(CODE_FLAGS)
endif

$(LIBM881_OBJS)/math_init_exit.o : math_init_exit.c
	@echo "Compiling $< [$(TYPE):m881]"
	@$(CC) -o $(LIBM881_OBJS)/math_init_exit.o -c $(DEPFLAGS) $(WARNINGS) $(OPTIMIZE) $(DEBUG) $(OPTIONS) $(LOCAL_CODE_FLAGS) -DM68881_FLOATING_POINT_SUPPORT $(INCLUDES) $<

$(LIBC_OBJS)/stdlib_machine_test.o : stdlib_machine_test.c
	@echo "Compiling $< [$(TYPE):c]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_machine_test.o -c $(DEPFLAGS) $(WARNINGS) $(OPTIMIZE) $(DEBUG) $(OPTIONS) $(LOCAL_CODE_FLAGS) $(INCLUDES) $<

$(LIBC_OBJS)/stdlib_showerror.o : stdlib_showerror.c
	@echo "Compiling $< [$(TYPE):c]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_showerror.o -c $(DEPFLAGS) $(WARNINGS) $(OPTIMIZE) $(DEBUG) $(OPTIONS) $(LOCAL_CODE_FLAGS) $(INCLUDES) $<

$(LIBC_OBJS)/stdlib_main.o : stdlib_main.c
	@echo "Compiling $< [$(TYPE):c]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_main.o -c $(DEPFLAGS) $(WARNINGS) $(OPTIMIZE) $(DEBUG) $(OPTIONS) $(LOCAL_CODE_FLAGS) $(INCLUDES) stdlib_main.c

##############################################################################

$(LIBC_OBJS)/stdlib_alloca_debug.o : stdlib_alloca.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_alloca_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdlib_alloca.c

$(LIBC_OBJS)/stdlib_calloc_debug.o : stdlib_calloc.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_calloc_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdlib_calloc.c

$(LIBC_OBJS)/stdlib_free_debug.o : stdlib_free.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_free_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdlib_free.c

$(LIBC_OBJS)/stdlib_malloc_debug.o : stdlib_malloc.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_malloc_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdlib_malloc.c

$(LIBC_OBJS)/stdlib_realloc_debug.o : stdlib_realloc.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdlib_realloc_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdlib_realloc.c

$(LIBC_OBJS)/stdio_vasprintf_hook_entry_debug.o : stdio_vasprintf_hook_entry.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdio_vasprintf_hook_entry_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdio_vasprintf_hook_entry.c

$(LIBC_OBJS)/stdio_vasprintf_debug.o : stdio_vasprintf.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/stdio_vasprintf_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG stdio_vasprintf.c

$(LIBM_OBJS)/stdio_vasprintf_debug.o : stdio_vasprintf.c
	@echo "Compiling $< [$(TYPE):m debug]"
	@$(CC) -o $(LIBM_OBJS)/stdio_vasprintf_debug.o -c $(DEPFLAGS) $(CFLAGS) -DIEEE_FLOATING_POINT_SUPPORT -D__USE_MEM_TREES -D__MEM_DEBUG stdio_vasprintf.c

$(LIBC_OBJS)/string_strdup_debug.o : string_strdup.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/string_strdup_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG string_strdup.c

$(LIBC_OBJS)/unistd_getcwd_debug.o : unistd_getcwd.c
	@echo "Compiling $< [$(TYPE):c debug]"
	@$(CC) -o $(LIBC_OBJS)/unistd_getcwd_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG unistd_getcwd.c

$(LIBUNIX_OBJS)/unistd_getcwd_debug.o : unistd_getcwd.c
	@echo "Compiling $< [$(TYPE):unix debug]"
	@$(CC) -o $(LIBUNIX_OBJS)/unistd_getcwd_debug.o -c $(DEPFLAGS) $(CFLAGS) -D__USE_MEM_TREES -D__MEM_DEBUG -DUNIX_PATH_SEMANTICS unistd_getcwd.c

##############################################################################

$(LIBC_OBJS) :
	$(MAKEDIR) $@

$(LIBC_OBJS)/libc.a : $(foreach file,$(C_LIB),$(LIBC_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(C_LIB),$(LIBC_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

$(LIBUNIX_OBJS) :
	$(MAKEDIR) $@

$(LIBUNIX_OBJS)/libunix.a : $(foreach file,$(UNIX_LIB),$(LIBUNIX_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(UNIX_LIB),$(LIBUNIX_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

$(LIBM_OBJS) :
	$(MAKEDIR) $@

$(LIBM_OBJS)/libm.a : $(foreach file,$(MATH_LIB_IEEE),$(LIBM_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(MATH_LIB_IEEE),$(LIBM_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

$(LIBM881_OBJS) :
	$(MAKEDIR) $@

$(LIBM881_OBJS)/libm881.a : $(foreach file,$(MATH_LIB_881),$(LIBM881_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(MATH_LIB_881),$(LIBM881_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

$(LIBNET_OBJS) :
	$(MAKEDIR) $@

$(LIBNET_OBJS)/libnet.a : $(foreach file,$(NET_LIB),$(LIBNET_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(NET_LIB),$(LIBNET_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

$(LIBDEBUG_OBJS) :
	$(MAKEDIR) $@

$(LIBDEBUG_OBJS)/libdebug.a : $(foreach file,$(DEBUG_LIB),$(LIBDEBUG_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(DEBUG_LIB),$(LIBDEBUG_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

$(LIBAMIGA_OBJS) :
	$(MAKEDIR) $@

$(LIBAMIGA_OBJS)/libamiga.a : $(foreach file,$(AMIGA_LIB),$(LIBAMIGA_OBJS)/$(file))
	-$(DELETE) $@
	@$(AR) $@ $(foreach file,$(AMIGA_LIB),$(LIBAMIGA_OBJS)/$(file))
	$(RANLIB) $@

##############################################################################

nrcrt0.o : nrcrt0.S
	@echo "Assembling $< [resident]"
	@$(CC) -traditional -o $@ -c nrcrt0.S

nr32crt0.o : nrcrt0.S
	@echo "Assembling $< [resident32]"
	@$(CC) -traditional -m68020 -DSMALL_DATA32 -o $@ -c nrcrt0.S

nbcrt0.o : ncrt0.S
	@echo "Assembling $< [small_data]"
	@$(CC) -traditional -DSMALL_DATA -o $@ -c ncrt0.S

nb32crt0.o : ncrt0.S
	@echo "Assembling $< [small_data32]"
	@$(CC) -traditional -m68020 -DSMALL_DATA32 -o $@ -c ncrt0.S

ncrt0.o : ncrt0.S
	@echo "Assembling $< [large_data]"
	@$(CC) -traditional -o $@ -c ncrt0.S

##############################################################################

CONSTRUCTOR_FILES = \
	amiga_rexxvars.c \
	dirent_closedir.c \
	locale_init_exit.c \
	math_init_exit.c \
	socket_init_exit.c \
	stdio_file_init.c \
	stdio_init_exit.c \
	stdlib_alloca.c \
	stdlib_arg.c \
	stdlib_malloc.c \
	stdlib_program_name.c \
	stdlib_setenv.c \
	time_clock.c \
	unistd_chdir_exit.c \
	unistd_init_exit.c \
	unistd_timer.c \
	unistd_wildcard_expand.c \
	usergroup_init_exit.c

touch_constructor_files:
	touch $(CONSTRUCTOR_FILES)

##############################################################################

# Object directory timestamps do not describe source changes.
C_OBJECTS      := $(addprefix $(LIBC_OBJS)/,$(C_LIB))
UNIX_OBJECTS   := $(addprefix $(LIBUNIX_OBJS)/,$(UNIX_LIB))
IEEE_OBJECTS   := $(addprefix $(LIBM_OBJS)/,$(MATH_LIB_IEEE))
FPU_OBJECTS    := $(addprefix $(LIBM881_OBJS)/,$(MATH_LIB_881))
NET_OBJECTS    := $(addprefix $(LIBNET_OBJS)/,$(NET_LIB))
DEBUG_OBJECTS  := $(addprefix $(LIBDEBUG_OBJS)/,$(DEBUG_LIB))
AMIGA_OBJECTS  := $(addprefix $(LIBAMIGA_OBJS)/,$(AMIGA_LIB))
OBJECTS        := $(C_OBJECTS) $(UNIX_OBJECTS) $(IEEE_OBJECTS) $(FPU_OBJECTS) \
                  $(NET_OBJECTS) $(DEBUG_OBJECTS) $(AMIGA_OBJECTS)

$(C_OBJECTS): | $(LIBC_OBJS)
$(UNIX_OBJECTS): | $(LIBUNIX_OBJS)
$(IEEE_OBJECTS): | $(LIBM_OBJS)
$(FPU_OBJECTS): | $(LIBM881_OBJS)
$(NET_OBJECTS): | $(LIBNET_OBJS)
$(DEBUG_OBJECTS): | $(LIBDEBUG_OBJS)
$(AMIGA_OBJECTS): | $(LIBAMIGA_OBJS)

# Changing Hunk constructor support must rebuild objects in both directions.
$(OBJECTS): $(BUILD_MAKEFILE) $(HUNK_CONFIG)

$(HUNK_CONFIG): | $(TYPE)
	-$(DELETE) $(if $(TYPE),$(TYPE)/).hunk-lists-$(if $(filter 1,$(HUNK_MODE)),0,1)
	touch $@

# Ignore old C dependency files for objects assembled directly from .S.
-include $(wildcard $(patsubst %.o,%.d,$(filter-out $(ASM_OBJECTS),$(OBJECTS))))

endif
