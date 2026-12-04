/* gles_compat.h - minimal OpenGL 1.x -> OpenGL ES 2.0 shim for the Audition 2 engine.
 *
 * The engine draws through a tiny, fully-batched subset of fixed-function GL (no glBegin/glEnd):
 * a matrix stack, client vertex/color/texcoord arrays, alpha test, texture enable/disable and a
 * constant color. ES2 (what ANGLE exposes on UWP/Windows, and Mesa on Linux) has none of that, so
 * this header redirects those calls to a single generic shader. Everything else the engine uses
 * (textures, blending, depth, cull, viewport, clear, readpixels) is already valid ES2 and passes
 * straight through.
 *
 * Build the engine with -DA2_GLES to use this instead of desktop GL. The implementation lives in
 * gles_compat.c, which defines GC_IMPL so it sees the real ES2 names rather than these macros.
 */
#ifndef GLES_COMPAT_H
#define GLES_COMPAT_H

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

/* GL1 enums the engine names that ES2 does not define */
#ifndef GL_PROJECTION
#define GL_PROJECTION 0x1701
#define GL_MODELVIEW  0x1700
#endif
#ifndef GL_ALPHA_TEST
#define GL_ALPHA_TEST 0x0BC0
#endif
#ifndef GL_VERTEX_ARRAY
#define GL_VERTEX_ARRAY        0x8074
#define GL_COLOR_ARRAY         0x8076
#define GL_TEXTURE_COORD_ARRAY 0x8078
#endif
#ifndef GL_GREATER
#define GL_GREATER 0x0204
#endif
/* S3TC/DXT (ANGLE and Mesa expose these via EXT_texture_compression_s3tc) */
#ifndef GL_COMPRESSED_RGB_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGB_S3TC_DXT1_EXT  0x83F0
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif

void gc_compat_init(void);                       /* build the shader; call once after the ES2 context exists */

void gc_MatrixMode(GLenum mode);
void gc_LoadMatrixf(const GLfloat *m);
void gc_LoadIdentity(void);
void gc_EnableClientState(GLenum cap);
void gc_DisableClientState(GLenum cap);
void gc_VertexPointer(GLint size, GLenum type, GLsizei stride, const void *p);
void gc_ColorPointer(GLint size, GLenum type, GLsizei stride, const void *p);
void gc_TexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *p);
void gc_Color4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a);
void gc_Enable(GLenum cap);
void gc_Disable(GLenum cap);
void gc_AlphaFunc(GLenum func, GLfloat ref);
void gc_DrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices);
void gc_DrawArrays(GLenum mode, GLint first, GLsizei count);

#ifndef GC_IMPL   /* the engine sees these redirects; gles_compat.c does not */
#define glMatrixMode        gc_MatrixMode
#define glLoadMatrixf       gc_LoadMatrixf
#define glLoadIdentity      gc_LoadIdentity
#define glEnableClientState gc_EnableClientState
#define glDisableClientState gc_DisableClientState
#define glVertexPointer     gc_VertexPointer
#define glColorPointer      gc_ColorPointer
#define glTexCoordPointer   gc_TexCoordPointer
#define glColor4ub          gc_Color4ub
#define glEnable            gc_Enable
#define glDisable           gc_Disable
#define glAlphaFunc         gc_AlphaFunc
#define glDrawElements      gc_DrawElements
#define glDrawArrays        gc_DrawArrays
#endif

#endif /* GLES_COMPAT_H */
