/* 32-bit probe: actually synthesize PCM with the AquesTalk1 engine that
 * YMM4 4.57 Standard ships, to prove the voice chain runs on this host and
 * that YMM4's silent VoiceItem exports are a trigger problem, not an engine
 * problem.
 *
 * AquesTalk1 export used: int AquesTalk_Synthe(u8 *wavbuf, int bufsize,
 * const char *phoneme, int speed, u8 *phont). aq1v2 voice DLLs carry their
 * phont data internally, so NULL is passed for phont.
 *
 * Build: i686-w64-mingw32-gcc -o aquestalk-synthe-probe.exe aquestalk-synthe-probe.c
 * Run:   wine aquestalk-synthe-probe.exe <AquesTalk.dll path> [phoneme]
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef int (__cdecl *synthe_fn)(unsigned char *, int, const char *, int, unsigned char *);

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("usage: aquestalk-synthe-probe.exe <AquesTalk.dll> [phoneme]\n");
        return 2;
    }
    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod) {
        printf("LoadLibrary FAILED gle=%lu\n", (unsigned long)GetLastError());
        return 1;
    }
    synthe_fn synthe = (synthe_fn)(void *)GetProcAddress(mod, "AquesTalk_Synthe");
    if (!synthe) {
        printf("AquesTalk_Synthe not exported\n");
        return 3;
    }

    const char *phoneme = argc > 2 ? argv[2] : "コンニチワ、テストデス";
    static unsigned char wavbuf[4 * 1024 * 1024];

    /* Phont pointer: try NULL first (aq1v2 voice DLLs embed the phont). */
    int rc = synthe(wavbuf, (int)sizeof(wavbuf), phoneme, 100, NULL);
    if (rc != 0) {
        printf("synthe(NULL phont) rc=%d\n", rc);
        /* Some builds want a phont blob; report and stop rather than guess. */
        FreeLibrary(mod);
        return 4;
    }

    /* WAV output from AquesTalk1 starts with "RIFF"; parse the sizes. */
    unsigned int riff = wavbuf[0] | (wavbuf[1] << 8) | (wavbuf[2] << 16) | ((unsigned)wavbuf[3] << 24);
    unsigned int total = wavbuf[4] | (wavbuf[5] << 8) | (wavbuf[6] << 16) | ((unsigned)wavbuf[7] << 24);
    printf("synthe rc=0 tag=%c%c%c%c wav_bytes=%u\n",
           wavbuf[0], wavbuf[1], wavbuf[2], wavbuf[3], total + 8);
    (void)riff;

    if (total + 8 > 44) {
        /* peek at the fmt block */
        unsigned short ch = wavbuf[22] | (wavbuf[23] << 8);
        unsigned int rate = wavbuf[24] | (wavbuf[25] << 8) | (wavbuf[26] << 16) | ((unsigned)wavbuf[27] << 24);
        printf("channels=%u rate=%u\n", ch, rate);
        /* crude peak over the data chunk tail */
        long peak = 0;
        for (unsigned int i = 44; i + 1 < total + 8; i += 2) {
            short v = (short)(wavbuf[i] | (wavbuf[i + 1] << 8));
            long a = v < 0 ? -v : v;
            if (a > peak) peak = a;
        }
        printf("peak_amplitude=%ld (0 = silent)\n", peak);
        /* dump for host-side verification */
        FILE *out = fopen("aquestalk-out.wav", "wb");
        if (out) {
            fwrite(wavbuf, 1, total + 8, out);
            fclose(out);
            printf("wrote aquestalk-out.wav\n");
        }
    }
    FreeLibrary(mod);
    return 0;
}
