/* 32-bit probe: load the AquesTalk1 engine DLL that YMM4 4.57 Standard ships
 * (editor/Resources/AquesTalk/aq1v2/<voice>/AquesTalk.dll is PE32) and report
 * whether it loads and exports the synthesis entry points under Wine's
 * new-WoW64. This separates "the engine cannot run on this host" from
 * "YMM4 did not trigger synthesis".
 *
 * Build: i686-w64-mingw32-gcc -o aquestalk-load-probe.exe aquestalk-load-probe.c
 * Run:   wine aquestalk-load-probe.exe <full path to AquesTalk.dll>
 */

#include <windows.h>
#include <stdio.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("usage: aquestalk-load-probe.exe <AquesTalk.dll path>\n");
        return 2;
    }
    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod) {
        printf("LoadLibrary FAILED gle=%lu\n", (unsigned long)GetLastError());
        return 1;
    }
    printf("loaded=%s\n", argv[1]);

    const char *names[] = {
        "AquesTalk_Synthe", "AquesTalk_Synthe_utf8", "AquesTalk_GetLibVersion",
        "AquesTalk_SetPhont", "AquesTalk_GetPhont", "AquesTalk_ReleasePhont",
        "AquesTalk_SetVoiceName", NULL
    };
    int found = 0;
    for (int i = 0; names[i]; ++i) {
        void *fn = (void *)GetProcAddress(mod, names[i]);
        printf("  %-26s %s\n", names[i], fn ? "yes" : "-");
        if (fn) ++found;
    }
    FreeLibrary(mod);
    printf("exports_found=%d\n", found);
    return found ? 0 : 3;
}
