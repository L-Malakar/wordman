#pragma once
#include "ui_panel.h"
#include "key_binds.h"
#include "skins.h"
#include "update_checker.h"

// What each screen looks like. The ids are what Panel::mousePressed returns.
namespace Menus {
enum Id { BtnPlay = 1, BtnQuit, BtnResume, BtnMenu, BtnMute, BtnRetry, BtnNext, BtnPause, BtnInfo, BtnBack, BtnClassic, BtnWordMode, BtnSpin, BtnPlayWord, BtnSkip, BtnQuitYes, BtnQuitCancel, BtnSettings, BtnFullscreen, BtnResetScores, BtnAbout, BtnAboutBack, BtnAboutSrc, BtnAboutZip, BtnAboutBug, BtnAboutFeat, BtnAboutDev, BtnUninstall, BtnKeyBinds, BtnBindUp, BtnBindDown, BtnBindLeft, BtnBindRight, BtnBindAltUp, BtnBindAltDown, BtnBindAltLeft, BtnBindAltRight, BtnBindPause, BtnBindMute, BtnBindsReset, BtnBindRUp, BtnBindRDown, BtnBindRLeft, BtnBindRRight, BtnBindRAUp, BtnBindRADown, BtnBindRALeft, BtnBindRARight, BtnBindRPause, BtnBindRMute, BtnSnakeMode, BtnSkinPrev, BtnSkinNext, BtnUpdateNow, BtnUpdateLater, BtnCheckUpdate, BtnScores, BtnScoresBack, BtnResetClassic, BtnResetWord, BtnResetSnake, BtnResetAllScores, BtnSkinInfo, BtnSkinInfoBack, BtnUpdateExit, BtnReverse, BtnModeInfoWord, BtnModeInfoSnake, BtnModeInfoSoon, BtnModesInfoBack, BtnResolution, BtnResPick, BtnHelp, BtnProfile, BtnProfileBack, BtnProfileShare, BtnProfileCorner, BtnShareCopy, BtnShareWhatsapp, BtnShareTelegram, BtnShareTwitter, BtnShareFacebook, BtnShareReddit, BtnShareEmail, BtnShareBack };
enum ModeInfoPage { MiWord, MiSnake, MiSoon };   // which (i) was pressed: a locked mode's rule, or the coming-soon tease

void buildTitle(Panel& p, Skins::Skin skin);                // PLAY / INFO / QUIT + the skin zone
void buildHudButtons(Panel& p);                              // the little pause button while playing
void buildPause(Panel& p, float volume01, bool muted);
void buildDeath(Panel& p, int score, int highScore, int level);
void buildPass(Panel& p, int level, int score);
void buildModeSelect(Panel& p, bool comingSoon, bool wordUnlocked, bool snakeUnlocked);   // Classic / Word Finding / Pac-Snake (the latter two earnable)
void buildWordSlot(Panel& p, bool finished, int letters);
void buildWordSpin(Panel& p, bool finished, int letters, int level);   // in-game spin: only BACK
void buildWordWin(Panel& p, const std::string& word, int level, int score, float seconds, int bonus);   // "WORD FOUND!" screen   // text and buttons under the slot machine
void buildSettings(Panel& p, float volume01, bool muted, bool fullscreen = false, bool scoresCleared = false, bool canUninstall = false, const std::string& resLabel = "AUTO");    // sound + display settings (+ UNINSTALL when installed); resLabel = the RESOLUTION button's value
void buildResolution(Panel& p, const std::vector<std::string>& options, int current);   // the RESOLUTION page: one row per size (built for the device), the live choice checked
void buildResAutoWarning(Panel& p);                          // v0.1.6: shown before leaving AUTO resolution (the change is optional)
void buildKeyBinds(Panel& p, const KeyBinds& binds, int rebindSlot, const std::string& note = "");   // rebind the keyboard actions (rebindSlot = waiting for a key; note = red warning line)
void buildUninstallWarning(Panel& p);                        // shown before the uninstall Yes/No question
void buildConfirm(Panel& p, const char* line1, const char* line2);   // Yes/No screen (exit, restart, menu, reset scores, uninstall)
void buildUpdate(Panel& p, const std::string& ver, UpdateChecker::State st, int progress);   // update dialog: one click to the new release
void buildInfo(Panel& p);                                    // controls and credits
void buildAbout(Panel& p, const std::string& ver, UpdateChecker::State st, bool offline = false);   // links: source, bugs, features, dev - plus the live updater line (CHECK UPDATE answers here); offline = the check says this machine has no internet: the browser links go dull
void buildScores(Panel& p, int classic, int word, int snake);   // HIGH SCORES: the best run on each of the three maps
void buildProfile(Panel& p, bool justShared = false);            // PROFILE: the whole career the history system keeps (v0.1.7); justShared swaps the note line for the clipboard answer
void buildShare(Panel& p);                     // the share sheet (v0.1.7): COPY TEXT + the app rows the PROFILE page's SHARE button opens
void buildSkinInfo(Panel& p, Skins::Skin s);                    // a locked skin's mission page: the goal and its N/M progress
void buildModeInfo(Panel& p, ModeInfoPage m);   // a locked mode row's (i): its unlock rule; the COMING SOON slot's (i) only says COMING SOON!!
}
