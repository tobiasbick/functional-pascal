// [Documentation](../../../docs/pascal/std/ui/gui/opengl.md)

// Draw a full-screen triangle into a private color attachment. CUI owns the
// current GL context and its function table. Never replace a live CUI window.
enum {
    FPAS_GL_OK,
    FPAS_GL_UNAVAILABLE,
    FPAS_GL_SHADER_ERROR,
    FPAS_GL_DRAW_ERROR,
    FPAS_GL_FRAMEBUFFER = 0x8D40,
    FPAS_GL_COLOR_ATTACHMENT = 0x8CE0,
    FPAS_GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    FPAS_GL_DITHER = 0x0BD0,
    FPAS_GL_PACK_ALIGNMENT = 0x0D05
};

typedef struct {
    void (CUI_GLAPI *GenFramebuffers)(GLsizei_, GLuint_ *);
    void (CUI_GLAPI *DeleteFramebuffers)(GLsizei_, const GLuint_ *);
    void (CUI_GLAPI *BindFramebuffer)(GLenum_, GLuint_);
    void (CUI_GLAPI *FramebufferTexture2D)(GLenum_, GLenum_, GLenum_, GLuint_, GLint_);
    GLenum_ (CUI_GLAPI *CheckFramebufferStatus)(GLenum_);
    void (CUI_GLAPI *DrawArrays)(GLenum_, GLint_, GLsizei_);
    void (CUI_GLAPI *ClearBufferfv)(GLenum_, GLint_, const GLfloat_ *);
    void (CUI_GLAPI *Uniform1f)(GLint_, GLfloat_);
    void (CUI_GLAPI *GetIntegerv)(GLenum_, GLint_ *);
    GLboolean_ (CUI_GLAPI *IsEnabled)(GLenum_);
    GLenum_ (CUI_GLAPI *GetError)(void);
} fpas_gl_extra;

static bool fpas_gl_load(fpas_gl_extra *api) {
#define FPAS_GL_LOAD(name) do { \
    void *entry = cui__plat_gl_proc("gl" #name); \
    if (!entry || sizeof api->name != sizeof entry) return false; \
    memcpy(&api->name, &entry, sizeof entry); \
} while (0)
    FPAS_GL_LOAD(GenFramebuffers);
    FPAS_GL_LOAD(DeleteFramebuffers);
    FPAS_GL_LOAD(BindFramebuffer);
    FPAS_GL_LOAD(FramebufferTexture2D);
    FPAS_GL_LOAD(CheckFramebufferStatus);
    FPAS_GL_LOAD(DrawArrays);
    FPAS_GL_LOAD(ClearBufferfv);
    FPAS_GL_LOAD(Uniform1f);
    FPAS_GL_LOAD(GetIntegerv);
    FPAS_GL_LOAD(IsEnabled);
    FPAS_GL_LOAD(GetError);
#undef FPAS_GL_LOAD
    return true;
}

static GLuint_ fpas_gl_compile(cui_gl_renderer *r, GLenum_ kind, const char *source,
                               GLint_ bytes, char *log, GLsizei_ capacity) {
    static const char header[] =
        "uniform vec2 resolution;\nuniform float seconds;\nout vec4 fpasColor;\n#line 1\n";
    static const char main_fn[] =
        "\nvoid main() { fpasColor = shade(gl_FragCoord.xy / resolution); }\n";
    const char *version = r->es ? "#version 300 es\nprecision highp float;\nprecision highp int;\n"
                                : "#version 330 core\n";
    bool fragment = kind == GL_FRAGMENT_SHADER_;
    const char *parts[] = { version, fragment ? header : "", source, fragment ? main_fn : "" };
    const GLint_ sizes[] = { -1, -1, bytes, -1 };
    GLuint_ shader = r->gl.CreateShader(kind);
    if (!shader) return 0;
    r->gl.ShaderSource(shader, 4, parts, sizes);
    r->gl.CompileShader(shader);
    GLint_ ok = 0;
    r->gl.GetShaderiv(shader, GL_COMPILE_STATUS_, &ok);
    if (ok) return shader;
    r->gl.GetShaderInfoLog(shader, capacity, NULL, log);
    r->gl.DeleteShader(shader);
    return 0;
}

static GLuint_ fpas_gl_program(cui_gl_renderer *r, const char *source, GLint_ bytes,
                               char *log, GLsizei_ capacity) {
    static const char vertex[] =
        "void main() {\n"
        "  vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);\n"
        "  gl_Position = vec4(p, 0.0, 1.0);\n"
        "}\n";
    GLuint_ vs = fpas_gl_compile(r, GL_VERTEX_SHADER_, vertex, sizeof vertex - 1, log, capacity);
    if (!vs) return 0;
    GLuint_ fs = fpas_gl_compile(r, GL_FRAGMENT_SHADER_, source, bytes, log, capacity);
    GLuint_ program = fs ? r->gl.CreateProgram() : 0;
    if (program) {
        r->gl.AttachShader(program, vs);
        r->gl.AttachShader(program, fs);
        r->gl.LinkProgram(program);
        GLint_ ok = 0;
        r->gl.GetProgramiv(program, GL_LINK_STATUS_, &ok);
        if (!ok) {
            r->gl.GetProgramInfoLog(program, capacity, NULL, log);
            r->gl.DeleteProgram(program);
            program = 0;
        }
    }
    if (fs) r->gl.DeleteShader(fs);
    r->gl.DeleteShader(vs);
    return program;
}

// Preserve the bindings and raster state that the shader pass changes. CUI
// never uses pixel buffers, row strides or skips for readback. Reject them
// rather than passing a short destination to a different pixel packing mode.
static bool fpas_gl_draw(cui__gl_fns *gl, const fpas_gl_extra *ext, GLuint_ program,
                         int width, int height, float seconds, uint8_t *rgba, size_t bytes) {
    const GLenum_ zero_pack[] = {
        0x88ED /* PIXEL_PACK_BUFFER_BINDING */, 0x88EF /* PIXEL_UNPACK_BUFFER_BINDING */,
        0x0D02 /* PACK_ROW_LENGTH */, 0x0D03 /* PACK_SKIP_ROWS */, 0x0D04 /* PACK_SKIP_PIXELS */
    };
    for (size_t i = 0; i < sizeof zero_pack / sizeof zero_pack[0]; i++) {
        GLint_ value = 0;
        ext->GetIntegerv(zero_pack[i], &value);
        if (value) return false;
    }
    GLint_ viewport[4] = {0}, texture = 0, draw = 0, read = 0, vao = 0, active = 0, pack = 0;
    ext->GetIntegerv(0x0BA2 /* VIEWPORT */, viewport);
    ext->GetIntegerv(0x8069 /* TEXTURE_BINDING_2D */, &texture);
    ext->GetIntegerv(0x8CA6 /* DRAW_FRAMEBUFFER_BINDING */, &draw);
    ext->GetIntegerv(0x8CAA /* READ_FRAMEBUFFER_BINDING */, &read);
    ext->GetIntegerv(0x85B5 /* VERTEX_ARRAY_BINDING */, &vao);
    ext->GetIntegerv(0x8B8D /* CURRENT_PROGRAM */, &active);
    ext->GetIntegerv(FPAS_GL_PACK_ALIGNMENT, &pack);
    const GLenum_ flags[] = { GL_BLEND_, GL_SCISSOR_TEST_, GL_CULL_FACE_, FPAS_GL_DITHER };
    GLboolean_ enabled[CUI_COUNTOF(flags)];
    for (int i = 0; i < CUI_COUNTOF(flags); i++) enabled[i] = ext->IsEnabled(flags[i]);
    if (ext->GetError() || bytes != (size_t)width * (size_t)height * 4) return false;

    const GLfloat_ clear[4] = {0};
    bool ok = false;
    GLuint_ target = 0, image = 0, triangle = 0;
    ext->GenFramebuffers(1, &target);
    gl->GenTextures(1, &image);
    gl->GenVertexArrays(1, &triangle);
    if (!target || !image || !triangle) goto cleanup;
    gl->BindTexture(GL_TEXTURE_2D_, image);
    gl->TexImage2D(GL_TEXTURE_2D_, 0, GL_RGBA8_, width, height, 0, GL_RGBA_, GL_UNSIGNED_BYTE_, NULL);
    ext->BindFramebuffer(FPAS_GL_FRAMEBUFFER, target);
    ext->FramebufferTexture2D(FPAS_GL_FRAMEBUFFER, FPAS_GL_COLOR_ATTACHMENT, GL_TEXTURE_2D_, image, 0);
    if (ext->CheckFramebufferStatus(FPAS_GL_FRAMEBUFFER) != FPAS_GL_FRAMEBUFFER_COMPLETE ||
        ext->GetError()) goto cleanup;

    for (int i = 0; i < CUI_COUNTOF(flags); i++) gl->Disable(flags[i]);
    gl->Viewport(0, 0, width, height);
    ext->ClearBufferfv(0x1800 /* COLOR */, 0, clear);
    gl->BindVertexArray(triangle);
    gl->UseProgram(program);
    gl->Uniform2f(gl->GetUniformLocation(program, "resolution"), (float)width, (float)height);
    ext->Uniform1f(gl->GetUniformLocation(program, "seconds"), seconds);
    ext->DrawArrays(GL_TRIANGLES_, 0, 3);
    gl->PixelStorei(FPAS_GL_PACK_ALIGNMENT, 1);
    // Both gl_FragCoord.y and readback start at row zero, the top row in FPAS.
    gl->ReadPixels(0, 0, width, height, GL_RGBA_, GL_UNSIGNED_BYTE_, rgba);
    ok = ext->GetError() == 0;

cleanup:
    gl->PixelStorei(FPAS_GL_PACK_ALIGNMENT, pack);
    gl->UseProgram((GLuint_)active);
    gl->BindVertexArray((GLuint_)vao);
    gl->Viewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    for (int i = 0; i < CUI_COUNTOF(flags); i++) if (enabled[i]) gl->Enable(flags[i]);
    ext->BindFramebuffer(0x8CA9 /* DRAW_FRAMEBUFFER */, (GLuint_)draw);
    ext->BindFramebuffer(0x8CA8 /* READ_FRAMEBUFFER */, (GLuint_)read);
    gl->BindTexture(GL_TEXTURE_2D_, (GLuint_)texture);
    if (triangle) gl->DeleteVertexArrays(1, &triangle);
    if (target) ext->DeleteFramebuffers(1, &target);
    if (image) gl->DeleteTextures(1, &image);
    return ext->GetError() == 0 && ok;
}

// Open a private context on the UI thread only when no window is active.
// The caller must release the returned window with cui_app_destroy.
CUI_API cui_app *fpas_cui_gl_open(void) {
    if (cui__current_app) return NULL;
    cui_app_desc desc = {0};
    desc.hidden = true;
    desc.width = desc.height = 32;
    desc.renderer = CUI_RENDERER_OPENGL;
    cui_app *app = cui_app_create(&desc);
    if (app && !app->gl) {
        cui_app_destroy(app);
        return NULL;
    }
    return app;
}

// Run trusted shader source on the UI thread. The caller owns all buffers.
// Return zero after writing exactly width * height * 4 bytes, or a status above.
CUI_API int32_t fpas_cui_fragment(const char *source, int32_t length, int32_t width,
                                  int32_t height, float seconds, uint8_t *rgba, int64_t bytes,
                                  char *log, int32_t capacity) {
    if (!source || length <= 0 || !rgba || width <= 0 || width > 4096 ||
        height <= 0 || height > 4096 || bytes != (int64_t)width * height * 4 ||
        !log || capacity < 2) return FPAS_GL_DRAW_ERROR;
    log[0] = 0;
    bool own = cui__current_app == NULL;
    cui_app *app = own ? fpas_cui_gl_open() : cui__current_app;
    if (!app) return FPAS_GL_UNAVAILABLE;

    int32_t status = FPAS_GL_UNAVAILABLE;
    fpas_gl_extra ext;
    cui_gl_renderer *r = app->gl;
    if (r && r->gl.GetString(GL_VERSION_) && fpas_gl_load(&ext)) {
        GLuint_ program = fpas_gl_program(r, source, length, log, capacity);
        if (program) {
            bool ok = fpas_gl_draw(&r->gl, &ext, program, width, height, seconds, rgba, (size_t)bytes);
            status = ok ? FPAS_GL_OK : FPAS_GL_DRAW_ERROR;
            r->gl.DeleteProgram(program);
        } else {
            // Driver logs may end mid-character or use the system code page.
            log[capacity - 1] = 0;
            for (int32_t i = 0; log[i]; i++) if ((unsigned char)log[i] > 127) log[i] = '?';
            status = FPAS_GL_SHADER_ERROR;
        }
    }
    if (own) cui_app_destroy(app);
    return status;
}
