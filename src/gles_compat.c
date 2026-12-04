/* gles_compat.c - implementation of the GL1 -> GLES2 shim (see gles_compat.h). */
#define GC_IMPL
#include "gles_compat.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- state the fixed-function pipeline kept for us ------------------------------------------ */
enum { A_POS = 0, A_UV = 1, A_COL = 2 };
typedef struct { GLint size; GLenum type; GLsizei stride; const void *ptr; int on; } Arr;

static float g_proj[16], g_mv[16];        /* the two matrices the engine loads */
static float *g_cur;                      /* which one glLoadMatrix* targets */
static Arr g_pos, g_col, g_tex;
static float g_const_col[4] = {1, 1, 1, 1};  /* glColor4ub when the color array is off */
static int g_tex2d = 1, g_atest = 0;      /* texture-enable, alpha-test */
static float g_aref = 0.0f;

static GLuint g_prog, g_uMVP, g_uTex, g_uUseTex, g_uAtest, g_uAref;

static void ident(float *m) { memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1; }
/* column-major 4x4 multiply: out = a * b */
static void mul(float *o, const float *a, const float *b)
{
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a[k * 4 + row] * b[c * 4 + k];
            r[c * 4 + row] = s;
        }
    memcpy(o, r, 64);
}

static GLuint compile(GLenum t, const char *src)
{
    GLuint s = glCreateShader(t); glShaderSource(s, 1, &src, NULL); glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(s, 512, NULL, log); fprintf(stderr, "gles_compat shader: %s\n", log); }
    return s;
}

void gc_compat_init(void)
{
    static const char *vs =
        "uniform mat4 uMVP;\n"
        "attribute vec4 aPos; attribute vec2 aUV; attribute vec4 aCol;\n"
        "varying vec2 vUV; varying vec4 vCol;\n"
        "void main(){ gl_Position = uMVP * vec4(aPos.xyz, 1.0); vUV = aUV; vCol = aCol; }\n";
    static const char *fs =
        "precision mediump float;\n"
        "uniform sampler2D uTex; uniform int uUseTex; uniform int uAtest; uniform float uAref;\n"
        "varying vec2 vUV; varying vec4 vCol;\n"
        "void main(){\n"
        "  vec4 c = vCol;\n"
        "  if (uUseTex == 1) c *= texture2D(uTex, vUV);\n"
        "  if (uAtest == 1 && c.a < uAref) discard;\n"
        "  gl_FragColor = c;\n"
        "}\n";
    g_prog = glCreateProgram();
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    glAttachShader(g_prog, v); glAttachShader(g_prog, f);
    glBindAttribLocation(g_prog, A_POS, "aPos");
    glBindAttribLocation(g_prog, A_UV,  "aUV");
    glBindAttribLocation(g_prog, A_COL, "aCol");
    glLinkProgram(g_prog);
    GLint ok = 0; glGetProgramiv(g_prog, GL_LINK_STATUS, &ok);
    if (!ok) { char log[512]; glGetProgramInfoLog(g_prog, 512, NULL, log); fprintf(stderr, "gles_compat link: %s\n", log); }
    g_uMVP = glGetUniformLocation(g_prog, "uMVP");
    g_uTex = glGetUniformLocation(g_prog, "uTex");
    g_uUseTex = glGetUniformLocation(g_prog, "uUseTex");
    g_uAtest = glGetUniformLocation(g_prog, "uAtest");
    g_uAref = glGetUniformLocation(g_prog, "uAref");
    ident(g_proj); ident(g_mv); g_cur = g_mv;
    glUseProgram(g_prog); glUniform1i(g_uTex, 0);
}

void gc_MatrixMode(GLenum mode) { g_cur = (mode == GL_PROJECTION) ? g_proj : g_mv; }
void gc_LoadMatrixf(const GLfloat *m) { if (g_cur) memcpy(g_cur, m, 64); }
void gc_LoadIdentity(void) { if (g_cur) ident(g_cur); }

void gc_EnableClientState(GLenum cap)
{
    if (cap == GL_VERTEX_ARRAY) g_pos.on = 1;
    else if (cap == GL_COLOR_ARRAY) g_col.on = 1;
    else if (cap == GL_TEXTURE_COORD_ARRAY) g_tex.on = 1;
}
void gc_DisableClientState(GLenum cap)
{
    if (cap == GL_VERTEX_ARRAY) g_pos.on = 0;
    else if (cap == GL_COLOR_ARRAY) g_col.on = 0;
    else if (cap == GL_TEXTURE_COORD_ARRAY) g_tex.on = 0;
}
void gc_VertexPointer(GLint s, GLenum t, GLsizei st, const void *p)   { g_pos.size = s; g_pos.type = t; g_pos.stride = st; g_pos.ptr = p; }
void gc_ColorPointer(GLint s, GLenum t, GLsizei st, const void *p)    { g_col.size = s; g_col.type = t; g_col.stride = st; g_col.ptr = p; }
void gc_TexCoordPointer(GLint s, GLenum t, GLsizei st, const void *p) { g_tex.size = s; g_tex.type = t; g_tex.stride = st; g_tex.ptr = p; }

void gc_Color4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a)
{ g_const_col[0] = r / 255.0f; g_const_col[1] = g / 255.0f; g_const_col[2] = b / 255.0f; g_const_col[3] = a / 255.0f; }

void gc_Enable(GLenum cap)
{
    if (cap == GL_TEXTURE_2D) { g_tex2d = 1; return; }
    if (cap == GL_ALPHA_TEST) { g_atest = 1; return; }
    glEnable(cap);                                  /* BLEND, DEPTH_TEST, CULL_FACE ... are valid ES2 */
}
void gc_Disable(GLenum cap)
{
    if (cap == GL_TEXTURE_2D) { g_tex2d = 0; return; }
    if (cap == GL_ALPHA_TEST) { g_atest = 0; return; }
    glDisable(cap);
}
void gc_AlphaFunc(GLenum func, GLfloat ref) { (void)func; g_aref = ref; }

static void gc_begin_draw(void)
{
    glUseProgram(g_prog);
    float mvp[16]; mul(mvp, g_proj, g_mv);
    glUniformMatrix4fv(g_uMVP, 1, GL_FALSE, mvp);
    glUniform1i(g_uUseTex, g_tex2d ? 1 : 0);
    glUniform1i(g_uAtest, g_atest ? 1 : 0);
    glUniform1f(g_uAref, g_aref);

    glEnableVertexAttribArray(A_POS);
    glVertexAttribPointer(A_POS, g_pos.size, g_pos.type, GL_FALSE, g_pos.stride, g_pos.ptr);

    if (g_tex.on) { glEnableVertexAttribArray(A_UV); glVertexAttribPointer(A_UV, g_tex.size, g_tex.type, GL_FALSE, g_tex.stride, g_tex.ptr); }
    else { glDisableVertexAttribArray(A_UV); glVertexAttrib2f(A_UV, 0, 0); }

    if (g_col.on) { glEnableVertexAttribArray(A_COL); glVertexAttribPointer(A_COL, g_col.size, g_col.type, GL_TRUE, g_col.stride, g_col.ptr); }
    else { glDisableVertexAttribArray(A_COL); glVertexAttrib4fv(A_COL, g_const_col); }
}

void gc_DrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices)
{ gc_begin_draw(); glDrawElements(mode, count, type, indices); }
void gc_DrawArrays(GLenum mode, GLint first, GLsizei count)
{ gc_begin_draw(); glDrawArrays(mode, first, count); }
