#include "state.h"

#include "lobj.h"
#include "pobj.h"
#include "tev.h"
#include "texp.h"
#include "util.h"
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>

static GXColor dark_matter = { 0x00, 0x00, 0x00, 0xFF };

static u8 state_line_width;
static int state_line_tex_offsets;
static u8 state_point_size;
static int state_point_tex_offsets;
static int state_cull_mode;
static int state_blend_type;
static int state_src_factor;
static int state_dst_factor;
static int state_logic_op;
static u8 state_z_enable;
static int state_z_func;
static u8 state_z_update;
static int state_alpha_comp0;
static u8 state_alpha_ref0;
static int state_alpha_op;
static int state_alpha_comp1;
static u8 state_alpha_ref1;
static u8 state_color_update;
static u8 state_alpha_update;
static u8 state_enable_dst_alpha;
static u8 state_dst_alpha;
static u8 state_before_tex;
static u8 state_dither;

static struct matstate_t {
  GXColor ambient;
  GXColor diffuse;
  GXColor specular;
  u8 alpha;
  f32 shininess;
} matstate;

HSD_Chan HSD_State_80405A38 = {
  NULL, GX_COLOR1, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF },
  GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPEC, NULL
};

HSD_Chan HSD_State_80405A38_30 = {
  NULL, GX_COLOR0, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF },
  GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT, NULL
};

HSD_Chan HSD_State_80405A38_60 = {
  NULL, GX_ALPHA0, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
  GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT, NULL
};

HSD_Chan HSD_State_80405A38_90 = {
  NULL, GX_ALPHA0, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
  GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT, NULL
};

HSD_Chan HSD_State_80405A38_C0 = {
  NULL, GX_COLOR0, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF },
  GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE, NULL
};

HSD_Chan HSD_State_80405A38_F0 = {
  NULL, GX_ALPHA0, 0, { 0, 0, 0, 0 }, { 0x00, 0x00, 0x00, 0xFF },
  GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE, NULL
};

struct invalidate_funcs_t {
  int mask;
  void (*func)(void);
} invalidate_funcs[] = {
  { HSD_STATE_PRIMITIVE, _HSD_StateInvalidatePrimitive },
  { HSD_STATE_VTX_ATTR, _HSD_StateInvalidateVtxAttr },
  { HSD_STATE_COLOR_CHANNEL, _HSD_StateInvalidateColorChannel },
  { HSD_STATE_TEV_STAGE, _HSD_StateInvalidateTevStage },
  { HSD_STATE_TEV_REGISTER, _HSD_StateInvalidateTevRegister },
  { HSD_STATE_TEX_COORD_GEN, _HSD_StateInvalidateTexCoordGen },
  { HSD_STATE_RENDER_MODE, _HSD_StateInvalidateRenderMode },
  { HSD_STATE_NONE }
};

void HSD_SetupChannelMode(u32 rendermode) {
  HSD_LObj* lobj;
  u32 diffuse_mode;
  u32 alpha_mode;
  int specular;
  int alpha_chan;
  u8 alpha;
  int i;
  int max;

  specular = 0;
  alpha_chan = 0;
  diffuse_mode = rendermode & 3;
  if (diffuse_mode == 0) {
    diffuse_mode = 1;
  }
  alpha_mode = rendermode & 0x6000;
  if (alpha_mode == 0) {
    alpha_mode = diffuse_mode << 13;
  }
  if (rendermode & 8) {
    HSD_State_80405A38.light_mask = HSD_LObjGetLightMaskAlpha();
    HSD_SetupChannel(&HSD_State_80405A38);
    specular = 1;
    max = HSD_LObjGetLightMaskSpecular();
    for (i = 0; i < max; i++) {
      lobj = HSD_LObjGetActiveByIndex(i);
      if (lobj != NULL) {
        HSD_LObjSetup(lobj, lobj->color, matstate.shininess);
      }
    }
  }
  if (rendermode & 4) {
    lobj = HSD_LObjGetActiveByID(0x100);
    if (lobj != NULL && (lobj->flags & 4)) {
      HSD_MulColor(&matstate.ambient, &lobj->color, &HSD_State_80405A38_30.amb_color);
    } else {
      HSD_State_80405A38_30.amb_color = dark_matter;
    }
    HSD_State_80405A38_30.mat_src = (diffuse_mode >> 1) & 1;
    HSD_State_80405A38_30.light_mask = HSD_LObjGetLightMaskDiffuse();
    HSD_SetupChannel(&HSD_State_80405A38_30);
    if (alpha_mode & 0x4000) {
      HSD_State_80405A38_60.chan = GX_ALPHA1;
      alpha_chan = 1;
      HSD_SetupChannel(&HSD_State_80405A38_90);
    } else {
      HSD_State_80405A38_60.chan = GX_ALPHA0;
    }
    HSD_State_80405A38_60.light_mask = HSD_LObjGetLightMaskAttnFunc();
    if (lobj != NULL && (lobj->flags & 0x10)) {
      alpha = lobj->color.a;
    } else {
      alpha = 0;
    }
    if (HSD_State_80405A38_60.light_mask != 0) {
      HSD_State_80405A38_60.enable = GX_ENABLE;
      HSD_State_80405A38_60.mat_color.a = 0xFF;
      HSD_State_80405A38_60.amb_color.a = alpha;
    } else {
      HSD_State_80405A38_60.enable = GX_DISABLE;
      HSD_State_80405A38_60.mat_color.a = alpha;
    }
    HSD_SetupChannel(&HSD_State_80405A38_60);
  } else {
    HSD_State_80405A38_C0.mat_src = (diffuse_mode >> 1) & 1;
    HSD_SetupChannel(&HSD_State_80405A38_C0);
    HSD_State_80405A38_F0.mat_src = (alpha_mode >> 14) & 1;
    HSD_SetupChannel(&HSD_State_80405A38_F0);
  }
  if (specular) {
    if (!alpha_chan) {
      HSD_DisableChannel(GX_ALPHA1);
    }
    HSD_StateSetNumChans(2);
  } else if (alpha_chan) {
    HSD_DisableChannel(GX_COLOR1);
    HSD_StateSetNumChans(2);
  } else {
    HSD_DisableChannel(GX_COLOR1A1);
    HSD_StateSetNumChans(1);
  }
}

static void setupTevMode_last(void) {
  if (!HSD_StateGetNumTevStages()) {
    HSD_TevDesc tevdesc;
    tevdesc.flags = 0;
    tevdesc.stage = HSD_StateAssignTev();
    tevdesc.coord = 0xFF;
    tevdesc.map = GX_TEXMAP_NULL;
    tevdesc.color = GX_COLOR0A0;
    tevdesc.u.tevop.tevmode = GX_PASSCLR;
    HSD_SetupTevStage(&tevdesc);
  }
}

void HSD_SetupRenderMode(u32 rendermode) {
  u8 z_update;
  int blend;

  setupTevMode_last();
  HSD_StateSetColorUpdate(1);
  HSD_StateSetAlphaUpdate(0);
  HSD_StateSetDstAlpha(0, 0);
  if (rendermode & 0x40000000) {
    blend = 1;
  } else {
    blend = 0;
  }
  HSD_StateSetBlendMode(blend, 4, 5, 15);
  z_update = (rendermode & 0x20000000) ? GX_FALSE : GX_TRUE;
  HSD_StateSetZMode(1, (rendermode & 0x08000000) ? 7 : 3, z_update);
  if (!(rendermode & 0x20000000) && (rendermode & 0x40000000)) {
    HSD_StateSetZCompLoc(0);
    HSD_StateSetAlphaCompare(4, 0, 0, 4, 0);
  } else {
    HSD_StateSetZCompLoc(1);
    HSD_StateSetAlphaCompare(7, 0, 0, 7, 0);
  }
  HSD_StateSetDither(0);
  HSD_SetTevRegAll();
  HSD_StateSetNumTevStages();
  HSD_StateSetNumTexGens();
  HSD_SetupChannelMode(rendermode);
}

void HSD_StateSetLineWidth(u8 width, int tex_offsets) {
  if (state_line_width != width || state_line_tex_offsets != tex_offsets) {
    GXSetLineWidth(width, tex_offsets);
    state_line_width = width;
    state_line_tex_offsets = tex_offsets;
  }
}

void HSD_StateSetCullMode(int mode) {
  if (state_cull_mode != mode) {
    GXSetCullMode(mode);
    state_cull_mode = mode;
  }
}

void HSD_StateSetBlendMode(int type, int src_factor, int dst_factor, int op) {
  if (state_blend_type != type || state_src_factor != src_factor ||
      state_dst_factor != dst_factor || state_logic_op != op) {
    GXSetBlendMode(type, src_factor, dst_factor, op);
    state_blend_type = type;
    state_src_factor = src_factor;
    state_dst_factor = dst_factor;
    state_logic_op = op;
  }
}

void HSD_StateSetZMode(int enable, int func, int update) {
  u8 z_enable = enable ? GX_TRUE : GX_FALSE;
  u8 z_update = update ? GX_TRUE : GX_FALSE;

  if (state_z_enable != z_enable || state_z_func != func || state_z_update != z_update) {
    GXSetZMode(z_enable, func, z_update);
    state_z_enable = z_enable;
    state_z_func = func;
    state_z_update = z_update;
  }
}

void HSD_StateSetPointSize(u8 size, int tex_offsets) {
  if (state_point_size != size || state_point_tex_offsets != tex_offsets) {
    GXSetPointSize(size, tex_offsets);
    state_point_size = size;
    state_point_tex_offsets = tex_offsets;
  }
}

void HSD_StateSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1) {
  if (state_alpha_comp0 != comp0 || state_alpha_ref0 != ref0 ||
      state_alpha_op != op || state_alpha_comp1 != comp1 ||
      state_alpha_ref1 != ref1) {
    GXSetAlphaCompare(comp0, ref0, op, comp1, ref1);
    state_alpha_comp0 = comp0;
    state_alpha_ref0 = ref0;
    state_alpha_op = op;
    state_alpha_comp1 = comp1;
    state_alpha_ref1 = ref1;
  }
}

void HSD_StateSetColorUpdate(int enable) {
  u8 value = enable ? GX_TRUE : GX_FALSE;

  if (state_color_update != value) {
    GXSetColorUpdate(value);
    state_color_update = value;
  }
}

void HSD_StateSetAlphaUpdate(int enable) {
  u8 value = enable ? GX_TRUE : GX_FALSE;

  if (state_alpha_update != value) {
    GXSetAlphaUpdate(value);
    state_alpha_update = value;
  }
}

void HSD_StateSetDstAlpha(int enable, u8 alpha) {
  u8 value = enable ? GX_TRUE : GX_FALSE;

  if (state_enable_dst_alpha != value || state_dst_alpha != alpha) {
    GXSetDstAlpha(value, alpha);
    state_enable_dst_alpha = value;
    state_dst_alpha = alpha;
  }
}

void HSD_StateSetZCompLoc(int before_tex) {
  u8 value = before_tex ? GX_TRUE : GX_FALSE;

  if (state_before_tex != value) {
    GXSetZCompLoc(value);
    state_before_tex = value;
  }
}

void HSD_StateSetDither(int dither) {
  u8 value = dither ? GX_TRUE : GX_FALSE;

  if (state_dither != value) {
    GXSetDither(value);
    state_dither = value;
  }
}

void _HSD_StateInvalidatePrimitive(void) {
  state_point_size = 0;
  state_cull_mode = -1;
  state_line_width = -1;
}

void _HSD_StateInvalidateVtxAttr(void) {
  HSD_ClearVtxDesc();
}

void _HSD_StateInvalidateRenderMode(void) {
  state_blend_type = -1;
  state_src_factor = -1;
  state_dst_factor = -1;
  state_logic_op = -1;
  state_z_enable = -1;
  state_z_func = -1;
  state_z_update = -1;
  state_alpha_comp0 = -1;
  state_alpha_ref0 = 0;
  state_alpha_op = -1;
  state_alpha_comp1 = -1;
  state_alpha_ref1 = 0;
  state_color_update = -1;
  state_alpha_update = -1;
  state_enable_dst_alpha = -1;
  state_dst_alpha = 0;
  state_before_tex = -1;
  state_dither = -1;
}

void HSD_StateInvalidate(int mask) {
  int i;

  for (i = 0; invalidate_funcs[i].mask != HSD_STATE_NONE; i++) {
    if (mask & invalidate_funcs[i].mask) {
      invalidate_funcs[i].func();
    }
  }
}
