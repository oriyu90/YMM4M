// Scan every family in Wine's system font collection for characters that the
// YMM4 subtitle sample needs.
//
// The YMM4M compatibility work observed .notdef boxes for U+30C6 (テ) and
// U+3042 (あ) while U+65E5 (日), U+30B9 (ス), U+30C8 (ト) and the remaining
// hiragana rendered correctly. This probe lists the families whose coverage
// matches that pattern, i.e. the fonts that would produce boxes for exactly
// those two characters.

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <cstdio>
#include <cwchar>
#include <cstring>

template <typename T>
static void release(T *object) {
    if (object) object->Release();
}

static void family_name(IDWriteFontFamily *family, wchar_t *out, size_t count) {
    IDWriteLocalizedStrings *names = nullptr;
    out[0] = 0;
    if (!family) return;
    if (SUCCEEDED(family->GetFamilyNames(&names)) && names->GetCount()) {
        UINT32 index = 0;
        BOOL exists = FALSE;
        if (SUCCEEDED(names->FindLocaleName(L"en-us", &index, &exists)) && !exists)
            index = 0;
        names->GetString(index, out, static_cast<UINT32>(count));
    }
    release(names);
}

int main(int argc, char **argv) {
    IDWriteFactory *factory = nullptr;
    IDWriteFontCollection *collection = nullptr;

    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown **>(&factory));
    if (SUCCEEDED(hr)) hr = factory->GetSystemFontCollection(&collection, FALSE);
    if (FAILED(hr)) {
        std::printf("setup failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }

    const UINT32 sample[] = { 0x65e5, 0x672c, 0x8a9e, 0x30c6, 0x30b9, 0x30c8,
                              0x3042, 0x3044, 0x3046, 0x3048, 0x304a };
    const size_t sample_count = sizeof(sample) / sizeof(sample[0]);
    UINT32 family_count = collection->GetFontFamilyCount();
    std::printf("families=%u\n", family_count);

    for (UINT32 i = 0; i < family_count; ++i) {
        IDWriteFontFamily *family = nullptr;
        if (FAILED(collection->GetFontFamily(i, &family)) || !family) continue;
        IDWriteFont *font = nullptr;
        if (FAILED(family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font)) || !font) {
            release(family);
            continue;
        }
        bool has[16] = {};
        bool all_needed = true;
        for (size_t c = 0; c < sample_count; ++c) {
            BOOL present = FALSE;
            font->HasCharacter(sample[c], &present);
            has[c] = present != FALSE;
            if (!has[c]) all_needed = false;
        }
        if (argc > 1) {
            wchar_t name[160] = L"";
            family_name(family, name, ARRAYSIZE(name));
            char narrow[160] = {};
            WideCharToMultiByte(CP_UTF8, 0, name, -1, narrow, sizeof(narrow), nullptr, nullptr);
            if (strstr(narrow, argv[1])) {
                std::printf("index=%u family=%s\n", i, narrow);
            }
        }
        bool missing_te = !has[3];
        bool missing_su = !has[4];
        bool missing_to = !has[5];
        bool missing_a = !has[6];
        bool has_kanji = has[0];
        if (has_kanji && (missing_te || missing_to || missing_su || missing_a)) {
            wchar_t name[160] = L"";
            family_name(family, name, ARRAYSIZE(name));
            std::wprintf(L"index=%u family=%ls missing_te=%d missing_su=%d missing_to=%d missing_a=%d\n",
                    i, name, missing_te ? 1 : 0, missing_su ? 1 : 0, missing_to ? 1 : 0,
                    missing_a ? 1 : 0);
        }
        (void)all_needed;
        release(font);
        release(family);
    }

    release(collection);
    release(factory);
    return 0;
}
