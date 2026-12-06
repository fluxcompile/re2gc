#ifndef VA_ARGS_H
#define VA_ARGS_H

typedef struct {
  char gpr;
  char fpr;
  char reserved[2];
  char *input_arg_area;
  char *reg_save_area;
} va_list[1];

#define va_start(ap, fmt) ((void)fmt, __builtin_va_info(&ap))
#define va_arg(ap, type) (*(type *)__va_arg(ap, _var_arg_typeof(type)))

void *__va_arg(va_list v_list, unsigned char type);

#endif
