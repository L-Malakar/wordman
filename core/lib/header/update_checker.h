#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <thread>

// Keeps Word-Man current: on every launch a background thread asks GitHub
// whether a release newer than this build exists; if it does, the title
// shows an update dialog and ONE CLICK downloads the new installer, starts
// it and closes the game. The same check also asks whether THIS build's own
// release still exists — a version removed from GitHub on purpose puts the
// game into a forced-update dialog it cannot dismiss (update or leave).
// All network work lives on worker threads - the game never blocks or
// stutters because of a check. Windows-only: on other platforms the check
// answers "up to date" and no UI ever appears.
class UpdateChecker {
public:
    enum State { Idle = 0, Checking, UpToDate, Available, Downloading, Ready, Failed,
                 Revoked };            // this build's release was removed from GitHub

    static UpdateChecker& get();          // one shared instance for the process

    void startCheck();                    // once per launch, right after the window opens
    bool recheck();                       // the About page's CHECK UPDATE button:
                                          // false when a check/download is already running
    void expireStaleCheck();              // every frame: a check that outlives its deadline is
                                          // declared dead, so the page can never sit on
                                          // "CHECKING GITHUB..." forever on an offline PC
    bool startDownload();                 // the UPDATE NOW button: download, run, quit
    void dismiss();                       // LATER: this launch stops asking
    bool dismissed() const;

    State state() const;
    int  progress() const;                // 0..100 while Downloading (0 = unknown size)
    std::string latestVersion() const;    // the remote tag ("0.1.6"), once known
    std::string downloadedPath() const;   // where the installer was saved

    static bool isNewer(const std::string& remote, const std::string& local);  // numeric x.y.z

private:
    UpdateChecker() = default;
    void checkWorker();
    void downloadWorker();

    std::atomic<int>  m_state{Idle};
    std::atomic<int>  m_progress{0};
    std::atomic<bool> m_dismissed{false};
    std::atomic<long long> m_checkStart{0};   // when the running check began (steady ms)
    mutable std::mutex m_mtx;             // guards the three strings below
    std::string m_latest;                 // the remote version tag
    std::string m_url;                    // the installer's download URL
    std::string m_path;                   // where the installer was saved
};
