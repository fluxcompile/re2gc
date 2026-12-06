#ifndef SUB_H
#define SUB_H

#include "re2.h"

/* file_load.c */
long Adt_load(char *pName, void *pBuf, ulong Mode);
long Adt_load_ofs(char *pName, void *pBuf, ulong Ofs, ulong Mode);
long Adt_unpack_mem(void *pSrc, void *pDst);

/* gc_stub.c */
void func_34000(void);
long Vloop_get(void);
void Pause_ok_set(long a);
long Pause_ok_get(void);
long Bg_mode_get(void);
void func_34050(void);
long Tick_get(void);
long Dvd_part_read();
long Bg_read_err_ck(void);
void func_341F8(void);
long Play_time_ctr(long a);
void func_3424C(void);
long Next_wait_ck(void);
long Sound_mode_set(long Mode);
void Config_chg_hook(void);
void Rumble_clear_hook();
long func_342E4(void);
void func_342EC(void);
void CompM(MATRIX *m0, MATRIX *m1, MATRIX *m2);

/* sub.c */
void Vram_clr(long a, long b, long c, long d);
void Memcpy(void *pDst, void *pSrc, ulong Size);
void Mem_copy(void *pDst, void *pSrc, ulong Size);
void Memclr(ulong *p, long n);
void Mapping_tim(void *pTim);
ulong Mapping_tmd(long Mode, ulong pTmd, ulong Tpage, ulong Clut);
void Set_view(long *pVp, long *pVr);
void Set_light(long *pPos);
void Flg_on(ulong *p, ulong x);
void Flg_off(ulong *p, ulong x);
ulong Flg_ck(ulong *p, ulong x);
void Rot_vector(short dir, SVECTOR *p, SVECTOR *q);
void Rot_vector_super(short dir, MATRIX *pM, SVECTOR *p, SVECTOR *q);
void Rot_add_matrix(long *pPos, short *pDir, MATRIX *pM, SVECTOR *Add_dir);
void Set_front_pos(ENEMY_WORK *pEm);
ulong Room_id_get(ulong Cut_flg);

#endif
