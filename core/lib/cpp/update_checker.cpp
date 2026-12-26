#include "update_checker.h"
#include "version.h"

#include <chrono>
#include <cstdio>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#endif

// Where the game looks: the LATEST release on the project's GitHub page.
// The release the CI workflow publishes carries Wordman_v<version>-setup.exe;
// that installer is what the one-click update downloads and runs.
static const wchar_t* kApiHost = L"api.github.com";
static const wchar_t* kApiPath = L"/repos/L-Malakar/Wordman/releases/latest";
// The tag of the build that is running: a 404 here (while the request above
// succeeds) proves the version was removed from GitHub on purpose.
static const wchar_t* kOwnTagPath = L"/repos/L-Malakar/Wordman/releases/tags/";

#ifdef _WIN32
namespace {

// One HTTPS GET. GitHub's API answers only to requests with a User-Agent,
// and MinGW-built exes often cannot validate GitHub's full certificate
// chain, so certificate warnings are tolerated: the check is advisory, and
// the installer only ever runs because the player clicked UPDATE NOW.
bool openGet(HINTERNET& session, HINTERNET& connect, HINTERNET& request,
             const wchar_t* host, const wchar_t* path) {
    session = WinHttpOpen(L"Word-Man-Update-Check", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    // v0.1.5 fix: give up quickly on a dead connection. Without these
    // timeouts an offline machine held the check open for minutes and the
    // About page seemed frozen on "CHECKING GITHUB..." — and the manual
    // button refused to re-run while the stuck check held its state
    // (resolve, connect, send, receive, in milliseconds).
    WinHttpSetTimeouts(session, 4000, 4000, 4000, 8000);
    connect = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connect) return false;
    request = WinHttpOpenRequest(connect, L"GET", path, nullptr,
                                 WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                 WINHTTP_FLAG_SECURE);
    if (!request) return false;
    DWORD sec = SECURITY_FLAG_IGNORE_UNKNOWN_CA |
                SECURITY_FLAG_IGNORE_CERT_CN_INVALID |
                SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE;
    WinHttpSetOption(request, WINHTTP_OPTION_SECURITY_FLAGS, &sec, sizeof(sec));
    const wchar_t* headers = L"User-Agent: Word-Man-Update-Check\r\nAccept: */*\r\n";
    // The last argument is a DWORD_PTR context, not a pointer: MinGW's
    // winhttp.h rejects nullptr there (real CI failure), so it stays 0.
    return WinHttpSendRequest(request, headers, DWORD(-1), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
           WinHttpReceiveResponse(request, nullptr);
}

void closeHandles(HINTERNET& request, HINTERNET& connect, HINTERNET& session) {
    if (request) WinHttpCloseHandle(request);
    if (connect) WinHttpCloseHandle(connect);
    if (session) WinHttpCloseHandle(session);
    request = connect = session = nullptr;
}

DWORD responseStatus(HINTERNET request) {
    DWORD status = 0, size = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
    return status;
}

// Reads the response in chunks: into the string when `body` is given, into
// the file when `file` is given (with progress for the big installer).
bool readAll(HINTERNET request, std::string* body, FILE* file,
             unsigned long long expected, std::atomic<int>* progress) {
    unsigned long long got = 0;
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request, &available) || available == 0) break;
        std::vector<char> chunk(available);
        DWORD read = 0;
        if (!WinHttpReadData(request, chunk.data(), available, &read) || read == 0) break;
        if (body) body->append(chunk.data(), read);
        if (file && std::fwrite(chunk.data(), 1, read, file) != read) return false;
        got += read;
        if (file && expected > 0 && progress)
            progress->store(static_cast<int>(got * 100 / expected));
    }
    return true;
}

// Tiny JSON extraction: the value of "key" as a string (the fields we need
// carry no escapes - tags are "0.1.6" and URLs are plain).
std::string jsonFind(const std::string& body, const std::string& key) {
    const std::string pat = "\"" + key + "\":\"";
    const size_t p = body.find(pat);
    if (p == std::string::npos) return {};
    const size_t s = p + pat.size();
    const size_t e = body.find('"', s);
    return e == std::string::npos ? std::string() : body.substr(s, e - s);
}

// The release asset this build updates itself with: the FIRST download URL
// that ends in "-setup.exe" (the Windows installer the CI workflow builds).
std::string findSetupUrl(const std::string& body) {
    const std::string key = "\"browser_download_url\":\"";
    for (size_t p = body.find(key); p != std::string::npos; p = body.find(key, p + 1)) {
        const size_t s = p + key.size();
        const size_t e = body.find('"', s);
        if (e == std::string::npos) break;
        const std::string url = body.substr(s, e - s);
        if (url.size() >= 10 && url.compare(url.size() - 10, 10, "-setup.exe") == 0)
            return url;
    }
    return {};
}

} // namespace
#endif

UpdateChecker& UpdateChecker::get() {
    // Leaked on purpose: the worker threads are detached and may still be
    // writing their result while the process exits - a leak beats a race.
    static UpdateChecker* s = new UpdateChecker();
    return *s;
}

std::string UpdateChecker::latestVersion() const {
    std::lock_guard<std::mutex> lk(m_mtx);
    return m_latest;
}

std::string UpdateChecker::downloadedPath() const {
    std::lock_guard<std::mutex> lk(m_mtx);
    return m_path;
}

UpdateChecker::State UpdateChecker::state() const { return static_cast<State>(m_state.load()); }
int  UpdateChecker::progress()   const { return m_progress.load(); }
void UpdateChecker::dismiss()    { m_dismissed.store(true); }
bool UpdateChecker::dismissed()  const { return m_dismissed.load(); }

// Numeric x.y.z compare ("0.1.10" is newer than "0.1.9"); anything that does
// not parse as numbers simply never counts as newer.
bool UpdateChecker::isNewer(const std::string& remote, const std::string& local) {
    struct Ver { int a = 0, b = 0, c = 0; };
    auto split = [](const std::string& s) {
        Ver v;
        int idx = 0;
        for (const char ch : s) {
            if (ch == '.') { if (++idx > 2) break; }
            else if (ch >= '0' && ch <= '9') {
                const int d = ch - '0';
                if (idx == 0) v.a = v.a * 10 + d;
                else if (idx == 1) v.b = v.b * 10 + d;
                else v.c = v.c * 10 + d;
            } else break;
        }
        return v;
    };
    const Ver r = split(remote), l = split(local);
    if (r.a != l.a) return r.a > l.a;
    if (r.b != l.b) return r.b > l.b;
    return r.c > l.c;
}

void UpdateChecker::startCheck() {
    recheck();                            // the launch check and the About page's
}                                         // manual button share one code path

bool UpdateChecker::recheck() {
    for (;;) {                            // only from a settled state - never while
        const int st = m_state.load();    // a check or a download is still running
        if (st != Idle && st != UpToDate && st != Available && st != Failed &&
            st != Revoked) return false;  // a revoked build may re-check (the release
                                          // may have been restored)
        int expected = st;
        if (m_state.compare_exchange_strong(expected, Checking)) break;
    }
    m_dismissed.store(false);             // a manual check always asks again
    m_checkStart.store(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
    std::thread([this] { checkWorker(); }).detach();
    return true;
}

// v0.1.5 fix: called every frame by the game. A check that outlives its
// deadline is declared dead, so the About page can never sit on "CHECKING
// GITHUB..." forever — some offline machines hang past WinHTTP's own
// timeouts (proxy auto-detection, DNS quirks), and that read like a frozen
// screen. The page then shows CHECK FAILED - OFFLINE?; the stuck worker,
// if it ever does finish, simply overwrites this verdict with the real one.
void UpdateChecker::expireStaleCheck() {
    if (m_state.load() != Checking) return;
    const long long started = m_checkStart.load();
    if (started == 0) return;
    const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    if (now - started > 15000) m_state.store(Failed);
}

bool UpdateChecker::startDownload() {
    const State st = state();
    if (st != Available && st != Failed && st != Revoked) return false;   // nothing to download (yet)
    m_state.store(Downloading);
    m_progress.store(0);
    std::thread([this] { downloadWorker(); }).detach();
    return true;
}

void UpdateChecker::checkWorker() {
#ifdef _WIN32
    HINTERNET session = nullptr, connect = nullptr, request = nullptr;
    std::string body;
    bool ok = false;
    if (openGet(session, connect, request, kApiHost, kApiPath) &&
        responseStatus(request) == 200)
        ok = readAll(request, &body, nullptr, 0, nullptr);
    closeHandles(request, connect, session);

    if (!ok) { m_state.store(Failed); return; }   // quietly: no nagging on a dead connection
    const std::string tag = jsonFind(body, "tag_name");
    const std::string url = findSetupUrl(body);
    if (tag.empty() || url.empty()) { m_state.store(UpToDate); return; }

    if (tag != WORDMAN_VERSION) {
        // A DIFFERENT release is the latest. Before anything else, ask
        // GitHub whether THIS build's own release still exists. Connectivity
        // is already proven by the request above, so a clean 404 here means
        // the version was removed on purpose: the game goes into a forced
        // update (the dialog has no LATER) pointing at the release that
        // remains. Any other answer (timeout, 5xx, rate limit) stays
        // advisory — an uncertain verdict never locks a player out.
        bool ownGone = false;
        {
            HINTERNET s2 = nullptr, c2 = nullptr, r2 = nullptr;
            const std::string ownTag = WORDMAN_VERSION;
            const std::wstring ownPath = std::wstring(kOwnTagPath) +
                                         std::wstring(ownTag.begin(), ownTag.end());
            if (openGet(s2, c2, r2, kApiHost, ownPath.c_str()))
                ownGone = responseStatus(r2) == 404;
            closeHandles(r2, c2, s2);
        }
        if (ownGone) {
            { std::lock_guard<std::mutex> lk(m_mtx); m_latest = tag; m_url = url; }
            m_state.store(Revoked);       // this build was taken down: update or leave
            return;
        }
    }

    if (!isNewer(tag, WORDMAN_VERSION)) {
        m_state.store(UpToDate);                  // this build is the current release
        return;
    }
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        m_latest = tag;
        m_url = url;
    }
    m_state.store(Available);                     // the title may ask the player
#else
    m_state.store(UpToDate);                      // the update UI is Windows-only
#endif
}

void UpdateChecker::downloadWorker() {
#ifdef _WIN32
    std::string url, tag;
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        url = m_url;
        tag = m_latest;
    }
    if (url.empty()) { m_state.store(Failed); return; }

    // Split "https://host/path..." - GitHub answers the asset request with a
    // redirect to its CDN, which WinHTTP follows on its own.
    if (url.compare(0, 8, "https://") != 0) { m_state.store(Failed); return; }
    const size_t hostEnd = url.find('/', 8);
    if (hostEnd == std::string::npos) { m_state.store(Failed); return; }
    const std::string hostA = url.substr(8, hostEnd - 8);
    const std::string pathA = url.substr(hostEnd);
    const std::wstring host(hostA.begin(), hostA.end());   // ASCII only
    const std::wstring path(pathA.begin(), pathA.end());

    wchar_t tempDir[MAX_PATH + 1] = {};
    if (GetTempPathW(MAX_PATH, tempDir) == 0) { m_state.store(Failed); return; }
    const std::wstring dest = std::wstring(tempDir) + L"Wordman_v" +
                              std::wstring(tag.begin(), tag.end()) + L"-setup.exe";

    FILE* file = _wfopen(dest.c_str(), L"wb");
    if (!file) { m_state.store(Failed); return; }

    HINTERNET session = nullptr, connect = nullptr, request = nullptr;
    bool ok = false;
    unsigned long long expected = 0;
    if (openGet(session, connect, request, host.c_str(), path.c_str()) &&
        responseStatus(request) == 200) {
        // The size feeds the progress number (0 = unknown: the dialog just
        // says DOWNLOADING without a percent).
        DWORD len = 0, size = sizeof(len);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &len, &size, WINHTTP_NO_HEADER_INDEX))
            expected = len;
        ok = readAll(request, nullptr, file, expected, &m_progress);
    }
    closeHandles(request, connect, session);
    std::fclose(file);

    if (!ok) {
        DeleteFileW(dest.c_str());                // no half installers in %TEMP%
        m_state.store(Failed);
        return;
    }
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        m_path.assign(dest.begin(), dest.end());  // the temp path is ASCII
    }
    // One click, one update: the installer opens on top of the game, and the
    // game window closes itself so its files can be replaced.
    ShellExecuteW(nullptr, L"open", dest.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    m_state.store(Ready);
#else
    m_state.store(Failed);
#endif
}
