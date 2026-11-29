/* Host settings/disc UI, the same menu as the Parasite Eve II PC port (parasite-eve-ii-pc
 * src/port/host_ui.c, itself adapted from parasite-eve-pc): Plex painter + SDL_GPU compositor,
 * modal event ownership, native file dialogs, audio/clock pause and pad reset.
 * Pages: Graphics (picture detail, aspect ratio, dithering, geometry correction, fullscreen,
 * antialiasing, model filtering, smooth lighting), Controls (keyboard bindings), Audio (master
 * volume) and Discs (Leon's and Claire's disc images).
 * Kept separate from the game headers: their types are not SDL's. */
#include <SDL3/SDL.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <time.h>
#ifdef _WIN32
#include <io.h>
#define isatty _isatty
#define fileno _fileno
#else
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <psyz.h>
#include <psyz/audio.h>
#include <psyz/cd.h>
#include <psyz/video.h>
#include <psyz/overlay.h>
#include <psyz/overlay_sdl3.h>
#include <psyz/overlay_sdl3_gpu.h>
#include <libgpu.h>
#include "port/host_ui.h"
#include "port/crash_report.h"
#include "pc_host.h"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
/* stb_truetype defines helpers this file does not call; keep the warning on for the rest of the port. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "ui/stb_truetype.h"
#pragma GCC diagnostic pop
#include "ui/fonts/ibm_plex_sans.ttf.inc"
#include "../../third_party/psyz/external/SDL/src/render/gpu/shaders/tri_texture.vert.spv.h"
#include "../../third_party/psyz/external/SDL/src/render/gpu/shaders/tri_texture.vert.msl.h"
#include "../../third_party/psyz/external/SDL/src/render/gpu/shaders/tri_texture.vert.dxil.h"
#include "../../third_party/psyz/external/SDL/src/render/gpu/shaders/texture_rgba.frag.spv.h"
#include "../../third_party/psyz/external/SDL/src/render/gpu/shaders/texture_rgba.frag.msl.h"
#include "../../third_party/psyz/external/SDL/src/render/gpu/shaders/texture_rgba.frag.dxil.h"

enum { OVERLAY_HEADER_H=128, OVERLAY_ROW_H=46, OVERLAY_ACTION_GAP=14,
       OVERLAY_FOOTER_H=90, OVERLAY_REFERENCE_H=820, OVERLAY_PANEL_W=680 };
typedef struct { uint8_t* pixels; int w,h; } OverlaySurface;
typedef struct { float scale; int x,y,w,h; } OverlayLayout;
typedef struct { float r,g,b,a; } Color;
typedef struct { int open,page,row,scroll,dirty,quit,capture; } HostOverlayState;
/* The panel always shows this many rows, so its height, tab bar and footer stay put when the page changes. */
enum { VISIBLE_ROWS=8 };
static const Color kPanel={0.075f,0.082f,0.102f,0.96f}, kText={0.93f,0.95f,0.98f,1},
    kMuted={0.60f,0.65f,0.73f,1}, kAccent={0.27f,0.62f,1,1};
#include "ui/paint.h"
#include "ui/gpu.h"

static char discPaths[2][4096], configPath[4096], statusText[1024];
static char logPath[4096];
static int logToFile, stderrIsTerminal;
static char previousCrashReport[4096];
#ifndef BIO2_VERSION
#define BIO2_VERSION "unknown"
#endif
/* The disc this executable plays: 1 Leon (SLUS-00748), 2 Claire (SLUS-00756). */
#ifdef DISC2
enum { GAME_DISC=2 };
#else
enum { GAME_DISC=1 };
#endif
static const char* const discNames[2]={"Leon (Disc 1)","Claire (Disc 2)"};

/* Copies a path, always NUL-terminates, and reports truncation instead of silently cutting. */
static void copyPath(char* dst,size_t cap,const char* src) {
    int length=snprintf(dst,cap,"%s",src);
    if(length<0||(size_t)length>=cap) fprintf(stderr,"[paths] truncated: %s\n",src);
}
static int requiredDisc, selectedDisc;
static const char* const pages[]={"Graphics","Controls","Audio","Discs"};
static const char* const buttons[]={"L2","R2","L1","R1","Triangle","Circle","Cross","Square",
    "Select","L3","R3","Start","Up","Right","Down","Left"};
static const char* configDir;
static PsyzOverlayEventFilter_SDL3 previousFilter;
static SDL_Window* uiWindow;

static int rowCount(void) {
    return s_overlayState.page==0?8:s_overlayState.page==2?1:s_overlayState.page==1?16:2;
}

static int maxScroll(void) { int n=rowCount()-VISIBLE_ROWS; return n>0?n:0; }

/* Scroll by the least amount that keeps the selected row in view (keyboard and pad); the mouse wheel sets it directly. */
static void ensureRowVisible(void) {
    if(s_overlayState.scroll>maxScroll())s_overlayState.scroll=maxScroll();
    if(s_overlayState.scroll<0)s_overlayState.scroll=0;
    if(s_overlayState.row<s_overlayState.scroll)s_overlayState.scroll=s_overlayState.row;
    else if(s_overlayState.row>=s_overlayState.scroll+VISIBLE_ROWS)
        s_overlayState.scroll=s_overlayState.row-VISIBLE_ROWS+1;
}

static void setPage(int page) { s_overlayState.page=page;s_overlayState.row=0;s_overlayState.scroll=0; }

static void applyWidescreen(int enabled) {
    if(enabled) {
        Psyz_VideoSetAspectMode(PSYZ_ASPECT_DISPLAY);
        /* Native VRAM stays independent from the wide display plane at 2x+. */
        if(Psyz_VideoGetInternalResolution()<2)Psyz_VideoSetInternalResolution(2);
    }
    pcWidescreenSet(enabled);
}

static void saveOptions(unsigned scale) {
    char temp[4120];
    snprintf(temp,sizeof temp,"%s.tmp",configPath);
    FILE* f=fopen(temp,"w");
    if(!f) { snprintf(statusText,sizeof statusText,"Could not save preferences."); return; }
    fprintf(f,"disc1=%s\ndisc2=%s\nscale=%u\naspect=%d\nwidescreen=%d\ndither=%d\ngeometry=%d\naa=%d\nfilter=%d\nlight=%d\nvolume=%u\n",
        discPaths[0],discPaths[1],scale,Psyz_VideoGetAspectMode(),
        pcWidescreenGet(),
        Psyz_VideoGetDitheringMode(),Psyz_VideoGetGeometryCorrection(),Psyz_VideoGetAntialiasing(),
        Psyz_VideoGetModelFiltering(),Psyz_VideoGetDynamicLighting(),Psyz_AudioGetOutputVolume());
    for(unsigned i=0;i<16;i++) fprintf(f,"key%u=%d\n",i,Psyz_GetKeyboardBinding_SDL3(i));
    int failed=ferror(f); if(fclose(f)) failed=1;
    /* rename() cannot replace an existing file on Windows; SDL_RenamePath can. */
    if(failed || !SDL_RenamePath(temp,configPath)) { remove(temp); snprintf(statusText,sizeof statusText,"Could not save preferences."); }
}

static unsigned loadOptions(void) {
    unsigned scale=Psyz_VideoGetInternalResolution();
    configDir=getenv("BIO2_CONFIG_DIR");
    if(!configDir) configDir=SDL_GetPrefPath("resident-evil","resident-evil-2");
    if(!configDir) configDir=".";
    SDL_CreateDirectory(configDir);
    snprintf(configPath,sizeof configPath,"%s/settings.ini",configDir);
    FILE* f=fopen(configPath,"r"); if(!f)return scale;
    int widescreen=0;
    char line[8192];
    while(fgets(line,sizeof line,f)) {
        line[strcspn(line,"\r\n")]=0;
        char* eq=strchr(line,'='); if(!eq)continue; *eq++=0;
        if(!strcmp(line,"disc1")||!strcmp(line,"disc2")) {
            copyPath(discPaths[line[4]-'1'],sizeof discPaths[0],eq);
            continue;
        }
        char* end; long n=strtol(eq,&end,10); if(end==eq || *end)continue;
        if(!strcmp(line,"scale") && n>=1 && n<=8) {
            if(Psyz_VideoSetInternalResolution((unsigned)n)==0)scale=(unsigned)n;
        }
        else if(!strcmp(line,"aspect") && n>=0 && n<=1) Psyz_VideoSetAspectMode(n);
        else if(!strcmp(line,"widescreen") && n>=0 && n<=1) widescreen=(int)n;
        else if(!strcmp(line,"dither") && n>=0 && n<=1) Psyz_VideoSetDitheringMode(n);
        else if(!strcmp(line,"geometry") && n>=0 && n<=1) Psyz_VideoSetGeometryCorrection(n);
        else if(!strcmp(line,"aa") && n>=0 && n<=1) Psyz_VideoSetAntialiasing(n);
        else if(!strcmp(line,"filter") && n>=0 && n<=1) Psyz_VideoSetModelFiltering(n);
        else if(!strcmp(line,"light") && n>=0 && n<=1) Psyz_VideoSetDynamicLighting(n);
        else if(!strcmp(line,"volume") && n>=0 && n<=100) Psyz_AudioSetOutputVolume(n);
        else if(!strncmp(line,"key",3)) {
            char* last; long index=strtol(line+3,&last,10);
            if(!*last && index>=0 && index<16 && n>=0 && n<SDL_SCANCODE_COUNT)
                Psyz_SetKeyboardBinding_SDL3(index,(SDL_Scancode)n);
        }
        else fprintf(stderr,"[settings] ignored unknown key: %s\n",line);
    }
    fclose(f);
    applyWidescreen(widescreen);
    return widescreen && scale<2?2:scale;
}


/* A game started from Finder or a desktop launcher has its standard error on /dev/null or the system journal,
 * so nothing it reports can be found. Then (or when BIO2_LOG names a file) standard output and error go to
 * resident-evil-2.log in the preferences folder, rewritten on each start. A terminal, pipe or file the user
 * chose is left alone. */
static void openLog(int argc,char** argv) {
    const char* forced=getenv("BIO2_LOG");
    stderrIsTerminal=isatty(fileno(stderr));
    int detached=0;
#ifndef _WIN32
    struct stat st;
    detached=fstat(STDERR_FILENO,&st)!=0 || (!stderrIsTerminal && (S_ISCHR(st.st_mode) || S_ISSOCK(st.st_mode)));
#endif
    if(forced && *forced) snprintf(logPath,sizeof logPath,"%s",forced);
    else if(detached && !getenv("PSYZ_HEADLESS")) {
        size_t n=strlen(configDir);
        snprintf(logPath,sizeof logPath,"%s%sresident-evil-2.log",configDir,n && (configDir[n-1]=='/'||configDir[n-1]=='\\')?"":"/");
    }
    else return;
    fflush(stdout);fflush(stderr);
#ifndef _WIN32
    /* Open the log before touching descriptor 2: a failed freopen() closes it, and the next open() (a save being
     * written) would then receive it and with it everything written to stderr, crash reports included. */
    FILE* log=fopen(logPath,"w"); /* the SDK headers declare their own open() */
    if(!log) { logPath[0]=0;return; }
    int moved=dup2(fileno(log),STDERR_FILENO)>=0;
    fclose(log);
    if(!moved) { logPath[0]=0;return; }
#else
    if(!freopen(logPath,"w",stderr)) { /* stderr is gone; keep going without a log */
        logPath[0]=0;return;
    }
#endif
    setvbuf(stderr,NULL,_IONBF,0);
#ifndef _WIN32
    dup2(STDERR_FILENO,STDOUT_FILENO);
    setvbuf(stdout,NULL,_IOLBF,0); /* lines reach the file before a crash can lose them */
#endif
    logToFile=1;stderrIsTerminal=0;
    time_t now=time(NULL);char when[64];
    strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",localtime(&now));
    fprintf(stderr,"Resident Evil 2 PC port %s, started %s\nPreferences: %s\nCommand line:",BIO2_VERSION,when,configDir);
    for(int i=0;i<argc;i++)fprintf(stderr," %s",argv[i]);
    fputc('\n',stderr);
}

/* Crash reports (pc/src/crash_report.c) go next to the log as resident-evil-2-crash-<start time>.log. The newest
 * ten are kept; the next start names the one a crashed run left, once. */
const char* pcHostConfigDir(void) { return configDir; }

static int compareNames(const void* a,const void* b) { return strcmp(*(char* const*)a,*(char* const*)b); }
static void pruneCrashReports(const char* pattern,int keep) {
    int count=0;
    char** names=SDL_GlobDirectory(configDir,pattern,0,&count);
    if(!names)return;
    qsort(names,(size_t)count,sizeof *names,compareNames); /* the stamp sorts by time */
    for(int i=0;i<count-keep;i++) {
        char path[4096];
        if(snprintf(path,sizeof path,"%s/%s",configDir,names[i])<(int)sizeof path)remove(path);
    }
    SDL_free(names);
}
static void startCrashReporter(void) {
    time_t now=time(NULL);char stamp[32];
    strftime(stamp,sizeof stamp,"%Y%m%d-%H%M%S",localtime(&now));
    if(pcCrashTakePreviousReport(configDir,previousCrashReport,sizeof previousCrashReport))
        fprintf(stderr,"[crash] the previous run crashed; its crash report is %s\n",previousCrashReport);
    pruneCrashReports("resident-evil-2-crash-*.log",10);
    pruneCrashReports("resident-evil-2-crash-*.dmp",10);
    pcCrashSetOutput(configDir,logToFile?logPath:NULL,stamp);
    pcCrashTestTrigger();
}

void pcHostReportError(const char* format,...) {
    char message[2048];
    va_list args;va_start(args,format);vsnprintf(message,sizeof message,format,args);va_end(args);
    fprintf(stderr,"error: %s\n",message);fflush(stderr);
    /* Someone at a terminal reads it there; a game started from a launcher shows it in a window. */
    if(stderrIsTerminal || getenv("PSYZ_HEADLESS"))return;
    char text[12288];
    if(logToFile)snprintf(text,sizeof text,"%s\n\nThe log is in:\n%s",message,logPath);
    else snprintf(text,sizeof text,"%s",message);
    if(*previousCrashReport) {
        size_t used=strlen(text);
        snprintf(text+used,sizeof text-used,"\n\nThe previous run crashed. Its crash report is:\n%s",previousCrashReport);
    }
    if(!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Resident Evil 2",text,uiWindow))
        fprintf(stderr,"(could not show the error window: %s)\n",SDL_GetError());
}

/* Raw BINs are presented to the SDK through a generated CUE in preferences.
 * The user's image is opened read-only and is never modified. */
/* Same absolute-path rule for BIN and CUE: '/', '\\' or a drive letter. */
static int discPathIsAbsolute(const char* path) {
    return path[0]=='/' || path[0]=='\\' || (path[0] && path[1]==':');
}
static int preparePath(const char* path,char out[4096]) {
    if(strlen(path)>=4096 || strpbrk(path,"\r\n\"")) {
        snprintf(statusText,sizeof statusText,"Cannot use %s: the path is too long or contains a quote or line break. Rename or move the file.",path);
        return 0;
    }
    const char* ext=strrchr(path,'.');
    if(ext && !SDL_strcasecmp(ext,".bin")) {
        int isAbsolute=discPathIsAbsolute(path);
        char* directory=isAbsolute?NULL:SDL_GetCurrentDirectory();
        char bin[4096];
        int length=isAbsolute?snprintf(bin,sizeof bin,"%s",path):
            snprintf(bin,sizeof bin,"%s%s",directory?directory:"",path);
        SDL_free(directory);
        if(length<0 || length>=(int)sizeof bin) {
            snprintf(statusText,sizeof statusText,"Cannot use %s: the full path is too long.",path);
            return 0;
        }
        /* Slot determined after validation; one temporary CUE per candidate. */
        snprintf(out,4096,"%s/selected-image.cue",configDir);
        FILE* f=fopen(out,"w");
        if(!f) {snprintf(statusText,sizeof statusText,"Cannot write %s: %s.",out,strerror(errno));return 0;}
        fprintf(f,"FILE \"%s\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n",bin);
        int failed=ferror(f); if(fclose(f))failed=1;
        if(failed)snprintf(statusText,sizeof statusText,"Cannot write %s: %s.",out,strerror(errno));
        return !failed;
    }
    if(discPathIsAbsolute(path))copyPath(out,4096,path);
    else {
        char* directory=SDL_GetCurrentDirectory();
        int length=snprintf(out,4096,"%s%s",directory?directory:"",path);
        SDL_free(directory);
        if(length<0||length>=4096) {snprintf(statusText,sizeof statusText,"Cannot use %s: the full path is too long.",path);return 0;}
    }
    return 1;
}

static int acceptPath(const char* path,int expected) {
    char cue[4096]; if(!preparePath(path,cue))return 0;
    char serial[16];
    int number=pc_disc_identify(cue,serial,sizeof serial);
    if(!number || (expected && number!=expected)) {
        FILE* probe=fopen(path,"rb");
        if(!probe)snprintf(statusText,sizeof statusText,"Cannot open %s: %s.",path,strerror(errno));
        else {
            fclose(probe);
            if(number)snprintf(statusText,sizeof statusText,"This is %s, but %s is needed here.",discNames[number-1],discNames[expected-1]);
            else if(*serial)snprintf(statusText,sizeof statusText,"Not a supported image: %s is not the USA Dual Shock release (SLUS-00748/SLUS-00756).",serial);
            else snprintf(statusText,sizeof statusText,"Not a supported image: no Resident Evil 2 data track found.");
        }
        return 0;
    }
    const char* ext=strrchr(path,'.');
    if(ext && !SDL_strcasecmp(ext,".bin")) {
        char stable[4096]; snprintf(stable,sizeof stable,"%s/disc%d.cue",configDir,number);
        if(!SDL_RenamePath(cue,stable)) {
            snprintf(statusText,sizeof statusText,"Cannot save %s: %s.",stable,SDL_GetError());
            fprintf(stderr,"[disc] %s\n",statusText);
            return 0;
        }
        copyPath(cue,sizeof cue,stable);
    }
    fprintf(stderr,"[disc] %s: %s\n",discNames[number-1],path);
    copyPath(discPaths[number-1],sizeof discPaths[0],cue);
    snprintf(statusText,sizeof statusText,"%s configured.",discNames[number-1]);
    return number;
}

typedef struct { SDL_AtomicInt done; char* paths[2]; int failed,cancelled; char error[512]; } DiscDialog;
enum { DIALOG_CHOSEN, DIALOG_CANCELLED, DIALOG_FAILED };
static int lastDialogOutcome;
static void SDLCALL discChosen(void* user,const char* const* files,int filter) {
    DiscDialog* d=user; (void)filter;
    if(!files) {
        d->failed=1;
        snprintf(d->error,sizeof d->error,"Could not open the file chooser: %s",SDL_GetError());
    }
    else if(!files[0])d->cancelled=1;
    else for(int i=0;files[i];i++) {
        if(i>=2) {
            d->failed=1;
            snprintf(d->error,sizeof d->error,"Select at most two images (Leon's and Claire's disc).");
            break;
        }
        d->paths[i]=SDL_strdup(files[i]);
        if(!d->paths[i]) {d->failed=1;snprintf(d->error,sizeof d->error,"Out of memory.");}
    }
    SDL_SetAtomicInt(&d->done,1);
}
static int chooseDiscs(SDL_Window* window,int expected) {
    const SDL_DialogFileFilter filters[]={{"Resident Evil 2 Dual Shock (USA) disc images","cue;bin"}};
    DiscDialog d={0};
    Psyz_PauseHostClock_SDL3(true);
    SDL_ShowOpenFileDialog(discChosen,&d,window,filters,1,NULL,expected==0);
    while(!SDL_GetAtomicInt(&d.done)) { SDL_PumpEvents(); SDL_Delay(10); }
    int count=0;
    lastDialogOutcome=d.failed?DIALOG_FAILED:d.cancelled?DIALOG_CANCELLED:DIALOG_CHOSEN;
    if(d.failed) {snprintf(statusText,sizeof statusText,"%s",d.error);fprintf(stderr,"[disc] %s\n",d.error);}
    else for(int i=0;i<2;i++) if(d.paths[i]) {
        if(acceptPath(d.paths[i],expected))count++;
        else fprintf(stderr,"[disc] rejected %s: %s\n",d.paths[i],statusText);
    }
    for(int i=0;i<2;i++)SDL_free(d.paths[i]);
    Psyz_PauseHostClock_SDL3(false);
    s_overlayState.dirty=1;
    return count;
}

static void rowText(int row,char label[128],char value[256]) {
    value[0]=0;
    if(s_overlayState.page==0) {
        const char* labels[]={"Picture detail","Aspect ratio","Dithering","Geometry correction","Fullscreen","Antialiasing","Model filtering","Smooth lighting"};
        snprintf(label,128,"%s",labels[row]);
        switch(row) {
        case 0: snprintf(value,256,"%ux",Psyz_VideoGetInternalResolution()); break;
        case 1: snprintf(value,256,"%s",pcWidescreenGet()?"Widescreen (16:9)":Psyz_VideoGetAspectMode()?"Square pixels":"Classic 4:3"); break;
        case 2: snprintf(value,256,"%s",Psyz_VideoGetDitheringMode()?"Off":"Original"); break;
        case 3: snprintf(value,256,"%s",Psyz_VideoGetGeometryCorrection()?"On":"Off"); break;
        case 4: snprintf(value,256,"%s",(s_overlayGpuWindow && SDL_GetWindowFlags(s_overlayGpuWindow)&SDL_WINDOW_FULLSCREEN)?"On":"Off"); break;
        case 5: snprintf(value,256,"%s",Psyz_VideoGetAntialiasing()?"On":"Off"); break;
        case 6: snprintf(value,256,"%s",Psyz_VideoGetModelFiltering()?"On":"Off"); break;
        case 7: snprintf(value,256,"%s",Psyz_VideoGetDynamicLighting()?"On":"Off"); break;
        default: break;
        }
    } else if(s_overlayState.page==2) {
        snprintf(label,128,"Master volume");snprintf(value,256,"%u%%",Psyz_AudioGetOutputVolume());
    } else if(s_overlayState.page==1) {
        snprintf(label,128,"%s",buttons[row]);
        snprintf(value,256,"%s",s_overlayState.capture && row==s_overlayState.row?"Press a key...":
            SDL_GetScancodeName(Psyz_GetKeyboardBinding_SDL3(row)));
    } else {
        snprintf(label,128,"%s",discNames[row]);
        const char* p=strrchr(discPaths[row],'/'); p=p?p+1:discPaths[row];
        snprintf(value,256,"%.40s",*p?p:"Choose image...");
    }
}

static void paintPanel(OverlaySurface* surface,OverlayLayout* layout) {
    memset(surface->pixels,0,(size_t)surface->w*surface->h*4);
    float s=layout->scale;
    FillRoundRect(surface,0,0,680*s,(surface->h-1),16*s,kPanel);
    DrawText(surface,32*s,42*s,24*s,"RESIDENT EVIL 2",kText,ALIGN_LEFT);
    DrawText(surface,648*s,42*s,14*s,BIO2_VERSION " alpha",kMuted,ALIGN_RIGHT);
    for(int i=0;i<4;i++)DrawText(surface,(32+i*161)*s,87*s,17*s,pages[i],
        s_overlayState.page==i?kAccent:kMuted,ALIGN_LEFT);
    ensureRowVisible();
    int first=s_overlayState.scroll;
    int rows=VISIBLE_ROWS;
    int shown=rowCount()<VISIBLE_ROWS?rowCount():VISIBLE_ROWS;
    for(int i=0;i<shown;i++) {
        int row=first+i; char label[128],value[256];rowText(row,label,value);
        float y=(128+i*46)*s;
        if(row==s_overlayState.row)FillRoundRect(surface,20*s,y-27*s,640*s,40*s,7*s,
            (Color){0.27f,0.62f,1,0.16f});
        DrawText(surface,32*s,y,17*s,label,kText,ALIGN_LEFT);
        DrawText(surface,648*s,y,16*s,value,row==s_overlayState.row?kAccent:kMuted,ALIGN_RIGHT);
    }
    if(maxScroll()>0) {   /* scrollbar of a page with more rows than fit */
        float trackTop=(101+4)*s,trackH=(VISIBLE_ROWS*46-8)*s,thumbH=trackH*VISIBLE_ROWS/rowCount();
        float thumbTop=trackTop+(trackH-thumbH)*s_overlayState.scroll/maxScroll();
        FillRoundRect(surface,668*s,trackTop,4*s,trackH,2*s,(Color){0.93f,0.95f,0.98f,0.10f});
        FillRoundRect(surface,668*s,thumbTop,4*s,thumbH,2*s,(Color){0.27f,0.62f,1,0.65f});
    }
    float y=(128+rows*46+16)*s;
    DrawText(surface,32*s,y,14*s,statusText,kMuted,ALIGN_LEFT);
    DrawText(surface,32*s,y+27*s,13*s,"Tab / shoulders: page   Arrows: select / change   Enter: choose",kMuted,ALIGN_LEFT);
    DrawText(surface,32*s,y+48*s,13*s,requiredDisc?"Select the requested disc; Esc cancels.":"Esc / controller Start: resume   Controls: Enter to bind a key",kMuted,ALIGN_LEFT);
    surface->pixels[((size_t)surface->h*surface->w-1)*4+3]=255;
}

static int refreshPanel(SDL_Window* window) {
    int w,h; SDL_GetWindowSizeInPixels(window,&w,&h);if(w<=0||h<=0||!OverlayFontReady())return 0;
    OverlayLayout layout;OverlayFitLayout(680,OverlayDesignHeight(VISIBLE_ROWS),w,h,&layout);
    s_overlayWindowW=w;s_overlayWindowH=h;s_overlayLayout=layout;
    if(!OverlaySurfaceResize(&s_overlaySurface,layout.w,layout.h))return 0;
    paintPanel(&s_overlaySurface,&layout);
    const char* dumpMenuPath=getenv("BIO2_DUMP_MENU");
    if(dumpMenuPath) {   /* development: the painted panel as a PPM (RGB over black), for a capture-free review */
        FILE* f=fopen(dumpMenuPath,"wb");
        if(f) {
            fprintf(f,"P6\n%d %d\n255\n",s_overlaySurface.w,s_overlaySurface.h);
            for(size_t i=0;i<(size_t)s_overlaySurface.w*s_overlaySurface.h;i++) {
                const unsigned char* px=&s_overlaySurface.pixels[i*4];
                for(int c=0;c<3;c++)fputc(px[c]*px[3]/255,f);
            }
            fclose(f);
        }
    }
    return 1;
}

static void changeRow(int direction,int activate) {
    int r=s_overlayState.row;
    if(s_overlayState.page==0) {
        if(r==0) { int n=(int)Psyz_VideoGetInternalResolution()+direction;
            if(n>=(pcWidescreenGet()?2:1)&&n<=8)Psyz_VideoSetInternalResolution(n); }
        if(r==1) {
            int choice=pcWidescreenGet()?2:Psyz_VideoGetAspectMode()?1:0;
            int choices=3;
            choice=(choice+(direction<0?choices-1:1))%choices;
            applyWidescreen(choice==2);
            Psyz_VideoSetAspectMode(choice==1?PSYZ_ASPECT_SQUARE:PSYZ_ASPECT_DISPLAY);
        }
        if(r==2)Psyz_VideoSetDitheringMode(!Psyz_VideoGetDitheringMode());
        if(r==3)Psyz_VideoSetGeometryCorrection(!Psyz_VideoGetGeometryCorrection());
        if(r==4 && s_overlayGpuWindow)SDL_SetWindowFullscreen(s_overlayGpuWindow,
            !(SDL_GetWindowFlags(s_overlayGpuWindow)&SDL_WINDOW_FULLSCREEN));
        if(r==5)Psyz_VideoSetAntialiasing(!Psyz_VideoGetAntialiasing());
        if(r==6)Psyz_VideoSetModelFiltering(!Psyz_VideoGetModelFiltering());
        if(r==7)Psyz_VideoSetDynamicLighting(!Psyz_VideoGetDynamicLighting());
    } else if(s_overlayState.page==2) {
        int n=(int)Psyz_AudioGetOutputVolume()+direction*5;
        Psyz_AudioSetOutputVolume(n<0?0:n>100?100:n);
    } else if(s_overlayState.page==1 && activate)s_overlayState.capture=1;
    else if(s_overlayState.page==3 && activate) {
        if(chooseDiscs(s_overlayGpuWindow,r+1) && requiredDisc==r+1) {
            selectedDisc=requiredDisc;s_overlayState.open=0;
        }
    }
    s_overlayState.dirty=1;
}

static void processEvent(const SDL_Event* e) {
    if(e->type==SDL_EVENT_QUIT) { s_overlayState.open=0;s_overlayState.quit=1;return; }
    int key=0;
    if(e->type==SDL_EVENT_MOUSE_BUTTON_DOWN && e->button.button==SDL_BUTTON_LEFT && uiWindow) {
        int w,h;SDL_GetWindowSize(uiWindow,&w,&h);
        float x=(e->button.x*s_overlayWindowW/w-s_overlayLayout.x)/s_overlayLayout.scale;
        float y=(e->button.y*s_overlayWindowH/h-s_overlayLayout.y)/s_overlayLayout.scale;
        if(y>=60 && y<=100 && x>=20 && x<664) {
            setPage((int)((x-20)/161));
        } else if(y>=101 && x>=20 && x<=660) {
            int first=s_overlayState.scroll;
            int row=first+(int)((y-101)/46);
            if(row<rowCount() && row<first+VISIBLE_ROWS) {
                s_overlayState.row=row;changeRow(x<500?-1:1,1);
            }
        }
        s_overlayState.dirty=1;return;
    }
    if(e->type==SDL_EVENT_MOUSE_WHEEL) {
        int n=s_overlayState.scroll-(int)(e->wheel.y>0?1:e->wheel.y<0?-1:0);
        s_overlayState.scroll=n<0?0:n>maxScroll()?maxScroll():n;
        s_overlayState.dirty=1;return;
    }
    if(e->type==SDL_EVENT_KEY_DOWN) {
        if(e->key.repeat)return;
        if(s_overlayState.capture) {
            if(e->key.scancode!=SDL_SCANCODE_ESCAPE)
                Psyz_SetKeyboardBinding_SDL3(s_overlayState.row,e->key.scancode);
            s_overlayState.capture=0;s_overlayState.dirty=1;return;
        }
        key=e->key.scancode;
    } else if(e->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        switch(e->gbutton.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP:key=SDL_SCANCODE_UP;break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:key=SDL_SCANCODE_DOWN;break;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:key=SDL_SCANCODE_LEFT;break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:key=SDL_SCANCODE_RIGHT;break;
        case SDL_GAMEPAD_BUTTON_SOUTH:key=SDL_SCANCODE_RETURN;break;
        case SDL_GAMEPAD_BUTTON_EAST:case SDL_GAMEPAD_BUTTON_START:key=SDL_SCANCODE_ESCAPE;break;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:key=SDL_SCANCODE_TAB;break;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
            setPage((s_overlayState.page+3)%4);break;
        default:break;
        }
    }
    if(key==SDL_SCANCODE_ESCAPE)s_overlayState.open=0;
    if(key==SDL_SCANCODE_TAB)setPage((s_overlayState.page+1)%4);
    if(key==SDL_SCANCODE_UP)s_overlayState.row=(s_overlayState.row+rowCount()-1)%rowCount();
    if(key==SDL_SCANCODE_DOWN)s_overlayState.row=(s_overlayState.row+1)%rowCount();
    ensureRowVisible();
    if(key==SDL_SCANCODE_LEFT)changeRow(-1,0);
    if(key==SDL_SCANCODE_RIGHT)changeRow(1,0);
    if(key==SDL_SCANCODE_RETURN)changeRow(1,1);
    s_overlayState.dirty=1;
}

static void settings(void) {
    int wasPaused=Psyz_AudioIsPaused();
#ifdef BIO2_RENDERER_OPENGL
    /* The fallback panel owns a separate SDL renderer/context. Restore the
     * game's context before resuming its GL command stream. */
    SDL_GLContext gameContext=SDL_GL_GetCurrentContext();
    SDL_Window* gameWindow=SDL_GL_GetCurrentWindow();
    s_overlayGpuWindow=Psyz_GetWindow_SDL3();
#endif
    Psyz_PauseHostClock_SDL3(true);Psyz_AudioPause();
    s_overlayState.open=1;s_overlayState.quit=0;
    if(getenv("BIO2_MENU_PAGE")) setPage(atoi(getenv("BIO2_MENU_PAGE"))&3);   /* development: open on this page */
    SDL_Window* fallback=NULL;SDL_Renderer* renderer=NULL;SDL_Texture* texture=NULL;
    if(!s_overlayGpuDevice) {
        fallback=SDL_CreateWindow("Resident Evil 2 - Settings",900,720,SDL_WINDOW_HIGH_PIXEL_DENSITY|SDL_WINDOW_RESIZABLE);
        if(fallback)renderer=SDL_CreateRenderer(fallback,NULL);
        if(!renderer) { s_overlayState.open=0; goto done; }
    }
    while(s_overlayState.open) {
        SDL_Window* window=fallback?fallback:s_overlayGpuWindow;
        uiWindow=window;
        if(!window || !refreshPanel(window)) { s_overlayState.open=0; break; }
        if(fallback) {
            SDL_DestroyTexture(texture);
            texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,s_overlaySurface.w,s_overlaySurface.h);
            if(!texture)break;
            SDL_UpdateTexture(texture,NULL,s_overlaySurface.pixels,s_overlaySurface.w*4);
            SDL_SetRenderDrawColor(renderer,13,17,23,255);SDL_RenderClear(renderer);
            SDL_FRect rect={s_overlayLayout.x,s_overlayLayout.y,s_overlayLayout.w,s_overlayLayout.h};
            SDL_RenderTexture(renderer,texture,NULL,&rect);SDL_RenderPresent(renderer);
            SDL_Event e; if(SDL_WaitEventTimeout(&e,16))processEvent(&e);
        } else {
            if(!Host_EnsureOverlayPipeline(s_overlayGpuDevice,SDL_GetGPUSwapchainTextureFormat(s_overlayGpuDevice,window)) ||
               !Host_UploadOverlaySurfaceAndVertices(s_overlayGpuDevice)) {
                s_overlayState.open=0;break;
            }
            Psyz_VideoVSync(0);
        }
    }
    saveOptions(Psyz_VideoGetInternalResolution());
done:
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(fallback);
#ifdef BIO2_RENDERER_OPENGL
    if(gameContext && gameWindow)SDL_GL_MakeCurrent(gameWindow,gameContext);
#endif
    uiWindow=NULL;s_overlayState.open=0;SDL_ResetKeyboard();Psyz_PauseHostClock_SDL3(false);
    if(!wasPaused)Psyz_AudioUnpause();
    if(s_overlayState.quit) { SDL_Event e={.type=SDL_EVENT_QUIT};SDL_PushEvent(&e); }
}

static bool settingsEvent(const SDL_Event* e) {
    if(s_overlayState.open) {processEvent(e);return true;}
    int open=e->type==SDL_EVENT_KEY_DOWN && e->key.scancode==SDL_SCANCODE_ESCAPE && !e->key.repeat;
    if(e->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
       (e->gbutton.button==SDL_GAMEPAD_BUTTON_LEFT_STICK||e->gbutton.button==SDL_GAMEPAD_BUTTON_RIGHT_STICK)) {
        SDL_Gamepad* pad=SDL_GetGamepadFromID(e->gbutton.which);
        open=pad && SDL_GetGamepadButton(pad,SDL_GAMEPAD_BUTTON_LEFT_STICK) && SDL_GetGamepadButton(pad,SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    }
    if(open) { settings();return true; }
    return previousFilter?previousFilter(e):false;
}

/* Disc image of this executable's scenario (GAME_DISC): command line, BIO2_DISC, the saved
 * preferences or the file chooser. A saved image that has moved or a wrong choice asks again
 * rather than quitting without a word. */
int pcHostStartup(int argc,char** argv,const char** disc) {
    /* Startup can persist settings before the renderer applies its pending
     * resolution. Preserve the loaded choice instead of the temporary 1x
     * framebuffer; menu saves still use the live renderer's applied value. */
    unsigned startupScale=loadOptions();
    openLog(argc,argv);
    startCrashReporter();
    int menuOnly=0,validateOnly=0,widescreenSeen=0;
    /* Launchers may export an empty variable for a disc the player skipped. */
    const char* explicitDisc=getenv("BIO2_DISC");
    if(explicitDisc && !*explicitDisc)explicitDisc=NULL;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--host-menu"))menuOnly=1;
        else if(!strcmp(argv[i],"--validate-discs"))validateOnly=1;
        else if(!strcmp(argv[i],"--disc") && i+1<argc)explicitDisc=argv[++i];
        else if(!strcmp(argv[i],"--widescreen")) {
            if(widescreenSeen || i+1>=argc || (strcmp(argv[i+1],"0") && strcmp(argv[i+1],"1"))) {
                fprintf(stderr,"Missing, invalid or duplicate --widescreen (use 0 or 1).\n");return -1;
            }
            widescreenSeen=1;
            applyWidescreen(argv[++i][0]=='1');
            if(pcWidescreenGet() && startupScale<2)startupScale=2;
        }
        else if(argv[i][0]!='-' && !explicitDisc)explicitDisc=argv[i];
        else {
            fprintf(stderr,"usage: %s [disc.cue|disc.bin] [--host-menu] [--widescreen 0|1] [--validate-discs]\n",argv[0]);
            return -1;
        }
    }
    if(explicitDisc && acceptPath(explicitDisc,GAME_DISC)!=GAME_DISC) {
        pcHostReportError("%s: %s",discNames[GAME_DISC-1],statusText);return -1;
    }
    if(validateOnly) {
        int found=0;
        for(int i=0;i<2;i++) {
            if(!*discPaths[i])continue;
            int number=pc_disc_identify(discPaths[i],NULL,0);
            if(number!=i+1) {pcHostReportError("%s validation failed: %s",discNames[i],discPaths[i]);return -1;}
            fprintf(stderr,"%s validated: %s\n",discNames[i],discPaths[i]);found++;
        }
        if(!found) {pcHostReportError("No disc image is configured.");return -1;}
        saveOptions(startupScale);return 0;
    }
#ifndef BIO2_RENDERER_OPENGL
    s_prevOverlayInit=Psyz_OverlayInit_SDL3GPU(Host_OverlayInitGPU);
    s_prevOverlayRender=Psyz_OverlayRender_SDL3GPU(Host_OverlayRenderGPU);
#endif
    s_prevOverlayDestroy=Psyz_OverlayDestroyCB(Host_OverlayDestroyGPU);
    previousFilter=Psyz_SetOverlayEventFilter_SDL3(settingsEvent);
    if(menuOnly) {
        if(!SDL_InitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)) {
            pcHostReportError("Cannot start the video system: %s",SDL_GetError());return -1;
        }
        Psyz_SetTitle("Resident Evil 2 - Settings");
        ResetGraph(0);
        DISPENV display;
        SetDefDispEnv(&display,0,0,320,240);
        PutDispEnv(&display);
        SetDispMask(1);
        Psyz_VideoVSync(0);
        settings();return 0;
    }
    const char* need=discNames[GAME_DISC-1];
    char* slot=discPaths[GAME_DISC-1];
    int videoReady=0;
    for(;;) {
        if(*slot) {
            int number=pc_disc_identify(slot,NULL,0);
            if(number==GAME_DISC)break;
            char reason[1024];
            snprintf(reason,sizeof reason,"%s",number?"it is the other scenario's disc":"it is not a Resident Evil 2 Dual Shock (USA) image");
            if(explicitDisc || getenv("PSYZ_HEADLESS")) {
                pcHostReportError("%s (%s) cannot be used: %s",need,slot,reason);return -1;
            }
            pcHostReportError("The %s image chosen before (%s) cannot be used: %s\n\nChoose the image again.",need,slot,reason);
            slot[0]=0;
        }
        if(getenv("PSYZ_HEADLESS")) {pcHostReportError("Provide the %s image with --disc or BIO2_DISC.",need);return -1;}
        if(!videoReady) {
            if(!SDL_InitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)) {
                pcHostReportError("Cannot start the video system: %s",SDL_GetError());return -1;
            }
            videoReady=1;
        }
        statusText[0]=0;
        chooseDiscs(NULL,0);
        if(lastDialogOutcome==DIALOG_CANCELLED) {fprintf(stderr,"No disc image chosen; exiting.\n");return 0;}
        if(lastDialogOutcome==DIALOG_FAILED) {pcHostReportError("%s",statusText);return -1;}
        if(!*slot) {
            int other=GAME_DISC==1?1:0;
            if(*discPaths[other] && strstr(statusText,discNames[other]))
                pcHostReportError("That image is %s. This build plays %s; choose that image.",discNames[other],need);
            else pcHostReportError("%s",*statusText?statusText:"The chosen file cannot be used.");
        }
    }
    saveOptions(startupScale);*disc=slot;return 1;
}
