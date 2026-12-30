#include <windows.h>
#include <io.h>
static const unsigned char *resource(int id, size_t *size) {
  HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
  if (!r)
    return NULL;
  *size = SizeofResource(NULL, r);
  return LockResource(LoadResource(NULL, r));
}
const unsigned char *h2n_font(size_t *size) { return resource(101, size); }
static unsigned char *map_self(size_t *n) {
  wchar_t path[32768];
  DWORD len = GetModuleFileNameW(NULL, path, 32768);
  if (!len || len >= 32768)
    return NULL;
  HANDLE file =
      CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL,
                  OPEN_EXISTING, 0, NULL);
  if (file == INVALID_HANDLE_VALUE)
    return NULL;
  LARGE_INTEGER size;
  HANDLE map = NULL;
  if (GetFileSizeEx(file, &size) && size.QuadPart >= 56 &&
      size.QuadPart <= 64000000)
    map = CreateFileMappingW(file, NULL, PAGE_READONLY, 0, 0, NULL);
  CloseHandle(file);
  if (!map)
    return NULL;
  unsigned char *p = MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0);
  CloseHandle(map);
  *n = size.QuadPart;
  return p;
}
