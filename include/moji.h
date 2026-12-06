#ifndef MOJI_H
#define MOJI_H

#include "types.h"

extern long Esp_cut_no;
extern char Prop_tbl[174];

/* moji_sub.c */
void Prim_trans(void);
void Trans_pointer_set(void);
void Trans_work_init(void);

/* mojidisp.c */
long Print14(ulong x, ulong y, ulong c, ulong p, char *pPtr, ...);
void Moji_trans_main(void);
void Name_disp(long Pos_x, long Pos_y, ulong Attr, ulong Item_id);
void Moji_init(void);
void Moji_mode_init(void);
void Mess_print(ulong Pos_x, ulong Pos_y, uchar *pMess, ulong Attr);

#endif
