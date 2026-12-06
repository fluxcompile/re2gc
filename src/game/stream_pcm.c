#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "movie.h"
#include "msl_func.h"
#include "musyx_func.h"
#include "os_func.h"
#include "os_types.h"
#include "shi_han.h"
#include "sound.h"
#include "system.h"

/* Streamed audio: plays the .dat PCM streams (BGM, door and voice streams) through the MusyX
   sndStream API, reading them from the disc with DVDReadAsyncPrio into ARAM. Also holds the stream
   file tables (name, sizes, length) that snd_sub.c looks up. */

typedef struct STREAM_SLOT {
  long flag;              /* 0x0 */
  STREAM *s;              /* 0x4 */
} STREAM_SLOT;              /* 0x8 */

extern struct {
  char name[10];          /* 0x00 */
  short vol;              /* 0x0A */
  char lr;                /* 0x0C */
  uchar tbl[5];           /* 0x0D */
} Main_bgm_tbl[];

ulong Stream_update_l(void *buf1, ulong len1, void *buf2, ulong len2, ulong user);
ulong Stream_update_r(void *buf1, ulong len1, void *buf2, ulong len2, ulong user);
void Stream_read(STREAM *s, long i);
void Stream_read_cb(long result, DVDFileInfo *fileInfo);
void Stream_loop_read_cb(long result, DVDFileInfo *fileInfo);
long Stream_silence_set(STREAM *s, long i);
long Stream_setup(char *name, STREAM *s);
long Stream_loop_set(STREAM *s, char *name);

STREAM_DAT Stream_door_tbl[1] = {
  {"door.dat", {0xCA4, 0x2E4, 0x12DC, 0x32B680}},
};

STREAM_DAT Stream_arms_tbl[1] = {
  {"arms.dat", {0x1304, 0x438, 0x1C6C, 0x1146C0}},
};

STREAM_DAT Stream_enem_tbl[72] = {
  {"enem00.dat", {0x2B4, 0x15C, 0x3F4, 0x4CE00}},
  {"enem01.dat", {0x2B4, 0x15C, 0x3F4, 0x4CE00}},
  {"enem02.dat", {0x2B4, 0x15C, 0x3F4, 0x4CE00}},
  {"enem03.dat", {0x2B4, 0x15C, 0x3F4, 0x571A0}},
  {"enem04.dat", {0x2B4, 0x15C, 0x3F4, 0x47BC0}},
  {"enem05.dat", {0x2B4, 0x15C, 0x3F4, 0x4BBC0}},
  {"enem06.dat", {0x254, 0x15C, 0x364, 0x39040}},
  {"enem07.dat", {0x164, 0x15C, 0x1FC, 0x1B5A0}},
  {"enem08.dat", {0x224, 0x15C, 0x31C, 0x3B660}},
  {"enem09.dat", {0x224, 0x15C, 0x31C, 0x3B660}},
  {"enem10.dat", {0xD4, 0x15C, 0x124, 0xEE80}},
  {"enem11.dat", {0x224, 0x15C, 0x31C, 0x1CE40}},
  {"enem12.dat", {0x104, 0x15C, 0x16C, 0xEBA0}},
  {"enem13.dat", {0x2B4, 0x15C, 0x3F4, 0x6FBE0}},
  {"enem14.dat", {0x2B4, 0x15C, 0x3F4, 0x6FBE0}},
  {"enem15.dat", {0x2B4, 0x15C, 0x3F4, 0x6FBE0}},
  {"enem16.dat", {0x1C4, 0x15C, 0x28C, 0x23140}},
  {"enem17.dat", {0x134, 0x15C, 0x1B4, 0x2C8A0}},
  {"enem18.dat", {0x194, 0x15C, 0x244, 0x25EE0}},
  {"enem19.dat", {0x1F4, 0x15C, 0x2D4, 0x4E380}},
  {"enem20.dat", {0x1F4, 0x15C, 0x2D4, 0x4E380}},
  {"enem21.dat", {0x2E4, 0x15C, 0x43C, 0x7CCA0}},
  {"enem22.dat", {0x104, 0x15C, 0x16C, 0x27040}},
  {"enem23.dat", {0x2E4, 0x15C, 0x43C, 0x66760}},
  {"enem24.dat", {0x434, 0x15C, 0x634, 0xC6DE0}},
  {"enem25.dat", {0x2E4, 0x15C, 0x43C, 0x66600}},
  {"enem26.dat", {0x224, 0x15C, 0x31C, 0x2CE00}},
  {"enem27.dat", {0x74, 0x15C, 0x94, 0x37A0}},
  {"enem28.dat", {0xD4, 0x15C, 0x124, 0x10640}},
  {"enem29.dat", {0xD4, 0x15C, 0x124, 0x11B00}},
  {"enem30.dat", {0x104, 0x15C, 0x16C, 0x17F60}},
  {"enem31.dat", {0xD4, 0x15C, 0x124, 0x144C0}},
  {"enem32.dat", {0x554, 0x15C, 0x7E4, 0x936A0}},
  {"enem33.dat", {0x554, 0x15C, 0x7E4, 0x99860}},
  {"enem34.dat", {0x554, 0x15C, 0x7E4, 0x99860}},
  {"enem35.dat", {0x554, 0x15C, 0x7E4, 0x8DE80}},
  {"enem36.dat", {0x554, 0x15C, 0x7E4, 0x8CEC0}},
  {"enem37.dat", {0x3A4, 0x15C, 0x55C, 0x62560}},
  {"enem38.dat", {0x3A4, 0x15C, 0x55C, 0x63080}},
  {"enem39.dat", {0x554, 0x15C, 0x7E4, 0x97F60}},
  {"enem40.dat", {0x554, 0x15C, 0x7E4, 0x99860}},
  {"enem41.dat", {0x554, 0x15C, 0x7E4, 0x8CEC0}},
  {"enem42.dat", {0x434, 0x15C, 0x634, 0x7DF00}},
  {"enem43.dat", {0x3A4, 0x15C, 0x55C, 0x64D60}},
  {"enem44.dat", {0x374, 0x15C, 0x514, 0x612C0}},
  {"enem45.dat", {0x554, 0x15C, 0x7E4, 0x90620}},
  {"enem48.dat", {0x554, 0x15C, 0x7E4, 0x94E60}},
  {"enem49.dat", {0x554, 0x15C, 0x7E4, 0x93260}},
  {"enem50.dat", {0x554, 0x15C, 0x7E4, 0x93260}},
  {"enem51.dat", {0x554, 0x15C, 0x7E4, 0x868C0}},
  {"enem52.dat", {0x554, 0x15C, 0x7E4, 0x86C60}},
  {"enem53.dat", {0x3A4, 0x15C, 0x55C, 0x83D00}},
  {"enem54.dat", {0x374, 0x15C, 0x514, 0x80260}},
  {"enem55.dat", {0x554, 0x15C, 0x7E4, 0x87440}},
  {"enem56.dat", {0x554, 0x15C, 0x7E4, 0x83CE0}},
  {"enem59.dat", {0x434, 0x15C, 0x634, 0xA5BC0}},
  {"enem60.dat", {0x1C4, 0x15C, 0x28C, 0x23040}},
  {"enem61.dat", {0x254, 0x15C, 0x364, 0x4A180}},
  {"enem62.dat", {0x1F4, 0x15C, 0x2D4, 0x3EFA0}},
  {"enem63.dat", {0x1C4, 0x15C, 0x28C, 0x3B500}},
  {"enem64.dat", {0x1F4, 0x15C, 0x2D4, 0x36E60}},
  {"enem65.dat", {0x314, 0x15C, 0x484, 0x34DA0}},
  {"enem66.dat", {0x2E4, 0x15C, 0x43C, 0x31300}},
  {"enem67.dat", {0x224, 0x15C, 0x31C, 0x44800}},
  {"enem68.dat", {0x1F4, 0x15C, 0x2D4, 0x40D60}},
  {"enem69.dat", {0x1F4, 0x15C, 0x2D4, 0x29680}},
  {"enem70.dat", {0x3A4, 0x15C, 0x55C, 0x87B40}},
  {"enem71.dat", {0x374, 0x15C, 0x514, 0x840A0}},
  {"enem72.dat", {0x434, 0x15C, 0x634, 0xC7960}},
  {"enem98.dat", {0x3A4, 0x15C, 0x55C, 0x83D00}},
  {"enem99.dat", {0x374, 0x15C, 0x514, 0x80260}},
  {""},
};

STREAM_DAT Stream_room_tbl[235] = {
  {"fs100.dat", {0x1C4, 0xA0, 0x28C, 0x13A40}},
  {"fs101.dat", {0xA4, 0xA0, 0xDC, 0x6680}},
  {"fs102.dat", {0x134, 0xA0, 0x1B4, 0x13FE0}},
  {"fs103.dat", {0x1C4, 0xA0, 0x28C, 0x1A6E0}},
  {"fs104.dat", {0x134, 0xA0, 0x1B4, 0xC0A0}},
  {"fs105.dat", {0x134, 0xA0, 0x1B4, 0xE6C0}},
  {"fs106.dat", {0x134, 0xA0, 0x1B4, 0xDA40}},
  {"fs107.dat", {0x134, 0xA0, 0x1B4, 0xDF80}},
  {"fs108.dat", {0x134, 0xA0, 0x1B4, 0xC660}},
  {"fs109.dat", {0x134, 0xA0, 0x1B4, 0x10200}},
  {"fs10a.dat", {0x134, 0xA0, 0x1B4, 0xC820}},
  {"fs10b.dat", {0x134, 0xA0, 0x1B4, 0x120C0}},
  {"fs10c.dat", {0x164, 0xA0, 0x1FC, 0xF240}},
  {"fs10d.dat", {0x134, 0xA0, 0x1B4, 0xAA80}},
  {"fs10e.dat", {0x134, 0xA0, 0x1B4, 0xE380}},
  {"fs10f.dat", {0xA4, 0xA0, 0xDC, 0x7D00}},
  {"fs110.dat", {0xA4, 0xA0, 0xDC, 0x14DA0}},
  {"fs111.dat", {0xD4, 0xA0, 0x124, 0xBD80}},
  {"fs112.dat", {0xD4, 0xA0, 0x124, 0x7560}},
  {"fs113.dat", {0xA4, 0xA0, 0xDC, 0x4AC0}},
  {"fs114.dat", {0x134, 0xA0, 0x1B4, 0x16640}},
  {"fs115.dat", {0x134, 0xA0, 0x1B4, 0x11540}},
  {"fs116.dat", {0x1C4, 0xA0, 0x28C, 0x13E80}},
  {"fs117.dat", {0xA4, 0xA0, 0xDC, 0x14DA0}},
  {"fs118.dat", {0x1C4, 0xA0, 0x28C, 0x1F0C0}},
  {"fs119.dat", {0xA4, 0xA0, 0xDC, 0x5420}},
  {"fs11a.dat", {0x134, 0xA0, 0x1B4, 0x16640}},
  {"fs11b.dat", {0x134, 0xA0, 0x1B4, 0xFE80}},
  {"fs11c.dat", {0x134, 0xA0, 0x1B4, 0xC660}},
  {"fs200.dat", {0x134, 0xA0, 0x1B4, 0x20BC0}},
  {"fs201.dat", {0xA4, 0xA0, 0xDC, 0x9FC0}},
  {"fs202.dat", {0x134, 0xA0, 0x1B4, 0x117A0}},
  {"fs203.dat", {0x134, 0xA0, 0x1B4, 0x14620}},
  {"fs204.dat", {0x134, 0xA0, 0x1B4, 0x117A0}},
  {"fs205.dat", {0x134, 0xA0, 0x1B4, 0x16F60}},
  {"fs206.dat", {0x1C4, 0xA0, 0x28C, 0x17760}},
  {"fs207.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs208.dat", {0x134, 0xA0, 0x1B4, 0x10940}},
  {"fs209.dat", {0xA4, 0xA0, 0xDC, 0xB360}},
  {"fs20a.dat", {0xA4, 0xA0, 0xDC, 0xB360}},
  {"fs20b.dat", {0x134, 0xA0, 0x1B4, 0xFEA0}},
  {"fs20c.dat", {0x134, 0xA0, 0x1B4, 0x120C0}},
  {"fs20d.dat", {0x1C4, 0xA0, 0x28C, 0x193E0}},
  {"fs20e.dat", {0xA4, 0xA0, 0xDC, 0xD060}},
  {"fs20f.dat", {0x134, 0xA0, 0x1B4, 0x180E0}},
  {"fs210.dat", {0xA4, 0xA0, 0xDC, 0xD060}},
  {"fs211.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs212.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs213.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs214.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs215.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs216.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs219.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs21a.dat", {0x1C4, 0xA0, 0x28C, 0x19380}},
  {"fs21b.dat", {0x134, 0xA0, 0x1B4, 0xE380}},
  {"fs300.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs301.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs302.dat", {0x134, 0xA0, 0x1B4, 0x1B280}},
  {"fs303.dat", {0xD4, 0xA0, 0x124, 0xB800}},
  {"fs304.dat", {0x1C4, 0xA0, 0x28C, 0x235A0}},
  {"fs305.dat", {0x1C4, 0xA0, 0x28C, 0x19B60}},
  {"fs306.dat", {0x1C4, 0xA0, 0x28C, 0x19380}},
  {"fs307.dat", {0x1C4, 0xA0, 0x28C, 0x19500}},
  {"fs308.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs309.dat", {0xA4, 0xA0, 0xDC, 0x9CA0}},
  {"fs30a.dat", {0x1C4, 0xA0, 0x28C, 0x22C20}},
  {"fs30b.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs30c.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs30d.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs400.dat", {0x134, 0xA0, 0x1B4, 0x1B280}},
  {"fs401.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs402.dat", {0x134, 0xA0, 0x1B4, 0x1B280}},
  {"fs403.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs404.dat", {0x134, 0xA0, 0x1B4, 0x12420}},
  {"fs405.dat", {0x134, 0xA0, 0x1B4, 0x1F9C0}},
  {"fs407.dat", {0x134, 0xA0, 0x1B4, 0x1F9C0}},
  {"fs408.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs409.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs40a.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs40b.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs40c.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"fs40d.dat", {0x134, 0xA0, 0x1B4, 0xEE40}},
  {"fs40e.dat", {0x1C4, 0xA0, 0x28C, 0x197E0}},
  {"fs40f.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs410.dat", {0x134, 0xA0, 0x1B4, 0x1F9C0}},
  {"fs500.dat", {0xA4, 0xA0, 0xDC, 0xB360}},
  {"fs501.dat", {0xA4, 0xA0, 0xDC, 0xB360}},
  {"fs502.dat", {0x134, 0xA0, 0x1B4, 0x13660}},
  {"fs503.dat", {0xA4, 0xA0, 0xDC, 0xA2C0}},
  {"fs504.dat", {0x134, 0xA0, 0x1B4, 0x13660}},
  {"fs505.dat", {0xA4, 0xA0, 0xDC, 0x8320}},
  {"fs506.dat", {0x134, 0xA0, 0x1B4, 0x13660}},
  {"fs507.dat", {0x134, 0xA0, 0x1B4, 0x11FC0}},
  {"fs508.dat", {0x134, 0xA0, 0x1B4, 0x13660}},
  {"fs509.dat", {0xA4, 0xA0, 0xDC, 0x8320}},
  {"fs600.dat", {0xA4, 0xA0, 0xDC, 0x8320}},
  {"fs601.dat", {0xA4, 0xA0, 0xDC, 0x5840}},
  {"fs602.dat", {0x1C4, 0xA0, 0x28C, 0x1C960}},
  {"fs603.dat", {0xA4, 0xA0, 0xDC, 0x8320}},
  {"fs604.dat", {0x134, 0xA0, 0x1B4, 0x10080}},
  {"fs605.dat", {0x1C4, 0xA0, 0x28C, 0x183A0}},
  {"fs606.dat", {0x134, 0xA0, 0x1B4, 0x13660}},
  {"fs607.dat", {0xA4, 0xA0, 0xDC, 0xA2C0}},
  {"fs608.dat", {0x134, 0xA0, 0x1B4, 0x13940}},
  {"fs609.dat", {0xA4, 0xA0, 0xDC, 0x5840}},
  {"fs60a.dat", {0xA4, 0xA0, 0xDC, 0x5840}},
  {"fs60b.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs60c.dat", {0x134, 0xA0, 0x1B4, 0x10D80}},
  {"fs60d.dat", {0xA4, 0xA0, 0xDC, 0x7200}},
  {"fs60e.dat", {0xA4, 0xA0, 0xDC, 0x9CA0}},
  {"fs60f.dat", {0x1C4, 0xA0, 0x28C, 0x1E900}},
  {"fs610.dat", {0xA4, 0xA0, 0xDC, 0xA9A0}},
  {"fs611.dat", {0x134, 0xA0, 0x1B4, 0x13940}},
  {"fs612.dat", {0xA4, 0xA0, 0xDC, 0xA060}},
  {"fs613.dat", {0xA4, 0xA0, 0xDC, 0xA680}},
  {"fs614.dat", {0x1C4, 0xA0, 0x28C, 0x1C960}},
  {"fs615.dat", {0x134, 0xA0, 0x1B4, 0x14640}},
  {"fs616.dat", {0x1C4, 0xA0, 0x28C, 0x1CD20}},
  {"fs617.dat", {0x134, 0xA0, 0x1B4, 0x14640}},
  {"fs700.dat", {0x134, 0xA0, 0x1B4, 0x14640}},
  {"fs701.dat", {0x1C4, 0xA0, 0x28C, 0x18BA0}},
  {"fs702.dat", {0x134, 0xA0, 0x1B4, 0x12340}},
  {"fs703.dat", {0x1C4, 0xA0, 0x28C, 0x1C960}},
  {"fs704.dat", {0x134, 0xA0, 0x1B4, 0x12CC0}},
  {"room000.dat", {0x74, 0x58, 0x94, 0xFDC0}},
  {"room101.dat", {0x194, 0x120, 0x244, 0x28C40}},
  {"room102.dat", {0xA4, 0x120, 0xDC, 0x1F4A0}},
  {"room103.dat", {0x44, 0x11C, 0x4C, 0x27E0}},
  {"room105.dat", {0x74, 0x120, 0x94, 0xC680}},
  {"room106.dat", {0x134, 0x120, 0x1B4, 0x2B2E0}},
  {"room108.dat", {0xD4, 0x120, 0x124, 0x42960}},
  {"room109.dat", {0x164, 0x120, 0x1FC, 0x566C0}},
  {"room10a.dat", {0x44, 0x11C, 0x4C, 0x114A0}},
  {"room10b.dat", {0xA4, 0x120, 0xDC, 0x18F00}},
  {"room10c.dat", {0xD4, 0x120, 0x124, 0x18740}},
  {"room10e.dat", {0xD4, 0x120, 0x124, 0x17220}},
  {"room10f.dat", {0x104, 0x120, 0x16C, 0x15E20}},
  {"room110.dat", {0xA4, 0x120, 0xDC, 0x1EFA0}},
  {"room111.dat", {0x194, 0x120, 0x244, 0x6B280}},
  {"room112.dat", {0x3EC, 0x120, 0x5EC, 0xA9400}},
  {"room113.dat", {0xA4, 0x120, 0xDC, 0x17C40}},
  {"room114.dat", {0x74, 0x120, 0x94, 0x9240}},
  {"room115.dat", {0xA4, 0x120, 0xDC, 0x1B9C0}},
  {"room116.dat", {0x44, 0x11C, 0x4C, 0x32C0}},
  {"room117.dat", {0xA4, 0x120, 0xDC, 0xA760}},
  {"room11c.dat", {0xD4, 0x120, 0x124, 0x31700}},
  {"room200.dat", {0x374, 0x120, 0x514, 0x3A640}},
  {"room201.dat", {0x134, 0x120, 0x1B4, 0x2B8C0}},
  {"room202.dat", {0xA4, 0x120, 0xDC, 0x8E80}},
  {"room203.dat", {0x74, 0x120, 0x94, 0x9B40}},
  {"room204.dat", {0x164, 0x120, 0x1FC, 0x19460}},
  {"room205.dat", {0x74, 0x120, 0x94, 0xB3E0}},
  {"room206.dat", {0xA4, 0x120, 0xDC, 0x143A0}},
  {"room207.dat", {0xA4, 0x120, 0xDC, 0x13F60}},
  {"room208.dat", {0x194, 0x120, 0x244, 0x26860}},
  {"room209.dat", {0xA4, 0x120, 0xDC, 0xE120}},
  {"room20a.dat", {0xA4, 0x120, 0xDC, 0xE360}},
  {"room20b.dat", {0x104, 0x120, 0x16C, 0x164E0}},
  {"room20c.dat", {0xA4, 0x120, 0xDC, 0x17080}},
  {"room20d.dat", {0x134, 0x120, 0x1B4, 0x25200}},
  {"room20e.dat", {0x44, 0x11C, 0x4C, 0xDA40}},
  {"room20f.dat", {0xD4, 0x120, 0x124, 0x14B80}},
  {"room210.dat", {0x44, 0x11C, 0x4C, 0x59A0}},
  {"room211.dat", {0x104, 0x120, 0x16C, 0x1DA80}},
  {"room212.dat", {0x44, 0x11C, 0x4C, 0x7540}},
  {"room213.dat", {0xD4, 0x120, 0x124, 0xFEE0}},
  {"room214.dat", {0xA4, 0x120, 0xDC, 0x179C0}},
  {"room215.dat", {0x104, 0x120, 0x16C, 0x170C0}},
  {"room216.dat", {0xD4, 0x120, 0x124, 0xF860}},
  {"room219.dat", {0x104, 0x120, 0x16C, 0x30500}},
  {"room21a.dat", {0x104, 0x120, 0x16C, 0x1F5E0}},
  {"room21b.dat", {0x1F4, 0x120, 0x2D4, 0x4CB20}},
  {"room300.dat", {0x134, 0x120, 0x1B4, 0x2E860}},
  {"room301.dat", {0x254, 0x120, 0x364, 0x42140}},
  {"room302.dat", {0x74, 0x120, 0x94, 0xD0C0}},
  {"room303.dat", {0xD4, 0x120, 0x124, 0x16080}},
  {"room304.dat", {0x134, 0x120, 0x1B4, 0x38FE0}},
  {"room306.dat", {0x104, 0x120, 0x16C, 0x6A1A0}},
  {"room307.dat", {0x164, 0x120, 0x1FC, 0x349E0}},
  {"room308.dat", {0xD4, 0x120, 0x124, 0x2AAC0}},
  {"room309.dat", {0x104, 0x120, 0x16C, 0x1EFC0}},
  {"room30a.dat", {0xA4, 0x120, 0xDC, 0x1B520}},
  {"room30b.dat", {0x284, 0x120, 0x3AC, 0x79460}},
  {"room30c.dat", {0x104, 0x120, 0x16C, 0x15E20}},
  {"room30d.dat", {0x104, 0x120, 0x16C, 0x15E20}},
  {"room400.dat", {0x104, 0x120, 0x16C, 0x36D60}},
  {"room401.dat", {0x1F4, 0x120, 0x2D4, 0x43EA0}},
  {"room402.dat", {0x74, 0x120, 0x94, 0xD0C0}},
  {"room403.dat", {0x254, 0x120, 0x364, 0x4BF40}},
  {"room404.dat", {0x194, 0x120, 0x244, 0x2A6E0}},
  {"room405.dat", {0x74, 0x120, 0x94, 0xD0C0}},
  {"room407.dat", {0x104, 0x120, 0x16C, 0x42B80}},
  {"room408.dat", {0x2A4, 0x120, 0x3F4, 0x54AE0}},
  {"room409.dat", {0x284, 0x120, 0x3AC, 0x74840}},
  {"room40a.dat", {0x264, 0x120, 0x364, 0x5A2A0}},
  {"room40c.dat", {0x134, 0x120, 0x1B4, 0x47080}},
  {"room40d.dat", {0x44, 0x11C, 0x4C, 0xA260}},
  {"room40e.dat", {0x194, 0x120, 0x244, 0x8DD40}},
  {"room410.dat", {0x134, 0x120, 0x1B4, 0x2C0A0}},
  {"room500.dat", {0x1C4, 0x120, 0x28C, 0x61DC0}},
  {"room501.dat", {0xD4, 0x120, 0x124, 0x38DE0}},
  {"room503.dat", {0x164, 0x120, 0x1FC, 0x379A0}},
  {"room504.dat", {0xA4, 0x120, 0xDC, 0x22080}},
  {"room505.dat", {0x194, 0x120, 0x244, 0x42020}},
  {"room506.dat", {0x44, 0x11C, 0x4C, 0x1ED80}},
  {"room507.dat", {0x74, 0x120, 0x94, 0x19B60}},
  {"room509.dat", {0x134, 0x120, 0x1B4, 0x25400}},
  {"room601.dat", {0x14C, 0x120, 0x1FC, 0x28B20}},
  {"room602.dat", {0x194, 0x120, 0x244, 0x68080}},
  {"room603.dat", {0x374, 0x120, 0x514, 0xA12C0}},
  {"room604.dat", {0x434, 0x120, 0x634, 0x83500}},
  {"room605.dat", {0x74, 0x120, 0x94, 0x18300}},
  {"room606.dat", {0x74, 0x120, 0x94, 0x8140}},
  {"room607.dat", {0x134, 0x120, 0x1B4, 0x1B880}},
  {"room608.dat", {0x44, 0x11C, 0x4C, 0x14900}},
  {"room609.dat", {0x74, 0x120, 0x94, 0x8940}},
  {"room60a.dat", {0x1C4, 0x120, 0x28C, 0x890E0}},
  {"room60b.dat", {0xA4, 0x120, 0xDC, 0x2EAA0}},
  {"room60c.dat", {0x26C, 0x120, 0x3AC, 0x7EDC0}},
  {"room60e.dat", {0x44, 0x11C, 0x4C, 0xC060}},
  {"room610.dat", {0x134, 0x120, 0x1B4, 0x39EE0}},
  {"room611.dat", {0x194, 0x120, 0x244, 0x20920}},
  {"room612.dat", {0x1C4, 0x120, 0x28C, 0x1F920}},
  {"room613.dat", {0x134, 0x120, 0x1B4, 0x8A80}},
  {"room614.dat", {0x134, 0x120, 0x1B4, 0x3F120}},
  {"room615.dat", {0x194, 0x120, 0x244, 0x4C220}},
  {"room616.dat", {0xA4, 0x120, 0xDC, 0x314A0}},
  {"room617.dat", {0x224, 0x120, 0x31C, 0x4F1E0}},
  {"room700.dat", {0x254, 0x120, 0x364, 0xAE5A0}},
  {"room701.dat", {0x1C4, 0x120, 0x28C, 0x2B840}},
  {"room702.dat", {0x284, 0x120, 0x3AC, 0x88140}},
  {"room703.dat", {0x1F4, 0x120, 0x2D4, 0x414A0}},
  {"room704.dat", {0x224, 0x120, 0x31C, 0x3FB40}},
  {"room800.dat", {0x104, 0x120, 0x16C, 0x15E20}},
  {""},
};

STREAM_DAT Stream_core_tbl[22] = {
  {"core00.dat", {0xD4, 0x94, 0x124, 0x10640}},
  {"core01.dat", {0xD4, 0x94, 0x124, 0x11B00}},
  {"core11.dat", {0xD4, 0x94, 0x124, 0x223E0}},
  {"core12.dat", {0xD4, 0x94, 0x124, 0xA640}},
  {"core13.dat", {0x194, 0x94, 0x244, 0x1BD40}},
  {"core14.dat", {0xD4, 0x94, 0x124, 0x14100}},
  {"core15.dat", {0xD4, 0x94, 0x124, 0x144C0}},
  {"core16.dat", {0xB4, 0x94, 0x94, 0x30C20}},
  {"core17.dat", {0x84, 0x94, 0x94, 0x30CE0}},
  {"core18.dat", {0xB4, 0x94, 0x94, 0x34020}},
  {"core19.dat", {0xB4, 0x94, 0x94, 0x24600}},
  {"core20.dat", {0xB4, 0x94, 0x94, 0x3CA00}},
  {"core21.dat", {0x134, 0x94, 0x1B4, 0x104E0}},
  {"core22.dat", {0x164, 0x94, 0x1FC, 0xA280}},
  {"core32.dat", {0x44, 0x90, 0x4C, 0xB180}},
  {"core33.dat", {0x44, 0x90, 0x4C, 0xBBC0}},
  {"core34.dat", {0x44, 0x90, 0x4C, 0xC220}},
  {"core35.dat", {0x44, 0x90, 0x4C, 0x8900}},
  {"core36.dat", {0x44, 0x90, 0x4C, 0x8D40}},
  {"core37.dat", {0x44, 0x90, 0x4C, 0x12200}},
  {"core38.dat", {0x44, 0x90, 0x4C, 0xEDA0}},
  {""},
};

STREAM_DAT Stream_bgm_tbl[70] = {
  {"sub00.dat", {0xF4, 0x50, 0x124, 0x125F60}},
  {"sub01.dat", {0xE4, 0x50, 0x94, 0x1B57C0}},
  {"sub02.dat", {0x44, 0x4C, 0x4C, 0x18800}},
  {"sub03.dat", {0xF4, 0x50, 0x124, 0x42E80}},
  {"sub04.dat", {0xE4, 0x50, 0x124, 0x130900}},
  {"sub05.dat", {0xF4, 0x50, 0x124, 0x37BAC0}},
  {"sub06.dat", {0x44, 0x4C, 0x4C, 0x55000}},
  {"sub07.dat", {0x44, 0x4C, 0x4C, 0x6E340}},
  {"sub08.dat", {0x44, 0x4C, 0x4C, 0x2A980}},
  {"sub09.dat", {0x3C, 0x4C, 0x4C, 0xB780}},
  {"sub10.dat", {0xC4, 0x50, 0x94, 0x18400}},
  {"sub11.dat", {0xF4, 0x50, 0x124, 0x27E3C0}},
  {"sub12.dat", {0xE4, 0x50, 0x94, 0x19F240}},
  {"sub13.dat", {0xE4, 0x50, 0x94, 0x95580}},
  {"sub14.dat", {0x3C, 0x4C, 0x4C, 0x30CC0}},
  {"sub15.dat", {0x54, 0x4C, 0x94, 0x5C680}},
  {"sub16.dat", {0xF4, 0x50, 0x124, 0x200FA0}},
  {"sub17.dat", {0xC4, 0x50, 0x94, 0x146C60}},
  {"sub18.dat", {0xC4, 0x50, 0x94, 0xB1980}},
  {"sub19.dat", {0xC4, 0x50, 0x94, 0x8FD40}},
  {"sub20.dat", {0x114, 0x50, 0x94, 0x64B580}},
  {"sub21.dat", {0xC4, 0x50, 0x94, 0x1B880}},
  {"sub22.dat", {0xC4, 0x50, 0x94, 0xBAFC0}},
  {"sub23.dat", {0xC4, 0x50, 0x94, 0x9BD00}},
  {"sub24.dat", {0xC4, 0x50, 0x94, 0x94240}},
  {"sub25.dat", {0x74, 0x58, 0x94, 0x35180}},
  {"sub26.dat", {0xF4, 0x50, 0x124, 0x301660}},
  {"sub27.dat", {0xF4, 0x50, 0x124, 0x360180}},
  {"sub28.dat", {0xC4, 0x50, 0x94, 0x20C00}},
  {"sub29.dat", {0xE4, 0x50, 0x94, 0x20C00}},
  {"sub30.dat", {0x54, 0x4C, 0x4C, 0x3ED00}},
  {"sub31.dat", {0x3C, 0x4C, 0x4C, 0x16D40}},
  {"sub32.dat", {0x44, 0x4C, 0x4C, 0x310A0}},
  {"sub33.dat", {0x3C, 0x4C, 0x4C, 0x254C0}},
  {"sub34.dat", {0xF4, 0x50, 0x124, 0x2F73C0}},
  {"sub35.dat", {0xC4, 0x50, 0x94, 0xD0660}},
  {"sub36.dat", {0xC4, 0x50, 0x94, 0x148D00}},
  {"sub38.dat", {0x44, 0x4C, 0x4C, 0x39BC0}},
  {"sub39.dat", {0x54, 0x4C, 0x4C, 0x16780}},
  {"sub40.dat", {0x5C, 0x4C, 0x94, 0xB1640}},
  {"sub41.dat", {0xE4, 0x50, 0x124, 0x17CE0}},
  {"sub42.dat", {0xC4, 0x50, 0x94, 0x2D9A0}},
  {"sub43.dat", {0xD4, 0x50, 0x94, 0xE4060}},
  {"sub44.dat", {0x54, 0x4C, 0x94, 0xBBF40}},
  {"sub45.dat", {0xE4, 0x50, 0x94, 0x12A280}},
  {"sub46.dat", {0xF4, 0x50, 0x124, 0x39C680}},
  {"sub47.dat", {0x44, 0x4C, 0x4C, 0x26380}},
  {"sub48.dat", {0xC4, 0x50, 0x94, 0x2144C0}},
  {"sub49.dat", {0xE4, 0x50, 0x124, 0x3AC480}},
  {"sub50.dat", {0x54, 0x4C, 0x94, 0x25980}},
  {"sub51.dat", {0x104, 0x50, 0x124, 0x581040}},
  {"sub52.dat", {0x114, 0x50, 0x124, 0x606BA0}},
  {"sub53.dat", {0xC4, 0x50, 0x94, 0x902C0}},
  {"sub54.dat", {0xF4, 0x50, 0x94, 0x29D9A0}},
  {"sub55.dat", {0xE4, 0x50, 0x94, 0x1E88A0}},
  {"sub56.dat", {0xF4, 0x50, 0x94, 0x29D9A0}},
  {"sub57.dat", {0x44, 0x4C, 0x4C, 0x24980}},
  {"sub58.dat", {0x54, 0x4C, 0x94, 0x152A0}},
  {"sub59.dat", {0x44, 0x4C, 0x4C, 0x14600}},
  {"sub60.dat", {0x104, 0x50, 0x124, 0x37F280}},
  {"sub61.dat", {0x44, 0x4C, 0x4C, 0x310A0}},
  {"sub62.dat", {0xE4, 0x50, 0x94, 0x196E00}},
  {"sub63.dat", {0xB4, 0x50, 0x94, 0x520C0}},
  {"sub64.dat", {0xC4, 0x50, 0x94, 0x5ED40}},
  {"sub65.dat", {0xC4, 0x50, 0x94, 0x2E7C0}},
  {"sub66.dat", {0xC4, 0x50, 0x94, 0x29780}},
  {"sub67.dat", {0x44, 0x4C, 0x4C, 0x43DE0}},
  {"sub68.dat", {0xC4, 0x50, 0x94, 0xEB700}},
  {"sub69.dat", {0x44, 0x4C, 0x4C, 0x55000}},
  {""},
};

STREAM_DAT Stream_die_tbl[8] = {
  {"die0.dat", {0x44, 0x4C, 0x4C, 0xB180}},
  {"die1.dat", {0x44, 0x4C, 0x4C, 0xBBC0}},
  {"die2.dat", {0x44, 0x4C, 0x4C, 0xC220}},
  {"die3.dat", {0x44, 0x4C, 0x4C, 0x8900}},
  {"die4.dat", {0x44, 0x4C, 0x4C, 0x8D40}},
  {"die5.dat", {0x44, 0x4C, 0x4C, 0x12200}},
  {"die6.dat", {0x44, 0x4C, 0x4C, 0xEDA0}},
  {""},
};

#if defined(DOL)
STREAM_DAT Stream_voice_tbl[25] = {
  {"v0p0.dat", {0x35C, 0xDC, 0x43C, 0x213860}},
  {"v1p0.dat", {0x394, 0xE4, 0x484, 0xF5C60}},
  {"v1p1.dat", {0x394, 0xE4, 0x484, 0x15E0E0}},
  {"v1p2.dat", {0x394, 0xE4, 0x484, 0x1199A0}},
  {"v1p3.dat", {0xBC, 0x64, 0xDC, 0x347A0}},
  {"v2p0.dat", {0x394, 0xE4, 0x484, 0x1C9D40}},
  {"v2p1.dat", {0x394, 0xE4, 0x484, 0x1AA0C0}},
  {"v2p2.dat", {0x2EC, 0xC8, 0x3AC, 0x10B300}},
  {"v3p0.dat", {0x394, 0xE4, 0x484, 0x268F60}},
  {"v3p1.dat", {0x394, 0xE4, 0x484, 0x193400}},
  {"v3p2.dat", {0x394, 0xE4, 0x484, 0x1A3B80}},
  {"v3p3.dat", {0xF4, 0x6C, 0x124, 0x4C860}},
  {"v4p0.dat", {0x394, 0xE4, 0x484, 0x18BE20}},
  {"v4p1.dat", {0x394, 0xE4, 0x484, 0x1B38A0}},
  {"v4p2.dat", {0x394, 0xE4, 0x484, 0x19F4A0}},
  {"v4p3.dat", {0x12C, 0x78, 0x16C, 0x63740}},
  {"v5p0.dat", {0x394, 0xE4, 0x484, 0x1499A0}},
  {"v5p1.dat", {0x164, 0x80, 0x1B4, 0x102FE0}},
  {"v6p0.dat", {0x394, 0xE4, 0x484, 0x1461A0}},
  {"v6p1.dat", {0x394, 0xE4, 0x484, 0x20B840}},
  {"v6p2.dat", {0x394, 0xE4, 0x484, 0x14AFE0}},
  {"v6p3.dat", {0x2B4, 0xBC, 0x364, 0x1E5C40}},
  {"v7p0.dat", {0x394, 0xE4, 0x484, 0x227860}},
  {"v8p0.dat", {0x164, 0x64, 0x16C, 0x22D260}},
  {""},
};
#elif defined(CLAIRE)
STREAM_DAT Stream_voice_tbl[25] = {
  {"v0p0.dat", {0x35C, 0xDC, 0x43C, 0x213860}},
  {"v1p0.dat", {0x394, 0xE4, 0x484, 0xF5C60}},
  {"v1p1.dat", {0x394, 0xE4, 0x484, 0x15E0E0}},
  {"v1p2.dat", {0x394, 0xE4, 0x484, 0x1199A0}},
  {"v1p3.dat", {0xBC, 0x64, 0xDC, 0x347A0}},
  {"v2p0.dat", {0x394, 0xE4, 0x484, 0x1C9D40}},
  {"v2p1.dat", {0x394, 0xE4, 0x484, 0x1AA0C0}},
  {"v2p2.dat", {0x2EC, 0xC8, 0x3AC, 0x10B300}},
  {"v3p0.dat", {0x394, 0xE4, 0x484, 0x268F60}},
  {"v3p1.dat", {0x394, 0xE4, 0x484, 0x193400}},
  {"v3p2.dat", {0x394, 0xE4, 0x484, 0x1A3B80}},
  {"v3p3.dat", {0xF4, 0x6C, 0x124, 0x4C860}},
  {"v4p0.dat", {0x394, 0xE4, 0x484, 0x18BE20}},
  {"v4p1.dat", {0x394, 0xE4, 0x484, 0x1B38A0}},
  {"v4p2.dat", {0x394, 0xE4, 0x484, 0x19F4A0}},
  {"v4p3.dat", {0x12C, 0x78, 0x16C, 0x63740}},
  {"v5p0.dat", {0x394, 0xE4, 0x484, 0x1499A0}},
  {"v5p1.dat", {0x164, 0x80, 0x1B4, 0x102FE0}},
  {"v6p0.dat", {0x394, 0xE4, 0x484, 0x1461A0}},
  {"v6p1.dat", {0x394, 0xE4, 0x484, 0x20B840}},
  {"v6p2.dat", {0x394, 0xE4, 0x484, 0x14AFE0}},
  {"v6p3.dat", {0x2B4, 0xBC, 0x364, 0x1E5C40}},
  {"v7p0.dat", {0x394, 0xE4, 0x484, 0x227860}},
  {"v8p0.dat", {0x164, 0x64, 0x16C, 0x22D260}},
  {""},
};
#else
STREAM_DAT Stream_voice_tbl[23] = {
  {"v0p0.dat", {0x2EC, 0xC8, 0x3AC, 0x183B60}},
  {"v1p0.dat", {0x394, 0xE4, 0x484, 0x107440}},
  {"v1p1.dat", {0x324, 0xD0, 0x3F4, 0x1100C0}},
  {"v2p0.dat", {0x394, 0xE4, 0x484, 0x1A4EC0}},
  {"v2p1.dat", {0x2EC, 0xC8, 0x3AC, 0x1295E0}},
  {"v3p0.dat", {0x394, 0xE4, 0x484, 0x19A700}},
  {"v3p1.dat", {0x394, 0xE4, 0x484, 0x18C4E0}},
  {"v3p2.dat", {0x394, 0xE4, 0x484, 0x1C3C60}},
  {"v3p3.dat", {0x394, 0xE4, 0x484, 0x14D600}},
  {"v3p4.dat", {0x164, 0x80, 0x1B4, 0x769E0}},
  {"v4p0.dat", {0x394, 0xE4, 0x484, 0x192560}},
  {"v4p1.dat", {0x394, 0xE4, 0x484, 0x1A1300}},
  {"v4p2.dat", {0x164, 0x80, 0x1B4, 0x59D00}},
  {"v5p0.dat", {0x394, 0xE4, 0x484, 0x19B7E0}},
  {"v5p1.dat", {0xBC, 0x64, 0xDC, 0x9CB40}},
  {"v6p0.dat", {0x394, 0xE4, 0x484, 0x22C760}},
  {"v6p1.dat", {0x394, 0xE4, 0x484, 0x1A7B60}},
  {"v6p2.dat", {0x394, 0xE4, 0x484, 0x1AB440}},
  {"v6p3.dat", {0x394, 0xE4, 0x484, 0x23DC20}},
  {"v6p4.dat", {0x4C, 0x54, 0x4C, 0x46080}},
  {"v7p0.dat", {0x394, 0xE4, 0x484, 0x21C460}},
  {"v8p0.dat", {0x164, 0x64, 0x16C, 0x22D260}},
  {""},
};
#endif

STREAM_BGM Stream_loop_tbl[62] = {
  {"main00", 0x15397, 0xA3725},
  {"main00_1", 0x0, 0x39318},
  {"main00_2", 0x0, 0xAC697},
  {"main01", 0x0, 0xD9FFC},
  {"main02", 0x0, 0x18D3D8},
  {"main03", 0x0, 0x3C107C},
  {"main04", 0x0, 0x346A3},
  {"main04_1", 0x0, 0x4A882},
  {"main05", 0x0, 0x16ABE2},
  {"main06", 0xDEB33, 0x128F29},
  {"main07", 0x0, 0x26E777},
  {"main08", 0x0, 0x2B3CE3},
  {"main0a", 0xEC08, 0x19ED59},
  {"main0c", 0x0, 0xD86FD},
  {"main0d", 0x150D13, 0x218C97},
  {"main0e", 0x0, 0x245507},
  {"main0f", 0x0, 0x9ACD3},
  {"main0f_1", 0x0, 0x4A37F},
  {"main10", 0x97075, 0x1DCF92},
  {"main11", 0x0, 0x1E22A8},
  {"main12", 0x924CD, 0x1CCDF2},
  {"main13", 0x0, 0x3662E4},
  {"main14", 0x0, 0xC7833},
  {"main14_1", 0x0, 0xC424A},
  {"main15", 0xE3F58, 0x1C796B},
  {"main16", 0x22779, 0xB50AF},
  {"main17", 0x177A45, 0x324174},
  {"main18", 0x0, 0x98967F},
  {"main19", 0x0, 0x35563},
  {"main1a", 0x14880, 0x71E9A},
  {"main1b", 0x0, 0xB5C38},
  {"main1b_1", 0xAE26, 0xA5FC7},
  {"main1c", 0x3CF3, 0x3A1FD},
  {"main1d", 0x11A7D6, 0x150A08},
  {"main1e", 0xD953B, 0x1B29FA},
  {"main1f", 0x0, 0x177529},
  {"main20", 0x0, 0x1D587},
  {"main21", 0x0, 0x98967F},
  {"main22", 0x0, 0x24E4E9},
  {"main23", 0x0, 0x1704E1},
  {"main24", 0x0, 0x1D04F3},
  {"main25", 0x0, 0x29ED34},
  {"main26", 0x0, 0x98967F},
  {"main27", 0x0, 0x1FF17B},
  {"main28", 0x0, 0x1482B0},
  {"main29", 0x0, 0x124673},
  {"main2a", 0x0, 0xB2EA4},
  {"main2b", 0x861F3, 0x1B2047},
  {"main2c", 0x0, 0xF63E4},
  {"main2d", 0x13F46, 0xAF3CE},
  {"main2e", 0x17384, 0xA6E4A},
  {"main2f", 0x1621A, 0xA0B9B},
  {"main30", 0x0, 0x98967F},
  {"main31", 0x0, 0x26F3CC},
  {"main33", 0x1D9D2, 0x17FA0E},
  {"main34", 0x0, 0x1A6503},
  {"main35", 0x0, 0x1BA786},
  {"main36", 0x22D5B, 0x17EEF0},
  {"main37", 0x58906, 0x1BA966},
  {"main38", 0x0, 0x119C00},
  {"main39", 0x0, 0xD329D},
  {"", 0x0, 0x0},
};

extern char Stream_path_fmt[];
extern char Stream_file_str[];
extern char Stream_ast_str_id0[];
extern char Stream_ast_result[];
extern char Stream_ast_result_ns[];
extern char Stream_ast_id0[];
extern char Stream_ast_id1[];
extern char Stream_str_main18[];
extern char Stream_str_main21[];
extern char Stream_str_main26[];
extern char Stream_str_main30[];

static STREAM_SLOT Stream_slot[8];

long Stream_open(STREAM *s, char *name) {
  char path[0x110];
  long i;
  long slot;
  long ret;

  for (slot = 0; slot < 8; slot++) {
    if (Stream_slot[slot].flag == 0) {
      break;
    }
  }
  if (slot >= 8) {
    return 0;
  }
  strcpy((char *)s, name);
  for (i = 0;; i++) {
    if (Stream_loop_tbl[i].name[0] == 0) {
      DEBUG_PRINT("%s is not in the loop table\n", name);
      break;
    }
    if (strcmp(name, Stream_loop_tbl[i].name) == 0) {
      s->loop = &Stream_loop_tbl[i];
      DEBUG_PRINT("%08x loop %d %d\n", s->loop, s->loop->loop_start, s->loop->loop_end);
      break;
    }
  }
  sprintf(path, Stream_path_fmt, name);
  ret = Stream_setup(path, s);
  if (ret == 0) {
    return 0;
  }
  strcpy(s->name, path);
  if (Snd_work.busy == 0) {
    for (i = 0;; i++) {
      if (Main_bgm_tbl[i].name[0] == 0) {
        break;
      }
      if (strcmp(name, Main_bgm_tbl[i].name) == 0) {
        DEBUG_PRINT("vol = %d\n", Main_bgm_tbl[i].vol);
        s->base_vol = Main_bgm_tbl[i].vol;
        break;
      }
    }
  }
  s->vol = 0x7F;
  s->pan = 0x40;
  s->span = 0x40;
  s->auxa = 0;
  s->auxb = 0;
  s->fi[0].align = s->fi[1].align = 0;
  s->fi[0].end = s->fi[1].end = 0;
  s->fi[0].flags = s->fi[1].flags = 0;
  Stream_loop_set(s, name);
  DEBUG_PRINT("%s loop = %d\n", s, s->loop_flg);
  DVDOpen(s->name, &s->fi[0].fh[0]);
  Dvd_read(&s->fi[0].fh[0], s->fi[0].buf, s->fi[0].size, s->fi[0].top_ofs, 0);
  DVDClose(&s->fi[0].fh[0]);
  s->fi[0].pos += s->fi[0].size;
  s->fi[0].played = s->fi[0].size;
  sndStreamARAMUpdate(s->fi[0].id, 0, s->fi[0].size / 2, 0, 0);
  DEBUG_PRINT("id = %d\n", s->fi[0].id);
  s->fi[0].state = 1;
  if (s->stereo == 1) {
    DEBUG_PRINT("stereo = %d\n", s->stereo);
    DVDOpen(s->name, &s->fi[1].fh[0]);
    Dvd_read(&s->fi[1].fh[0], s->fi[1].buf, s->fi[1].size, s->fi[1].top_ofs, 0);
    DVDClose(&s->fi[1].fh[0]);
    s->fi[1].pos += s->fi[1].size;
    s->fi[1].played = s->fi[1].size;
    sndStreamARAMUpdate(s->fi[1].id, 0, s->fi[1].size / 2, 0, 0);
    DEBUG_PRINT("id = %d\n", s->fi[1].id);
    s->fi[1].state = 1;
  }
  s->status = 1;
  s->unk148 = 0;
  Stream_slot[slot].s = s;
  Stream_slot[slot].flag = 1;
  return 1;
}

long Stream_play(STREAM *s) {
  long i;
  long ret;
  long vol;

  for (i = 0; i < 8; i++) {
    if (Stream_slot[i].s == s) {
      if (Stream_slot[i].flag == 0) {
        return 1;
      } else {
        (void)0;
      }
      break;
    }
  }
  if (i >= 8) {
    return 1;
  }
  Snd_work.unk10 |= 8;
  (s->fi[0].id != 0xFFFFFFFF) ? (void)0 : __assert(Stream_file_str, 0x125, Stream_ast_str_id0);
  if (s->status == 2) {
    Stream_setup(s->name, s);
    s->fi[0].align = s->fi[1].align = 0;
    s->fi[0].end = s->fi[1].end = 0;
    DVDOpen(s->name, &s->fi[0].fh[0]);
    Dvd_read(&s->fi[0].fh[0], s->fi[0].buf, s->fi[0].size, s->fi[0].top_ofs, 0);
    DVDClose(&s->fi[0].fh[0]);
    s->fi[0].pos += s->fi[0].size;
    s->fi[0].played = s->fi[0].size;
    sndStreamARAMUpdate(s->fi[0].id, 0, s->fi[0].size / 2, 0, 0);
    s->fi[0].state = 1;
    s->unk148 = 0;
    s->fi[0].flags = 0;
  }
  if (s->stereo == 1) {
    vol = Volume_Bgm * (s->vol * s->base_vol / 127) / 100;
    if (s->status == 2) {
      DVDOpen(s->name, &s->fi[1].fh[0]);
      Dvd_read(&s->fi[1].fh[0], s->fi[1].buf, s->fi[1].size, s->fi[1].top_ofs, 0);
      DVDClose(&s->fi[1].fh[0]);
      s->fi[1].pos += s->fi[1].size;
      s->fi[1].played = s->fi[1].size;
      sndStreamARAMUpdate(s->fi[1].id, 0, s->fi[1].size / 2, 0, 0);
      s->fi[1].state = 1;
      s->fi[1].flags = 0;
    }
    ret = sndStreamActivate(s->fi[0].id);
    (ret == 1) ? (void)0 : __assert(Stream_file_str, 0x14A, Stream_ast_result);
    ret = sndStreamActivate(s->fi[1].id);
    (ret == 1) ? (void)0 : __assert(Stream_file_str, 0x14C, Stream_ast_result_ns);
    sndStreamMixParameter(s->fi[0].id, vol, 0, 0, s->auxb);
    sndStreamMixParameter(s->fi[1].id, vol, 127, 127, s->auxb);
  } else {
    vol = Volume_Bgm * (s->vol * s->base_vol / 127) / 100;
    ret = sndStreamActivate(s->fi[0].id);
    (ret == 1) ? (void)0 : __assert(Stream_file_str, 0x156, Stream_ast_result);
    sndStreamMixParameter(s->fi[0].id, vol, 64, 0, s->auxb);
  }
  DEBUG_PRINT("stream vol %d\n", vol);
  s->status = 3;
  Stream_slot[i].flag = 3;
  return 1;
}

long Stream_stop(STREAM *s) {
  long i;
  if (s->status != 3) {
    return 1;
  }
  Snd_work.unk10 |= 0x10;
  if (Sys_work.Dvd_err == 0) {
    for (;;) {
      if (!(Sys_work.Flg & SYSF_STREAM_READ)) {
        if (s->fi[0].flags & STREAM_OPEN) {
          DVDClose(&s->fi[0].fh[0]);
        }
        if (s->fi[0].flags & STREAM_LOOP_OPEN) {
          DVDClose(&s->fi[0].fh[1]);
        }
        break;
      }
      Thread_sleep(20);
    }
  }
  sndStreamDeactivate(s->fi[0].id);
  sndStreamFree(s->fi[0].id);
  if (s->stereo == 1) {
    sndStreamDeactivate(s->fi[1].id);
    sndStreamFree(s->fi[1].id);
    if (Sys_work.Dvd_err == 0) {
      for (;;) {
        if (!(Sys_work.Flg & SYSF_STREAM_READ)) {
          if (s->fi[1].flags & STREAM_OPEN) {
            DVDClose(&s->fi[1].fh[0]);
          }
          if (s->fi[1].flags & STREAM_LOOP_OPEN) {
            DVDClose(&s->fi[1].fh[1]);
          }
          break;
        }
        Thread_sleep(20);
      }
    }
  }
  s->status = 2;
  for (i = 0; i < 8; i++) {
    if (Stream_slot[i].s == s) {
      Stream_slot[i].flag = 1;
    }
  }
  return 1;
}

long Stream_close(STREAM *s) {
  long i;
  Snd_work.unk10 |= 0x20;
  if (s->status == 3) {
    sndStreamDeactivate(s->fi[0].id);
  }
  if (s->status != 2) {
    sndStreamFree(s->fi[0].id);
    if (s->fi[0].flags & STREAM_OPEN) {
      s->fi[0].flags &= ~STREAM_OPEN;
      DVDClose(&s->fi[0].fh[0]);
    }
    if (s->fi[0].flags & STREAM_LOOP_OPEN) {
      s->fi[0].flags &= ~STREAM_LOOP_OPEN;
      DVDClose(&s->fi[0].fh[1]);
    }
  }
  if (s->stereo == 1) {
    if (s->status == 3) {
      sndStreamDeactivate(s->fi[1].id);
    }
    if (s->status != 2) {
      sndStreamFree(s->fi[1].id);
      if (s->fi[1].flags & STREAM_OPEN) {
        s->fi[1].flags &= ~STREAM_OPEN;
        DVDClose(&s->fi[1].fh[0]);
      }
      if (s->fi[1].flags & STREAM_LOOP_OPEN) {
        s->fi[1].flags &= ~STREAM_LOOP_OPEN;
        DVDClose(&s->fi[1].fh[1]);
      }
    }
  }
  s->status = 0;
  for (i = 0; i < 8; i++) {
    if (Stream_slot[i].s == s) {
      Stream_slot[i].flag = 0;
      Stream_slot[i].s = 0;
      break;
    }
  }
  if (i >= 8) {
    *(long *)0x10 = 0;
  }
  return 1;
}

ulong Stream_update_l(void *buf1, ulong len1, void *buf2, ulong len2, ulong user) {
  STREAM *s = (STREAM *)user;
  long n = 0;
  switch (s->fi[0].state) {
  case 0:
    if (len1 > s->fi[0].size / 2) {
      s->fi[0].state = 1;
      Stream_read(s, 0);
      n = s->fi[0].len / 4;
    }
    break;
  case 1:
    if (s->fi[0].size / 2 > len1 && len1 != 0) {
      s->fi[0].state = 0;
      Stream_read(s, 0);
      n = s->fi[0].len / 4;
    }
    break;
  }
  return 0;
}

ulong Stream_update_r(void *buf1, ulong len1, void *buf2, ulong len2, ulong user) {
  STREAM *s = (STREAM *)user;
  long n = 0;
  switch (s->fi[1].state) {
  case 0:
    if (len1 > s->fi[1].size / 2) {
      s->fi[1].state = 1;
      Stream_read(s, 1);
      n = s->fi[1].len / 4;
    }
    break;
  case 1:
    if (s->fi[1].size / 2 > len1 && len1 != 0) {
      s->fi[1].state = 0;
      Stream_read(s, 1);
      n = s->fi[1].len / 4;
    }
    break;
  }
  return 0;
}

void Stream_read(STREAM *s, long i) {
  long n;
  long len;
  long off;

  Snd_work.unk10 |= 4;
  strcpy(Snd_work.read_name, (char *)s);
  s->busy = 1;
  n = i;
  if (s->fi[i].end != 0) {
    Stream_silence_set(s, i);
    return;
  }
  Sys_work.Flg |= SYSF_STREAM_READ;
  len = s->fi[n].size;
  off = s->fi[n].pos + s->fi[n].top_ofs;
  if (s->fi[n].align & 1) {
    off -= 2;
    len += 0x20;
  }
  if (off + len > s->fi[n].end_ofs) {
    len = (len - (off + len - s->fi[n].end_ofs)) & ~0x1F;
    if (len == 0) {
      len = s->fi[n].size;
      off = s->fi[n].top_ofs;
      s->fi[n].pos = 0;
    }
  }
  if (Dvd_drive_ck() == 0) {
    Snd_work.unk10 |= 0x30;
    return;
  }
  if (s->fi[n].flags & STREAM_OPEN) {
    if (s->fi[n].flags & STREAM_READ_DONE) {
      s->fi[n].flags &= STREAM_READ_DONE;
      s->fi[n].flags &= STREAM_OPEN;
      DVDClose(&s->fi[n].fh[0]);
    } else {
      Snd_work.unk10 |= 1;
      s->fi[n].state = 1 - s->fi[n].state;
      return;
    }
  }
  DVDOpen(s->name, &s->fi[n].fh[0]);
  Dvd_log_add(&s->fi[n].fh[0], Stream_file_str, 0x2D2);
  DVDReadAsyncPrio(&s->fi[n].fh[0], s->fi[n].src, len, off, Stream_read_cb, 2);
  s->fi[n].flags |= STREAM_OPEN;
  if (off + len > s->fi[n].end_ofs) {
    DEBUG_PRINT("%d %d %d\n", off, s->fi[n].size, s->fi[n].end_ofs);
    s->fi[n].over = 1;
    s->fi[n].pos = 0;
    return;
  }
  if (s->fi[n].end_ofs == off + len) {
    if (s->loop_flg == 0) {
      s->fi[n].end = 1;
      return;
    }
    s->fi[n].pos = 0;
    return;
  }
  if (s->fi[n].align == 1) {
    len -= 30;
  }
  s->fi[n].pos += len;
}

void Stream_read_cb(long result, DVDFileInfo *fileInfo) {
  long off;
  long rlen;
  uchar *dst;
  long roff;
  long len;
  long i;
  STREAM *s;
  long n;

  s = 0;
  for (i = 0; i < 8; i++) {
    if (&Stream_slot[i].s->fi[0].fh[0] == fileInfo || &Stream_slot[i].s->fi[1].fh[0] == fileInfo) {
      s = Stream_slot[i].s;
      if (&Stream_slot[i].s->fi[0].fh[0] == fileInfo) {
        n = 0;
      } else {
        n = 1;
      }
      break;
    }
  }
  if (i >= 8) {
    DEBUG_PRINT("unknown file %08x\n", fileInfo);
    return;
  }
  s->fi[n].flags |= STREAM_READ_DONE;
  switch (result) {
  case -1:
    Sys_work.Flg &= ~SYSF_STREAM_READ;
    return;
  case -3:
    Sys_work.Flg &= ~SYSF_STREAM_READ;
    return;
  }
  off = 0;
  switch (s->fi[n].state) {
  case 0:
    off = s->fi[n].size / 2;
    dst = s->fi[n].buf + s->fi[n].size;
    break;
  case 1:
    dst = s->fi[n].buf;
    break;
  }
  memset(dst, 0, s->fi[n].size);
  if (s->fi[n].align & 1) {
    result -= 0x20;
    memcpy(dst, s->fi[n].src + 2, result);
    s->fi[n].align -= 1;
  } else {
    memcpy(dst, s->fi[n].src, result);
  }
  len = result / 2;
  Sys_work.Flg &= ~SYSF_STREAM_READ;
  if (result + s->fi[n].played > s->loop->loop_end * 2) {
    Sys_work.Flg |= SYSF_STREAM_READ;
    len = s->fi[n].size + s->fi[n].played - s->loop->loop_end * 2;
    s->fi[n].loop_rest = result - (result + s->fi[n].played - s->loop->loop_end * 2);
    roff = s->fi[n].top_ofs + s->loop->loop_start * 2;
    rlen = len;
    if (roff % 4 != 0) {
      roff -= 2;
      rlen += 0x20;
      s->fi[n].align |= 2;
    }
    if (Dvd_drive_ck() == 0) {
      return;
    }
    if (s->fi[n].flags & STREAM_LOOP_OPEN) {
      DVDClose(&s->fi[n].fh[1]);
      s->fi[n].flags &= STREAM_LOOP_OPEN;
    }
    DVDOpen(s->name, &s->fi[n].fh[1]);
    Dvd_log_add(&s->fi[n].fh[1], Stream_file_str, 0x377);
    DVDReadAsyncPrio(&s->fi[n].fh[1], s->fi[n].src, (rlen + 0x1F) & ~0x1F, roff, Stream_loop_read_cb, 2);
    s->fi[n].flags |= STREAM_LOOP_OPEN;
    s->fi[n].pos = len + s->loop->loop_start * 2;
    s->fi[n].played = len;
    if (s->fi[n].pos % 4 != 0) {
      s->fi[n].align |= 1;
    }
    return;
  } else {
    s->fi[n].played += result;
    sndStreamARAMUpdate(s->fi[n].id, off, len, 0, 0);
    s->busy = 0;
  }
}

void Stream_loop_read_cb(long result, DVDFileInfo *fileInfo) {
  STREAM *s;
  long i;
  long n;
  long off;
  long len;
  long skip;
  uchar *dst;

  s = 0;
  DEBUG_PRINT("result = %d\n", result == -1);
  Sys_work.Flg &= ~SYSF_STREAM_READ;
  for (i = 0; i < 8; i++) {
    if (&Stream_slot[i].s->fi[0].fh[1] == fileInfo || &Stream_slot[i].s->fi[1].fh[1] == fileInfo) {
      s = Stream_slot[i].s;
      if (&Stream_slot[i].s->fi[0].fh[1] == fileInfo) {
        n = 0;
      } else {
        n = 1;
      }
      break;
    }
  }
  if (i >= 8) {
    DEBUG_PRINT("unknown file %08x\n", fileInfo);
    return;
  }
  off = 0;
  switch (s->fi[n].state) {
  case 0:
    off = s->fi[n].size / 2;
    dst = s->fi[n].buf + s->fi[n].size;
    break;
  case 1:
    dst = s->fi[n].buf;
    break;
  }
  len = s->fi[n].loop_rest;
  skip = 0;
  if (s->fi[n].align & 2) {
    skip = 2;
    s->fi[n].align -= 2;
  }
  memcpy(dst + len, s->fi[n].src + skip, s->fi[n].played);
  len = s->fi[n].size / 2;
  s->fi[n].played = s->fi[n].pos;
  sndStreamARAMUpdate(s->fi[n].id, off, len, 0, 0);
  s->busy = 0;
}

long Stream_silence_set(STREAM *s, long i) {
  ulong off;
  memset(s->fi[i].buf, 0, 0x3E820);
  off = 0;
  if (s->fi[i].state == 0) {
    off = s->fi[i].size / 2;
  }
  sndStreamARAMUpdate(s->fi[i].id, off, s->fi[i].size / 2, 0, 0);
  return 1;
}

long Stream_setup(char *name, STREAM *s) {
  DVDFileInfo fi __attribute__((aligned(32)));
  ulong hdr[8] __attribute__((aligned(32)));
  long ret;
  ulong len;

  ret = DVDOpen(name, &fi);
  if (ret == 0) {
    DEBUG_PRINT("cannot open %s\n", name);
    return 0;
  }
  DEBUG_PRINT("%08x %08x %08x %08x\n", s->fi[0].buf, s->fi[0].src, s->fi[1].buf, s->fi[1].src);
  ret = Dvd_read(&fi, hdr, 0x20, 0, 0);
  if (ret < 0) {
    return 0;
  }
  len = fi.length;
  DVDClose(&fi);
  hdr[0] = Swap32(hdr[0]);
  hdr[1] = Swap32(hdr[1]);
  hdr[2] = Swap32(hdr[2]);
  hdr[3] = Swap32(hdr[3]);
  hdr[4] = Swap32(hdr[4]);
  hdr[5] = Swap32(hdr[5]);
  if (hdr[0] == 0) {
    s->fi[0].end_ofs = len;
    s->fi[1].end_ofs = 0;
    s->stereo = 0;
  } else {
    s->fi[0].end_ofs = (len - 0x20) / 2 + 0x20;
    s->fi[1].end_ofs = len;
    s->stereo = 1;
  }
  s->fi[0].len = hdr[2];
  s->fi[1].len = hdr[4];
  s->fi[0].size = hdr[2] / 2;
  s->fi[1].size = hdr[4] / 2;
  s->fi[0].pos = 0;
  s->fi[1].pos = 0;
  s->fi[0].played = 0;
  s->fi[1].played = 0;
  s->fi[0].unk9C = hdr[3];
  s->fi[1].unk9C = hdr[5];
  DEBUG_PRINT("%d %d %d %d\n", s->fi[0].len, s->fi[0].size, s->fi[0].end_ofs, s->fi[0].unk9C);
  DEBUG_PRINT("%s rest = %d\n", s, s->fi[0].size - (s->fi[0].end_ofs - s->fi[0].unk9C - 0x20));
  DEBUG_PRINT("%d %d %d %d\n", s->fi[1].len, s->fi[1].size, s->fi[1].end_ofs, s->fi[1].unk9C);
  memset(s->fi[0].buf, 0, s->fi[0].len);
  memset(s->fi[1].buf, 0, s->fi[1].len);
  memset(s->fi[0].src, 0, s->fi[0].size);
  memset(s->fi[1].src, 0, s->fi[1].size);
  sndStreamAllocLength(32000, 0);
  DEBUG_PRINT("len = %d\n", s->fi[0].len);
  s->fi[0].id = sndStreamAllocEx(0xFF, s->fi[0].buf, s->fi[0].len / 2, 32000, 0x7F, 0x40, 0x40, 0, 0, 0, 0x30000,
                                 Stream_update_l, (ulong)s, 0);
  DEBUG_PRINT("id = %d\n", s->fi[0].id);
  (s->fi[0].id != -1) ? (void)0 : __assert(Stream_file_str, 0x45A, Stream_ast_id0);
  sndStreamFrq(s->fi[0].id, 32000);
  s->fi[0].top_ofs = 0x20;
  if (s->stereo == 1) {
    s->fi[1].id = sndStreamAllocEx(0xFF, s->fi[1].buf, s->fi[1].len / 2, 32000, 0x7F, 0x40, 0x40, 0, 0, 0, 0x30000,
                                   Stream_update_r, (ulong)s, 0);
    DEBUG_PRINT("id = %d\n", s->fi[1].id);
    (s->fi[1].id != -1) ? (void)0 : __assert(Stream_file_str, 0x461, Stream_ast_id1);
    sndStreamFrq(s->fi[1].id, 32000);
    s->fi[1].top_ofs = s->fi[0].end_ofs;
  }
  return 1;
}

long Stream_loop_set(STREAM *s, char *name) {
  s->loop_flg = 1;
  if (strcmp(name, Stream_str_main18) == 0) {
    s->loop_flg = 0;
    return 1;
  }
  if (strcmp(name, Stream_str_main21) == 0) {
    s->loop_flg = 0;
    return 1;
  }
  if (strcmp(name, Stream_str_main26) == 0) {
    s->loop_flg = 0;
    return 1;
  }
  if (strcmp(name, Stream_str_main30) == 0) {
    s->loop_flg = 0;
    return 1;
  }
  return 1;
}

char Stream_path_fmt[] = "sound/BGM/%s.dat";

char Stream_file_str[] = "stream_pcm.c";

char Stream_ast_str_id0[] = "str->fi[0].id!=SND_ID_ERROR";

char Stream_ast_result[] = "result == TRUE";

char Stream_ast_result_ns[] = "result==TRUE";

char Stream_ast_id0[] = "s->fi[0].id != SND_ID_ERROR";

char Stream_ast_id1[] = "s->fi[1].id != SND_ID_ERROR";

char Stream_str_main18[] = "main18";

char Stream_str_main21[] = "main21";

char Stream_str_main26[] = "main26";

char Stream_str_main30[] = "main30";
