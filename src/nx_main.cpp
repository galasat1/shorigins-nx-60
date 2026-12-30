// Khoi dong Silent Hill: Origins tren Switch (libnx) -> goi main() cua port PC (doi ten thanh ps2x_main)
#include <switch.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <thread>
#include <stdexcept>
extern "C" { void nx_boost_bat(void); extern int nx_heap_mb, nx_heap_kq; }
int ps2x_main(int argc, char *argv[]);
#define GOC "/switch/sho-nx"
static void docEnv(const char *p)
{ // moi dong TEN=gia tri trong env.txt (bat/tat khong can build lai)
    FILE *f = std::fopen(p, "r");
    if (!f) return;
    char l[512];
    while (std::fgets(l, sizeof l, f)) {
        l[std::strcspn(l, "\r\n")] = 0;
        char *e = std::strchr(l, '=');
        if (l[0] == '#' || !e || e == l) continue;
        *e = 0;
        setenv(l, e + 1, 1);
    }
    std::fclose(f);
}
int main(int, char **)
{
    mkdir(GOC, 0777);
    mkdir(GOC "/gamedata", 0777);
    mkdir(GOC "/gamedata/saves", 0777);
    mkdir(GOC "/logs", 0777);
    chdir(GOC);
    setenv("PS2X_8301_OFF", "1", 0);   // 81 glReadPixels moi 0,5 s: chi de do loi
    setenv("PS2X_6101_OFF", "1", 0);   // ghi logs/decomp_ran.txt moi 30 s
    for (const char *t : {"PS2X_7637_OFF", "PS2X_7638_OFF", "PS2X_7639_OFF", "PS2X_7641_OFF"}) setenv(t, "1", 0);   // chan doan tung lan goi ham
    setenv("HOME", GOC, 0);
    setenv("MESA_GL_VERSION_OVERRIDE", "4.5", 0);   // phan ve can 4.5, driver Switch bao 4.3
    setenv("MESA_GLSL_VERSION_OVERRIDE", "450", 0);
    docEnv(GOC "/env.txt");
    if (const char *e = getenv("NX_LSFG"); !(e && *e == '0')) setenv("PS2X_7662_OFF", "1", 0);   // LSFG lo phan chen khung
    nx_boost_bat();
    static char ten[] = GOC "/sho-nx.nro";
    char *av[] = {ten, nullptr};
    if (appletGetAppletType() != AppletType_Application && appletGetAppletType() != AppletType_SystemApplication) {
        consoleInit(nullptr);
        std::printf("\n\n  Hay mo game bang cach GIU R (khong vao tu Album).\n  Bam + de thoat.\n");
        PadState pad; padConfigureInput(1, HidNpadStyleSet_NpadStandard); padInitializeDefault(&pad);
        while (appletMainLoop()) { padUpdate(&pad); if (padGetButtonsDown(&pad) & HidNpadButton_Plus) break; consoleUpdate(nullptr); }
        consoleExit(nullptr);
        return 0;
    }
    if (FILE *f = fopen(GOC "/logs/heap.txt", "w")) { u64 u = 0, t = 0; svcGetInfo(&u, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0); svcGetInfo(&t, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0); fprintf(f, "heap %d MB, ma %x, dung %lu / %lu MB\n", nx_heap_mb, nx_heap_kq, (unsigned long)(u >> 20), (unsigned long)(t >> 20)); fclose(f); }
    if (const char *t = getenv("NX_THU")) { // thu bo ghi loi: 1 = ghi vao dia chi 8 sau 60 s, 2 = exception khong ai bat, 3 = _exit
        const int k = atoi(t);
        if (k) std::thread([k] { svcSleepThread(45000000000ll); if (k == 1) *(volatile int *)8 = 1; if (k == 2) throw std::runtime_error("thu"); if (k == 3) _exit(1); if (k == 4) svcExitProcess(); }).detach();
    }
    return ps2x_main(1, av);
}
