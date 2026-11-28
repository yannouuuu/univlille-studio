#include "export/zip.h"
#include "latex/project.h"
#include "miniz.h"
#include "platform/platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

static bool zip_add_dir_recursive(mz_zip_archive *zip, const char *disk_dir, const char *zip_prefix) {
#if defined(_WIN32)
  char pat[4096];
  if (!ul_path_join(pat, sizeof(pat), disk_dir, "*")) return false;
  int wlen = MultiByteToWideChar(CP_UTF8, 0, pat, -1, nullptr, 0);
  wchar_t *wp = malloc((size_t)wlen * sizeof(wchar_t));
  if (!wp) return false;
  MultiByteToWideChar(CP_UTF8, 0, pat, -1, wp, wlen);
  WIN32_FIND_DATAW ffd;
  HANDLE h = FindFirstFileW(wp, &ffd);
  free(wp);
  if (h == INVALID_HANDLE_VALUE) return true;
  bool ok = true;
  do {
    if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) continue;
    int ulen = WideCharToMultiByte(CP_UTF8, 0, ffd.cFileName, -1, nullptr, 0, nullptr, nullptr);
    char *name = malloc((size_t)ulen);
    if (!name) { ok = false; break; }
    WideCharToMultiByte(CP_UTF8, 0, ffd.cFileName, -1, name, ulen, nullptr, nullptr);

    char child_disk[4096], child_zip[4096];
    ul_path_join(child_disk, sizeof(child_disk), disk_dir, name);
    if (zip_prefix && zip_prefix[0]) {
      snprintf(child_zip, sizeof(child_zip), "%s/%s", zip_prefix, name);
    } else {
      snprintf(child_zip, sizeof(child_zip), "%s", name);
    }
    free(name);

    if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
      if (!zip_add_dir_recursive(zip, child_disk, child_zip)) { ok = false; break; }
    } else {
      uint8_t *data = nullptr;
      size_t len = 0;
      if (!ul_read_file(child_disk, &data, &len) ||
          !mz_zip_writer_add_mem(zip, child_zip, data, len, MZ_DEFAULT_COMPRESSION)) {
        free(data);
        ok = false;
        break;
      }
      free(data);
    }
  } while (FindNextFileW(h, &ffd));
  FindClose(h);
  return ok;
#else
  DIR *d = opendir(disk_dir);
  if (!d) return false;
  bool ok = true;
  struct dirent *ent;
  while ((ent = readdir(d)) != nullptr) {
    if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
    char child_disk[4096], child_zip[4096];
    if (!ul_path_join(child_disk, sizeof(child_disk), disk_dir, ent->d_name)) {
      ok = false;
      break;
    }
    if (zip_prefix && zip_prefix[0]) {
      snprintf(child_zip, sizeof(child_zip), "%s/%s", zip_prefix, ent->d_name);
    } else {
      snprintf(child_zip, sizeof(child_zip), "%s", ent->d_name);
    }
    struct stat st;
    if (stat(child_disk, &st) != 0) {
      ok = false;
      break;
    }
    if (S_ISDIR(st.st_mode)) {
      if (!zip_add_dir_recursive(zip, child_disk, child_zip)) {
        ok = false;
        break;
      }
    } else if (S_ISREG(st.st_mode)) {
      uint8_t *data = nullptr;
      size_t len = 0;
      if (!ul_read_file(child_disk, &data, &len) ||
          !mz_zip_writer_add_mem(zip, child_zip, data, len, MZ_DEFAULT_COMPRESSION)) {
        free(data);
        ok = false;
        break;
      }
      free(data);
    }
  }
  closedir(d);
  return ok;
#endif
}

bool ul_project_export_zip(const UlProject *p, const char *assets_root, const char *zip_path) {
  if (!p || !assets_root || !zip_path || !zip_path[0]) return false;

  char stage[4096];
  if (!ul_make_temp_dir("ulille-zip", stage, sizeof(stage))) return false;
  if (!ul_project_export_dir(p, assets_root, stage)) {
    ul_remove_tree(stage);
    return false;
  }

  char parent[4096];
  if (ul_path_dirname(zip_path, parent, sizeof(parent)) && strcmp(parent, ".") != 0) {
    ul_mkdir_p(parent);
  }

  mz_zip_archive zip;
  memset(&zip, 0, sizeof(zip));
  if (!mz_zip_writer_init_file(&zip, zip_path, 0)) {
    ul_remove_tree(stage);
    return false;
  }

  bool ok = zip_add_dir_recursive(&zip, stage, "");
  if (ok) ok = mz_zip_writer_finalize_archive(&zip);
  mz_zip_writer_end(&zip);
  ul_remove_tree(stage);
  return ok;
}
