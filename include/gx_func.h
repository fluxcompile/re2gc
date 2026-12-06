#ifndef GX_FUNC_H
#define GX_FUNC_H

#include "gx_types.h"


extern char GXNtsc240Ds[];
extern GXRenderModeObj GXNtsc480Int;
extern GXRenderModeObj GXNtsc480IntAa;
extern GXRenderModeObj GXNtsc480IntDf;

void C_MTXLookAt(Mtx m, Vec *camPos, Vec *camUp, Vec *target);
void C_MTXOrtho(Mtx44 m, float t, float b, float l, float r, float n, float f);
void C_MTXPerspective(Mtx44 m, float fovy, float aspect, float n, float f);
void GXBegin(long type, long fmt, u16 n);
void GXClearVtxDesc();
void GXCopyTex(void *dest, GXBool clear);
void GXFlush(void);
void GXGetProjectionv(f32 *pm);
void GXGetScissor(u32 *left, u32 *top, u32 *wd, u32 *ht);
ulong GXGetTexBufferSize(u16 w, u16 h, ulong fmt, GXBool mipmap, u8 max_lod);
void GXGetViewportv(f32 *vp);
void GXInit(void *pFifo, ulong Size);
void GXInitLightAttn(void *pLt, float a0, float a1, float a2, float k0, float k1, float k2);
void GXInitLightColor();
void GXInitLightPos(void *obj, float x, float y, float z);
void GXInitTexObj(GXTexObj *obj, void *image, u16 w, u16 h, long fmt, long wrap_s, long wrap_t, GXBool mipmap);
void GXInitTexObjCI(GXTexObj *obj, void *image, u16 w, u16 h, long fmt, long wrap_s, long wrap_t, GXBool mipmap,
                    u32 tlut_name);
void GXInitTexObjLOD(void *obj, long min_filt, long mag_filt, f32 min_lod, f32 max_lod, f32 lod_bias,
                     GXBool bias_clamp, GXBool edge_lod, long max_aniso);
void GXInitTlutObj(GXTlutObj *obj, void *lut, long fmt, u16 n);
void GXInvalidateTexAll();
void GXInvalidateVtxCache();
void GXLoadLightObjImm();
void GXLoadNrmMtxImm();
void GXLoadPosMtxImm(Mtx mtx, u32 id);
void GXLoadTexMtxImm();
void GXLoadTexObj(GXTexObj *obj, long id);
void GXLoadTlut(GXTlutObj *obj, u32 name);
void GXPixModeSync(void);
void GXProject(f32 x, f32 y, f32 z, Mtx mtx, f32 *pm, f32 *vp, f32 *sx, f32 *sy, f32 *sz);
void GXSetAlphaCompare(long comp0, u8 ref0, long op, long comp1, u8 ref1);
void GXSetAlphaUpdate(GXBool enable);
void GXSetArray(long attr, void *base, u8 stride);
void GXSetBlendMode(long type, long src, long dst, long op);
void GXSetChanAmbColor(long chan, GXColor color);
void GXSetChanCtrl(long chan, GXBool enable, long amb_src, long mat_src, u32 light_mask, long diff_fn, long attn_fn);
void GXSetChanMatColor(long chan, GXColor color);
void GXSetColorUpdate(GXBool enable);
void GXSetCopyFilter(uchar aa, uchar sample_pattern[12][2], uchar vf, uchar vfilter[7]);
void GXSetCullMode(long mode);
void GXSetCurrentMtx(u32 id);
void GXSetLineWidth(u8 width, long offsets);
void GXSetNumChans(u8 n);
void GXSetNumTevStages(u8 n);
void GXSetNumTexGens(u8 n);
void GXSetPointSize(u8 size, long offsets);
void GXSetProjection(Mtx44 m, long type);
void GXSetScissor(u32 left, u32 top, u32 wd, u32 ht);
void GXSetTevAlphaIn(long stage, long a, long b, long c, long d);
void GXSetTevAlphaOp(long stage, long op, long bias, long scale, GXBool clamp, long out_reg);
void GXSetTevColor(long id, GXColor color);
void GXSetTevColorIn(long stage, long a, long b, long c, long d);
void GXSetTevColorOp(long stage, long op, long bias, long scale, GXBool clamp, long out_reg);
void GXSetTevDirect(long stage);
void GXSetTevOp(long id, long mode);
void GXSetTevOrder(long stage, long coord, long map, long color);
void GXSetTevSwapMode(long stage, long ras_sel, long tex_sel);
void GXSetTevSwapModeTable(long table, long r, long g, long b, long a);
void GXSetTexCoordGen2(long dst, long func, long src, u32 mtx, GXBool normalize, u32 pt_mtx);
void GXSetTexCopyDst(u16 w, u16 h, long fmt, GXBool mipmap);
void GXSetTexCopySrc(u16 left, u16 top, u16 w, u16 h);
void GXSetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz);
void GXSetViewportJitter(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz, u32 field);
void GXSetVtxAttrFmt(long fmt, long attr, long cnt, long type, u8 frac);
void GXSetVtxDesc(long attr, long type);
void GXSetZCompLoc(GXBool before_tex);
void GXSetZMode(GXBool compare, long func, GXBool update);
void MTXRotRad(Mtx m, char axis, float rad);
void PSMTXCopy(void *a, void *b);
void PSMTXIdentity(void *m);
void PSMTXInverse();
void PSMTXMultVecSR();
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z);
void PSMTXTrans(Mtx m, float x, float y, float z);
void PSMTXTranspose();
void PSVECAdd();
float PSVECDistance(Vec *a, Vec *b);
float PSVECMag(Vec *v);
void PSVECScale();

#endif
