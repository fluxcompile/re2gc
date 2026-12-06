#ifndef MUSYX_FUNC_H
#define MUSYX_FUNC_H

#include "types.h"

struct SND_HOOKS;

ulong sndFXCheck(ulong id);
ulong sndFXCtrl(ulong vid, uchar ctrl, uchar value);
ulong sndFXCtrl14(ulong vid, uchar ctrl, ushort value);
ulong sndFXKeyOff(ulong vid);
ulong sndFXStartEx(ushort fid, uchar vol, uchar pan, uchar studio);
long sndInit(uchar voices, uchar music, uchar sfx, uchar studios, ulong flags, ulong aramSize);
void sndMasterVolume(uchar volume, ushort time, uchar music, uchar fx);
void sndOutputMode(long mode);
ulong sndPopGroup(void);
ulong sndPushGroup(void *prj, ushort gid, void *samples, void *sdir, void *pool);
void sndQuit(void);
void sndSetHooks(struct SND_HOOKS *hooks);
void sndSetSampleDataUploadCallback(void *(*callback)(ulong, ulong), ulong chunkSize);
long sndStreamARAMUpdate(ulong id, ulong off1, ulong len1, ulong off2, ulong len2);
ulong sndStreamActivate(ulong id);
ulong sndStreamAllocEx(uchar prio, void *buf, ulong samples, ulong frq, uchar vol, uchar pan, uchar span, uchar auxa,
                       uchar auxb, uchar studio, ulong flags, ulong (*cb)(void *, ulong, void *, ulong, ulong),
                       ulong user, void *adpcm);
ulong sndStreamAllocLength(ulong frq, ulong flags);
void sndStreamDeactivate(ulong id);
void sndStreamFree(ulong id);
void sndStreamFrq(ulong id, ulong frq);
void sndStreamMixParameter(ulong id, uchar vol, uchar pan, uchar span, uchar auxa);
void sndStreamMixParameterEx(ulong id, uchar vol, uchar pan, uchar span, uchar auxa, uchar auxb);
void sndVolume(uchar volume, ushort time, uchar group);

#endif
