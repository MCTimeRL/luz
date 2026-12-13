// WinHTTP file downloader, Windows CNG SHA-256 verifier, and path-safe miniz ZIP extractor.
#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace luz::inst {

using ProgressFn = std::function<void(uint64_t downloaded, uint64_t total)>;

// Downloads URL (https://, http://, or file://) to DESTPATH. Supports redirects and cancellation.
bool downloadFile(const std::wstring& url, const std::wstring& destPath, const ProgressFn& onProgress,
                  const std::atomic<bool>* cancel, std::string* err);

// Computes lowercase hex SHA-256 digest of FILEPATH via Windows CNG (bcrypt.dll).
bool sha256File(const std::wstring& filePath, std::string& outHex, std::string* err = nullptr);

// Extracts ZIPPATH into DESTDIR using miniz.
// If stripLeadingMods is true, entries starting with "mods/" have that prefix stripped so they land directly inside DESTDIR.
// Rejects path traversal ("..", absolute paths, drive letters). Skips any relative path inside `preservePrefixes`
// (case-insensitive, e.g. "Luz\\settings\\") if the destination file already exists.
// Populates `extractedFiles` with paths relative to DESTDIR (using '\\').
bool extractZipToDir(const std::wstring& zipPath, const std::wstring& destDir, bool stripLeadingMods,
                     const std::vector<std::wstring>& preservePrefixes, std::vector<std::string>& extractedFiles,
                     std::string* err = nullptr);

}  // namespace luz::inst
