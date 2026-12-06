#ifndef SCREENS_H
#define SCREENS_H

#include "types.h"

struct CONFIG_DATA;

extern long Config_game_flg;
extern long Title_reset_flg;
extern long Osp_off_flg;

extern long Ending_save_flg;

/* bopening.c */
void Bop_task(void);

/* config.c */
void Config_game(void);
void Config_title(void);
void Config_data_set(struct CONFIG_DATA *pC, uchar Key_idx, short Sound_mode, uchar Bgm, uchar Se, uchar Flg,
                     uchar Option_flg);
void Config_data_get(struct CONFIG_DATA *pC);

/* diedemo.c */
void Die_demo(void);

/* dol/boot_title.c */
void Boot_title(void);

/* ending.c */
void Ending(void);

/* opening.c */
void Opening_task(void);

/* result.c */
void Result_main(void);

/* select.c */
void Sel_main(void);

/* title.c */
void Title(void);
void Title_demo_disp(void);
void Title_game_init(void);

#endif
