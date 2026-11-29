#ifndef BIO2_HOST_UI_H
#define BIO2_HOST_UI_H
/* Host start-up, settings menu and disc choice (pc/src/host_ui.c).
 * 1: start the game, 0: host UI finished/cancelled, -1: invalid arguments/image. */
int pcHostStartup(int argc, char** argv, const char** disc);
/* Logs an error and, when no terminal shows the log, also shows it in a message window naming the log file. */
void pcHostReportError(const char* format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 1, 2)))
#endif
    ;
/* The preferences folder (settings.ini, log, crash reports, memory cards). */
const char* pcHostConfigDir(void);
/* Graphics -> Aspect ratio -> Widescreen (16:9) (pc/src/widescreen.c) */
void pcWidescreenSet(int enabled);
int pcWidescreenGet(void);
#endif
