#include "download.h"

#include <windows.h>
#include <bcrypt.h>
#include <winhttp.h>

#include <algorithm>
#include <cstdio>
#include <cwctype>
#include <filesystem>

#include "core/catalog.h"
#include "miniz.h"

namespace luz::inst {
namespace {

namespace fs = std::filesystem;

std::wstring lowerW(std::wstring s) {
    for (wchar_t& c : s) c = static_cast<wchar_t>(towlower(c));
    return s;
}

bool isSafeRelativePath(const std::string& raw, std::wstring& normalizedRel) {
    if (raw.empty()) return false;
    if (raw[0] == '/' || raw[0] == '\\') return false;
    if (raw.size() >= 2 && raw[1] == ':') return false;
    std::string clean;
    clean.reserve(raw.size());
    for (unsigned char c : raw) {
        if (c < 0x20) return false;
        clean += (c == '/') ? '\\' : static_cast<char>(c);
    }
    // Check each path segment.
    size_t pos = 0;
    std::vector<std::string> segs;
    while (pos < clean.size()) {
        size_t next = clean.find('\\', pos);
        std::string seg = next == std::string::npos ? clean.substr(pos) : clean.substr(pos, next - pos);
        if (seg == "..") return false;
        if (!seg.empty() && seg != ".") segs.push_back(std::move(seg));
        if (next == std::string::npos) break;
        pos = next + 1;
    }
    if (segs.empty()) return false;
    std::string joined;
    for (size_t i = 0; i < segs.size(); ++i) {
        if (i) joined += '\\';
        joined += segs[i];
    }
    normalizedRel = utf8ToWide(joined);
    return !normalizedRel.empty();
}

}  // namespace

bool downloadFile(const std::wstring& url, const std::wstring& destPath, const ProgressFn& onProgress,
                  const std::atomic<bool>* cancel, std::string* err) {
    std::error_code ec;
    fs::create_directories(fs::path(destPath).parent_path(), ec);

    // Local file:// URL (for offline testing and local staging).
    if (url.rfind(L"file://", 0) == 0) {
        std::wstring src = url.substr(7);
        if (src.size() >= 3 && src[0] == L'/' && src[2] == L':') src.erase(0, 1);
        for (wchar_t& ch : src)
            if (ch == L'/') ch = L'\\';
        if (!CopyFileW(src.c_str(), destPath.c_str(), FALSE)) {
            if (err) *err = "failed to copy local file URL";
            return false;
        }
        LARGE_INTEGER sz{};
        HANDLE f = CreateFileW(destPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            GetFileSizeEx(f, &sz);
            CloseHandle(f);
        }
        if (onProgress) onProgress(static_cast<uint64_t>(sz.QuadPart), static_cast<uint64_t>(sz.QuadPart));
        return true;
    }

    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t host[256]{};
    wchar_t path[4096]{};
    parts.lpszHostName = host;
    parts.dwHostNameLength = static_cast<DWORD>(std::size(host));
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &parts)) {
        if (err) *err = "invalid download URL";
        return false;
    }

    HINTERNET session = WinHttpOpen(L"LuzInstaller/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                    WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        if (err) *err = "WinHttpOpen failed";
        return false;
    }
    WinHttpSetTimeouts(session, 15000, 15000, 30000, 60000);

    HINTERNET conn = WinHttpConnect(session, host, parts.nPort, 0);
    if (!conn) {
        WinHttpCloseHandle(session);
        if (err) *err = "WinHttpConnect failed";
        return false;
    }

    const DWORD flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET req = WinHttpOpenRequest(conn, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       flags);
    if (!req) {
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        if (err) *err = "WinHttpOpenRequest failed";
        return false;
    }
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));

    BOOL ok = WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
              WinHttpReceiveResponse(req, nullptr);
    DWORD status = 0;
    DWORD slen = sizeof(status);
    if (ok)
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            &status, &slen, WINHTTP_NO_HEADER_INDEX);
    if (!ok || status < 200 || status >= 300) {
        if (err) *err = ok ? ("HTTP " + std::to_string(status)) : "download connection failed";
        WinHttpCloseHandle(req);
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        return false;
    }

    uint64_t totalBytes = 0;
    wchar_t clenBuf[64]{};
    DWORD clenSz = sizeof(clenBuf);
    if (WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, clenBuf, &clenSz,
                            WINHTTP_NO_HEADER_INDEX)) {
        totalBytes = _wcstoui64(clenBuf, nullptr, 10);
    }

    const std::wstring partPath = destPath + L".part";
    HANDLE out = CreateFileW(partPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) {
        if (err) *err = "could not create temporary download file";
        WinHttpCloseHandle(req);
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        return false;
    }

    uint64_t doneBytes = 0;
    std::vector<char> buf(65536);
    bool success = true;
    for (;;) {
        if (cancel && cancel->load()) {
            if (err) *err = "cancelled";
            success = false;
            break;
        }
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(req, &avail)) {
            if (err) *err = "network read error";
            success = false;
            break;
        }
        if (avail == 0) break;
        while (avail > 0) {
            const DWORD want = static_cast<DWORD>(std::min<size_t>(avail, buf.size()));
            DWORD got = 0;
            if (!WinHttpReadData(req, buf.data(), want, &got) || got == 0) {
                if (err) *err = "incomplete network read";
                success = false;
                break;
            }
            DWORD wrote = 0;
            if (!WriteFile(out, buf.data(), got, &wrote, nullptr) || wrote != got) {
                if (err) *err = "disk write error";
                success = false;
                break;
            }
            doneBytes += got;
            avail -= got;
            if (onProgress) onProgress(doneBytes, totalBytes);
        }
        if (!success) break;
    }

    CloseHandle(out);
    WinHttpCloseHandle(req);
    WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);

    if (!success) {
        DeleteFileW(partPath.c_str());
        return false;
    }
    if (!MoveFileExW(partPath.c_str(), destPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(partPath.c_str());
        if (err) *err = "could not move downloaded file into place";
        return false;
    }
    if (onProgress) onProgress(doneBytes, totalBytes ? totalBytes : doneBytes);
    return true;
}

bool sha256File(const std::wstring& filePath, std::string& outHex, std::string* err) {
    outHex.clear();
    HANDLE f = CreateFileW(filePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (err) *err = "cannot open file for SHA-256";
        return false;
    }

    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    DWORD objLen = 0, hashLen = 0, cbData = 0;
    bool ok = BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0)) &&
              BCRYPT_SUCCESS(BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&objLen),
                                               sizeof(objLen), &cbData, 0)) &&
              BCRYPT_SUCCESS(BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashLen),
                                               sizeof(hashLen), &cbData, 0));

    std::vector<UCHAR> obj(objLen);
    std::vector<UCHAR> digest(hashLen);
    if (ok) ok = BCRYPT_SUCCESS(BCryptCreateHash(alg, &hash, obj.data(), objLen, nullptr, 0, 0));

    std::vector<UCHAR> buf(65536);
    while (ok) {
        DWORD got = 0;
        if (!ReadFile(f, buf.data(), static_cast<DWORD>(buf.size()), &got, nullptr)) {
            ok = false;
            break;
        }
        if (got == 0) break;
        ok = BCRYPT_SUCCESS(BCryptHashData(hash, buf.data(), got, 0));
    }

    if (ok) ok = BCRYPT_SUCCESS(BCryptFinishHash(hash, digest.data(), hashLen, 0));
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(f);

    if (!ok) {
        if (err) *err = "SHA-256 calculation failed";
        return false;
    }
    static constexpr char kHex[] = "0123456789abcdef";
    outHex.reserve(digest.size() * 2);
    for (UCHAR b : digest) {
        outHex += kHex[b >> 4];
        outHex += kHex[b & 0x0F];
    }
    return true;
}

bool extractZipToDir(const std::wstring& zipPath, const std::wstring& destDir, bool stripLeadingMods,
                     const std::vector<std::wstring>& preservePrefixes, std::vector<std::string>& extractedFiles,
                     std::string* err) {
    extractedFiles.clear();
    // Read zip file into memory (Luz component zips are small, < 20 MB, and avoids narrow-path issues on Unicode Windows paths).
    HANDLE f = CreateFileW(zipPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (err) *err = "cannot open zip archive";
        return false;
    }
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(f, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 256LL * 1024 * 1024) {
        CloseHandle(f);
        if (err) *err = "zip archive empty or too large";
        return false;
    }
    std::vector<unsigned char> zipData(static_cast<size_t>(sz.QuadPart));
    DWORD got = 0;
    const BOOL readOk = ReadFile(f, zipData.data(), static_cast<DWORD>(zipData.size()), &got, nullptr) &&
                        got == zipData.size();
    CloseHandle(f);
    if (!readOk) {
        if (err) *err = "failed reading zip archive";
        return false;
    }

    mz_zip_archive zip{};
    if (!mz_zip_reader_init_mem(&zip, zipData.data(), zipData.size(), 0)) {
        if (err) *err = "corrupt or invalid zip archive";
        return false;
    }

    std::vector<std::wstring> preserveLow;
    for (const auto& p : preservePrefixes) preserveLow.push_back(lowerW(p));

    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < count; ++i) {
        if (mz_zip_reader_is_file_a_directory(&zip, i)) continue;
        mz_zip_archive_file_stat st{};
        if (!mz_zip_reader_file_stat(&zip, i, &st)) {
            mz_zip_reader_end(&zip);
            if (err) *err = "could not read zip entry metadata";
            return false;
        }
        std::wstring rel;
        if (!isSafeRelativePath(st.m_filename, rel)) {
            mz_zip_reader_end(&zip);
            if (err) *err = std::string("unsafe path in zip: ") + st.m_filename;
            return false;
        }
        if (stripLeadingMods) {
            const std::wstring lo = lowerW(rel);
            if (lo.rfind(L"mods\\", 0) == 0) {
                rel = rel.substr(5);
            } else {
                // Skip top-level docs/README inside a release zip when installing straight into mods\.
                continue;
            }
        }
        if (rel.empty()) continue;

        const std::wstring targetPath = destDir + L"\\" + rel;
        const std::wstring relLow = lowerW(rel);
        bool skipPreserve = false;
        for (const auto& pref : preserveLow) {
            if (relLow.rfind(pref, 0) == 0 && GetFileAttributesW(targetPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
                skipPreserve = true;
                break;
            }
        }
        if (skipPreserve) continue;

        size_t uncompSize = 0;
        void* mem = mz_zip_reader_extract_to_heap(&zip, i, &uncompSize, 0);
        if (!mem) {
            mz_zip_reader_end(&zip);
            if (err) *err = std::string("failed extracting ") + st.m_filename;
            return false;
        }

        std::error_code ec;
        fs::create_directories(fs::path(targetPath).parent_path(), ec);
        const std::wstring tmpPath = targetPath + L".luznew";
        HANDLE out = CreateFileW(tmpPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        bool wroteOk = false;
        if (out != INVALID_HANDLE_VALUE) {
            DWORD wrote = 0;
            wroteOk = (uncompSize == 0) ||
                      (WriteFile(out, mem, static_cast<DWORD>(uncompSize), &wrote, nullptr) && wrote == uncompSize);
            CloseHandle(out);
        }
        mz_free(mem);
        if (!wroteOk) {
            DeleteFileW(tmpPath.c_str());
            mz_zip_reader_end(&zip);
            if (err) *err = "failed writing " + wideToUtf8(targetPath);
            return false;
        }
        if (!MoveFileExW(tmpPath.c_str(), targetPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            const DWORD winErr = GetLastError();
            DeleteFileW(tmpPath.c_str());
            mz_zip_reader_end(&zip);
            if (err) *err = "file is in use (" + wideToUtf8(rel) + ", error " + std::to_string(winErr) + ")";
            return false;
        }
        extractedFiles.push_back(wideToUtf8(rel));
    }

    mz_zip_reader_end(&zip);
    return true;
}

}  // namespace luz::inst
