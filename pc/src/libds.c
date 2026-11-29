/*
 *  PC port: LIBDS on PsyZ's LIBCD.
 *
 *  LIBDS is LIBCD with a command queue: the same CD-ROM commands, results, interrupt codes, sector
 *  layout and BCD positions (Dsl* = Cdl* values). PsyZ emulates the drive under LIBCD over the
 *  player's CUE/BIN image (Psyz_CdSetDiskPath in main.c), including real-time XA audio mixed into
 *  its audio output and the STR streaming ring (StSetRing/StGetNext), so the game's CD.C, movie
 *  and voice code run on it unchanged. The queue is not modelled: a command completes before
 *  DsCommand returns, and its sync callback runs then.
 */
#include <string.h>
#include <psyz.h>
#include <libcd.h>
#include <LIBDS.H>

static DslCB sync_cb;
static int cmd_id;

int DsInit(void) { return CdInit(); }
void DsClose(void) { CdFlush(); }

int DsCommand(u_char com, u_char *param, DslCB cbsync, int count)
{
    u_char result[8] = {0};
    (void)count;
    int ok = CdControlB(com, param, result);
    DslCB cb = cbsync ? cbsync : sync_cb;
    if (cb)
        cb(ok ? DslComplete : DslDiskError, result);
    return ok ? ++cmd_id : 0;
}

int DsPacket(u_char mode, DslLOC *pos, u_char com, DslCB func, int count)
{
    u_char m = mode;
    DsCommand(DslSetmode, &m, NULL, count);
    if (pos)
        DsCommand(DslSetloc, (u_char *)pos, NULL, count);
    return DsCommand(com, (u_char *)pos, func, count);
}

u_char DsControlB(u_char com, u_char *param, u_char *result) { return (u_char)CdControlB(com, param, result); }
u_char DsControlF(u_char com, u_char *param) { return (u_char)CdControlF(com, param); }
int DsControl(u_char com, u_char *param, u_char *result) { return CdControl(com, param, result); }

DslCB DsSyncCallback(DslCB func) { DslCB old = sync_cb; sync_cb = func; CdSyncCallback((CdlCB)func); return old; }
DslRCB DsReadyCallback(DslRCB func) { return (DslRCB)CdReadyCallback((CdlCB)func); }
void (*DsDataCallback(void (*func)(void)))(void) { return (void (*)(void))CdDataCallback(func); }

int DsSync(int id, u_char *result) { (void)id; return CdSync(1, result); }
int DsReady(u_char *result) { return CdReady(1, result); }
int DsGetSector(void *madr, int size) { return CdGetSector(madr, size); }
int DsQueueLen(void) { return 0; }
u_char DsStatus(void) { return (u_char)CdStatus(); }
int DsSystemStatus(void) { return DslReady; }
void DsFlush(void) { CdFlush(); }
int DsMix(DslATV *vol) { return CdMix((CdlATV *)vol); }
DslLOC *DsIntToPos(int i, DslLOC *p) { return (DslLOC *)CdIntToPos(i, (CdlLOC *)p); }
int DsPosToInt(DslLOC *p) { return CdPosToInt((CdlLOC *)p); }
int DsSetDebug(int level) { return CdSetDebug(level); }

DslFILE *DsSearchFile(DslFILE *fp, char *name)
{
    CdlFILE f;
    if (!CdSearchFile(&f, name))
        return NULL;
    memcpy(&fp->pos, &f.pos, sizeof fp->pos);
    fp->size = (unsigned int)f.size;
    memcpy(fp->name, f.name, sizeof fp->name);
    return fp;
}

int DsRead(DslLOC *pos, int sectors, void *buf, int mode)
{
    u_char m = (u_char)mode;
    if (!CdControlB(DslSetloc, (u_char *)pos, NULL))
        return 0;
    CdControlB(DslSetmode, &m, NULL);
    return CdRead(sectors, (u_long *)buf, mode);
}
int DsReadSync(u_char *result) { return CdReadSync(0, result); }
void DsReadBreak(void) { CdControlF(DslPause, NULL); }

int DsRead2(DslLOC *pos, int mode)
{
    if (!CdControlB(DslSetloc, (u_char *)pos, NULL))
        return 0;
    return CdRead2(mode);
}
