#ifndef MAIN_H
#define MAIN_H

#include "re2.h"

typedef struct RECT8 {
  ulong Xy;
  ulong Wh;
} RECT8;

extern uchar BG_ADR[];
extern char Blood_clut;
extern uchar Config_data[];
extern char D_main_7E73;
extern char D_main_7E7F;
extern char Life_full_flg;
extern char D_room_7E85;
extern long Room_init_flg;
extern char Start_wep_no;
extern char All_wep_flg;
extern char Game_req_flg;
extern long Door_pass_flg;
extern long Fade_disp_cnt;
extern uchar Fade_mode[];
extern uchar Fade_rtn;
extern uchar Free_work_buf[];
extern MATRIX GsIDMATRIX;
extern ushort Gxt_clut_x;
extern ushort Gxt_clut_y;
extern ushort Gxt_pix_shift_tbl[];
extern ulong Gxt_tex_id;
extern char Hard_flg;
extern long Load_err;
extern long Mirror_draw_flg;
extern char Next_bg_flg;
extern ushort *pAtan_tbl;
extern uchar *pGxt_tlut_buf;
extern uchar Pl_data_buf[];
extern long Play_time;
extern uchar Rdt_read_flg;
extern char Sce_load_st;
extern long Sce_skip_flg;
extern long Set_door_flg;
extern long Set_room_st;
extern char Sys_task_list[];
extern char Us_flg;

extern long Bg_tex_mode;
extern char Bow_gas_flg;
extern MATRIX COLORMATRIX;
extern long Draw_wait;
extern uchar Fade_time[];
extern MATRIX GsMWSMATRIX;
extern MATRIX GsWSMATRIX;
extern MATRIX LIGHTMATRIX;
extern char Movie_rtn;

extern uchar Subtitle_y;

/* door.c */
void Door_main(void);
ulong Door_model_set(SCE_TASK *pSce);
void Door_snd_load(void);
void Door_key_ck(void);
void Door_draw(void);

/* game.c */
void Game_reset(void);
void Game_loop(void);
void func_1BC48(void);

/* main.c */
void Init_system(void);
void Bg_set_mode(ulong Mode, ulong Rgb);
void Bg_load(void);
void Fade_set(ushort A0, short Add, ulong Mask, ulong Pri);
void Fade_off(ulong No);
ulong Fade_status(ulong No);
void Game_state_clr(long Keep_option);
void Fade_adjust(ulong No, ulong Kido, ulong Rgb, RECT8 *Rect);

/* monitor.c */
void Init_scheduler(void);
void Scheduler(void);
void Task_execute(ulong Level, void (*pFunc)(void));
void Task_sleep(ulong Sleep_counter);
void Task_exit(void);
void Task_chain(void (*pFunc)(void));
void Task_suspend(ulong Level);
void Task_signal(ulong Level);
ushort Task_status(ulong Level);
void Load_error(char *pFile, long Line);

/* next.c */
void Next_main(void);

/* room.c */
void Set_room(void);
void Rdt_reloc(ROOM *pRdt);
void Set_stage(void);
void Replace_rdt(void);

/* trans.c */
void Shake_ck(void);
void Trans_work_clr(void);
void Draw_wait_add(long a);
void Draw_wait_set(long a);

#endif
