#include "test/jemalloc_test.h"

#include "jemalloc/internal/os/overcommit.h"

#ifdef __linux__
#  include <fcntl.h>
#  include <unistd.h>

static void
write_file(const char *path, const char *contents) {
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	assert_d_ne(fd, -1, "Unexpected open() error for %s", path);
	size_t len = strlen(contents);
	assert_zd_eq(write(fd, contents, len), (ssize_t)len,
	    "Unexpected write() error for %s", path);
	close(fd);
}

static void
make_tmp_dir(char *dir, size_t size) {
	const char *tmpdir = getenv("TMPDIR");
	if (tmpdir == NULL || tmpdir[0] == '\0') {
		tmpdir = "/tmp";
	}
	malloc_snprintf(dir, size, "%s/jemalloc_os_overcommit_XXXXXX", tmpdir);
	assert_ptr_not_null(mkdtemp(dir), "Unexpected mkdtemp() error");
}
#endif

TEST_BEGIN(test_overcommit_modes) {
#ifndef __linux__
	test_skip("/proc/sys/vm/overcommit_memory is Linux only");
#else
	char dir[256], path[512];
	make_tmp_dir(dir, sizeof(dir));
	malloc_snprintf(path, sizeof(path), "%s/overcommit_memory", dir);

	write_file(path, "0\n");
	expect_true(os_overcommits_proc_file(path), "Mode 0 overcommits");
	write_file(path, "1\n");
	expect_true(os_overcommits_proc_file(path), "Mode 1 overcommits");
	write_file(path, "2\n");
	expect_false(
	    os_overcommits_proc_file(path), "Mode 2 does not overcommit");
	write_file(path, "");
	expect_false(os_overcommits_proc_file(path),
	    "An empty file keeps the conservative answer");

	unlink(path);
	rmdir(dir);
#endif
}
TEST_END

TEST_BEGIN(test_overcommit_without_procfs) {
#ifndef __linux__
	test_skip("/proc/sys/vm/overcommit_memory is Linux only");
#else
	char dir[256], path[512];
	make_tmp_dir(dir, sizeof(dir));

	malloc_snprintf(path, sizeof(path), "%s/overcommit_memory", dir);
	expect_true(os_overcommits_proc_file(path),
	    "A missing file means no procfs: assume the kernel default");
	malloc_snprintf(path, sizeof(path), "%s/sys/vm/overcommit_memory", dir);
	expect_true(os_overcommits_proc_file(path),
	    "A missing directory means no procfs: assume the kernel default");

	/*
	 * A path through a regular file fails to open with ENOTDIR, which is
	 * not "no procfs".
	 */
	char file[512];
	malloc_snprintf(file, sizeof(file), "%s/overcommit_memory", dir);
	write_file(file, "0\n");
	malloc_snprintf(path, sizeof(path), "%s/overcommit_memory/x", dir);
	expect_false(os_overcommits_proc_file(path),
	    "Other open() errors keep the conservative answer");

	unlink(file);
	rmdir(dir);
#endif
}
TEST_END

int
main(void) {
	return test(test_overcommit_modes, test_overcommit_without_procfs);
}
