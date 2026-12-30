#include <openssl/sha.h>
#include <openssl/crypto.h>
#include <zlib.h>
#include <fcntl.h>
#include <sys/stat.h>
extern unsigned char _binary_notices_gz_start[], _binary_notices_gz_end[];
static char name[128];
static const char *html, *notes;
static uint32_t len, note_len;

// x86-64, little endian. Hash the whole file except its trailing digest.
#ifdef _WIN32
#include "win_assets.h"
#endif
static int load_bundle(int licenses) {
#ifdef _WIN32
  size_t n;
  unsigned char *p = map_self(&n);
  if (!p)
    return 0;
#else
  int fd = open("/proc/self/exe", O_RDONLY);
  struct stat st;
  if (fd < 0 || fstat(fd, &st) || st.st_size < 56 || st.st_size > 64000000)
    return 0;
  size_t n = st.st_size;
  unsigned char *p = mmap(NULL, n, PROT_READ, MAP_PRIVATE, fd, 0);
  close(fd);
  if (p == MAP_FAILED)
    return 0;
#endif
  unsigned char *footer = p + n - 56, digest[32];
  if (memcmp(footer, "H2NAPP01", 8) || !SHA256(p, n - 32, digest) ||
      memcmp(digest, p + n - 32, 32))
    return 0;
  uint32_t sizes[4];
  memcpy(sizes, footer + 8, sizeof sizes);
  size_t base = sizes[0], title = sizes[1];
  note_len = sizes[2];
  len = sizes[3];
  if (!title || title >= sizeof name || !len || len > 4000000 ||
      note_len > 1048576 || base + title + note_len + len + 56 != n)
    return 0;
  memcpy(name, p + base, title);
  notes = (const char *)p + base + title;
  html = notes + note_len;
  if (licenses)
    fwrite(notes, 1, note_len, stdout);
  return 1;
}
static int licenses(void) {
#ifdef _WIN32
  size_t length;
  const unsigned char *bytes = resource(102, &length);
  if (!bytes)
    return 1;
  z_stream z = {.next_in = (Bytef *)bytes, .avail_in = length};
#else
  z_stream z = {.next_in = _binary_notices_gz_start,
                .avail_in = _binary_notices_gz_end - _binary_notices_gz_start};
#endif
  if (inflateInit2(&z, 31) != Z_OK)
    return 1;
  int status;
  do {
    unsigned char buf[8192];
    z.next_out = buf;
    z.avail_out = sizeof buf;
    status = inflate(&z, Z_NO_FLUSH);
    fwrite(buf, 1, sizeof buf - z.avail_out, stdout);
  } while (status == Z_OK);
  inflateEnd(&z);
  return status != Z_STREAM_END;
}
