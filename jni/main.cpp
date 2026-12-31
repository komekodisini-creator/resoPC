#include <mod/amlmod.h>
#include <android/log.h>
#include <GLES2/gl2.h>

MYMOD(com.cuy.crop169, Crop169, 1.0, Cuy)

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "Crop169", __VA_ARGS__)

static int offsetX = 0;
static int (*ScreenH)() = nullptr;

DECL_HOOK(int, ScreenW)
{
    int full = ScreenW();
    int target = ScreenH() * 16 / 9;
    if (target <= 0 || full <= target)
    {
        offsetX = 0;
        return full;
    }
    offsetX = (full - target) / 2;
    return target;
}

DECL_HOOKv(Viewport, GLint x, GLint y, GLsizei w, GLsizei h)
{
    GLint fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    Viewport(fbo == 0 ? x + offsetX : x, y, w, h);
}

// potongan GUI (dialog, keyboard) harus ikut digeser
DECL_HOOKv(Scissor, GLint x, GLint y, GLsizei w, GLsizei h)
{
    GLint fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    Scissor(fbo == 0 ? x + offsetX : x, y, w, h);
}

// koordinat sentuhan disamakan dengan gambar yang digeser
DECL_HOOKv(TouchEvent, int action, int id, int x, int y)
{
    TouchEvent(action, id, x - offsetX, y);
}

ON_MOD_LOAD()
{
    void* game = aml->GetLibHandle("libGTASA.so");
    void* gl = aml->GetLibHandle("libGLESv2.so");
    if (!game || !gl)
    {
        LOG("library tidak ketemu");
        return;
    }

    ScreenH = (int (*)())aml->GetSym(game, "_Z18OS_ScreenGetHeightv");
    if (!ScreenH || !aml->GetSym(game, "_Z17OS_ScreenGetWidthv"))
    {
        LOG("simbol ukuran layar tidak ketemu");
        return;
    }

    HOOKSYM(ScreenW, game, "_Z17OS_ScreenGetWidthv");
    HOOKSYM(Viewport, gl, "glViewport");
    HOOKSYM(Scissor, gl, "glScissor");
    if (aml->GetSym(game, "_Z14AND_TouchEventiiii"))
    {
        HOOKSYM(TouchEvent, game, "_Z14AND_TouchEventiiii");
    }
    else
    {
        LOG("simbol touch tidak ketemu");
    }
    LOG("loaded");
}
