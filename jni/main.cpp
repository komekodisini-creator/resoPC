#include <mod/amlmod.h>
#include <android/log.h>
#include <GLES2/gl2.h>
#include <cstdio>

MYMOD(com.cuy.crop169, Crop169, 1.0, Cuy)

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "Crop169", __VA_ARGS__)

static int offsetX = 0;
static int (*ScreenH)() = nullptr;

// catat ukuran unik (maksimal 80 baris) buat cari sebab strip rusak
static void Catat(char jenis, int fbo, int x, int y, int w, int h)
{
    static int lama[80][6];
    static int n = 0;
    int baru[6] = { jenis, fbo, x, y, w, h };
    if (n >= 80) return;
    for (int i = 0; i < n; ++i)
    {
        int sama = 0;
        for (int j = 0; j < 6; ++j) sama += lama[i][j] == baru[j];
        if (sama == 6) return;
    }
    for (int j = 0; j < 6; ++j) lama[n][j] = baru[j];
    FILE* f = fopen("/sdcard/Android/data/com.sampmobilerp.game/files/crop169.txt", n ? "a" : "w");
    ++n;
    if (!f) return;
    fprintf(f, "%c fbo=%d x=%d y=%d w=%d h=%d offset=%d\n", jenis, fbo, x, y, w, h, offsetX);
    fclose(f);
}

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

// koordinat sentuhan disamakan dengan gambar yang digeser
DECL_HOOKv(TouchEvent, int action, int id, int x, int y)
{
    TouchEvent(action, id, x - offsetX, y);
}

// dipasang belakangan supaya jalan sebelum hook milik client
static void PasangTouch()
{
    static int hitung = 0;
    static bool sudah = false;
    if (sudah || ++hitung < 2000) return;
    sudah = true;

    void* game = aml->GetLibHandle("libGTASA.so");
    if (game && aml->GetSym(game, "_Z14AND_TouchEventiiii"))
    {
        HOOKSYM(TouchEvent, game, "_Z14AND_TouchEventiiii");
        LOG("hook touch terpasang, offset %d", offsetX);
    }
    else
    {
        LOG("simbol touch tidak ketemu");
    }
}

DECL_HOOKv(Viewport, GLint x, GLint y, GLsizei w, GLsizei h)
{
    GLint fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    Catat('V', fbo, x, y, w, h);
    if (fbo == 0) PasangTouch();
    Viewport(fbo == 0 ? x + offsetX : x, y, w, h);
}

// potongan GUI (dialog, keyboard) harus ikut digeser
DECL_HOOKv(Scissor, GLint x, GLint y, GLsizei w, GLsizei h)
{
    GLint fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    Catat('S', fbo, x, y, w, h);
    Scissor(fbo == 0 ? x + offsetX : x, y, w, h);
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
    LOG("loaded");
}
