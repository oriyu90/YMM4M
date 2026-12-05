// Reproduce the WPF text shaping path used by YMM4 4.57 on Wine.
//
// WPF (DirectWriteForwarder) resolves the item font through the system font
// collection, then calls IDWriteTextAnalyzer::GetGlyphs once per script run.
// The YMM4M compatibility work observed .notdef boxes (GID 0) for U+30C6 (テ)
// and U+30C8 (ト) in "日本語テストあいうえお" although the font cmap maps
// both characters correctly.
//
// This probe prints, for the same font and the same script runs:
//   * the glyph ids returned by IDWriteFontFace::GetGlyphIndices (cmap path),
//   * the glyph ids returned by IDWriteTextAnalyzer::GetGlyphs (shaping path,
//     the one WPF uses), for the Kana/Hani/Hira runs.
//
// Note on ABI: mingw-w64 ships the DirectWrite 3 headers while Wine
// implements the DirectWrite 1/2 interfaces, so the collection is walked
// through GetFontFamilyCount/GetFontFamily and the script analysis record is
// filled in the DirectWrite 1 layout (UINT32 script tag + BOOL isRTL).

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <cstdio>
#include <cwchar>

static const wchar_t *sample = L"日本語テストあいうえお";

// DirectWrite 1 layout of DWRITE_SCRIPT_ANALYSIS.
struct wine_script_analysis {
    UINT32 script;
    BOOL is_rtl;
};

struct run_desc {
    const wchar_t *text;
    UINT32 length;
    UINT32 script;
    const char *name;
};

template <typename T>
static void release(T *object) {
    if (object) object->Release();
}

static bool family_name_is(IDWriteFontFamily *family, const wchar_t *wanted) {
    IDWriteLocalizedStrings *names = nullptr;
    bool found = false;
    if (!family || FAILED(family->GetFamilyNames(&names)) || !names) return false;
    UINT32 count = names->GetCount();
    for (UINT32 i = 0; i < count && !found; ++i) {
        wchar_t name[128] = L"";
        if (SUCCEEDED(names->GetString(i, name, ARRAYSIZE(name)))
                && wcscmp(name, wanted) == 0) {
            found = true;
        }
    }
    release(names);
    return found;
}

int main() {
    IDWriteFactory *factory = nullptr;
    IDWriteFontCollection *collection = nullptr;
    IDWriteFontFamily *family = nullptr;
    IDWriteFont *font = nullptr;
    IDWriteFontFace *face = nullptr;
    IDWriteTextAnalyzer *analyzer = nullptr;

    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown **>(&factory));
    if (SUCCEEDED(hr)) hr = factory->GetSystemFontCollection(&collection, FALSE);
    if (SUCCEEDED(hr)) hr = factory->CreateTextAnalyzer(&analyzer);
    if (FAILED(hr)) {
        std::printf("setup failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }

    const wchar_t *wanted = L"Noto Sans CJK JP";
    UINT32 family_count = collection->GetFontFamilyCount();
    std::printf("font-families=%u\n", family_count);
    for (UINT32 i = 0; i < family_count; ++i) {
        release(family);
        family = nullptr;
        if (FAILED(collection->GetFontFamily(i, &family)) || !family) continue;
        if (!family_name_is(family, wanted) && !family_name_is(family, L"@Noto Sans CJK JP"))
            continue;
        std::printf("=== family-index=%u\n", i);

        release(font);
        font = nullptr;
        if (FAILED(family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font)) || !font)
            continue;

        release(face);
        face = nullptr;
        if (FAILED(font->CreateFontFace(&face)) || !face) continue;

        const UINT32 count = static_cast<UINT32>(wcslen(sample));
        UINT32 codepoints[64] = {};
        UINT16 glyphs[64] = {};
        for (UINT32 i2 = 0; i2 < count; ++i2) codepoints[i2] = sample[i2];
        hr = face->GetGlyphIndices(codepoints, count, glyphs);
        std::printf("cmap GetGlyphIndices hr=0x%08lx gids=", static_cast<unsigned long>(hr));
        for (UINT32 i2 = 0; i2 < count; ++i2) std::printf("%u,", glyphs[i2]);
        std::printf("\n");

        run_desc runs[] = {
            {L"日本語", 3, DWRITE_MAKE_OPENTYPE_TAG('h','a','n','i'), "hani"},
            {L"テスト", 3, DWRITE_MAKE_OPENTYPE_TAG('k','a','n','a'), "kana"},
            {L"あいうえお", 5, DWRITE_MAKE_OPENTYPE_TAG('h','i','r','a'), "hira"},
            {L"テスト", 3, DWRITE_MAKE_OPENTYPE_TAG('j','p','a','n'), "jpan-kana"},
            {L"あいうえお", 5, DWRITE_MAKE_OPENTYPE_TAG('j','p','a','n'), "jpan-hira"},
            {L"テスト", 3, DWRITE_MAKE_OPENTYPE_TAG('D','F','L','T'), "dflt-kana"},
            {L"あいうえお", 5, DWRITE_MAKE_OPENTYPE_TAG('D','F','L','T'), "dflt-hira"},
        };
        const wchar_t *locales[] = {L"", L"ja-JP", L"en-US"};
        for (const wchar_t *locale : locales) {
        for (const run_desc &run : runs) {
            UINT16 run_glyphs[64] = {};
            UINT16 clustermap[64] = {};
            DWRITE_SHAPING_TEXT_PROPERTIES text_props[64] = {};
            DWRITE_SHAPING_GLYPH_PROPERTIES glyph_props[64] = {};
            UINT32 actual = 0;
            wine_script_analysis sa = { run.script, FALSE };
            hr = analyzer->GetGlyphs(run.text, run.length, face, FALSE, FALSE,
                    reinterpret_cast<const DWRITE_SCRIPT_ANALYSIS *>(&sa),
                    locale, nullptr, nullptr, nullptr, 0, 64, clustermap, text_props,
                    run_glyphs, glyph_props, &actual);
            std::printf("shaping locale=%ls run=%s hr=0x%08lx actual=%u gids=", locale, run.name,
                    static_cast<unsigned long>(hr), actual);
            for (UINT32 i2 = 0; i2 < actual && i2 < 64; ++i2) std::printf("%u,", run_glyphs[i2]);
            std::printf("\n");
        }
        }
    }

    release(face);
    release(font);
    release(family);
    release(analyzer);
    release(collection);
    release(factory);
    return 0;
}
