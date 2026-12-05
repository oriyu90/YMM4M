// Per-character DirectWrite font fallback probe (Windows/Wine, mingw).
//
// Purpose: determine which font Wine's DirectWrite fallback maps each
// character of a Japanese sample to, and whether that mapped font actually
// contains the character (HasCharacter) and yields a non-zero glyph index.
//
// The YMM4M compatibility work observed .notdef boxes for U+30C6 (テ) and
// U+30C8 (ト) inside an otherwise correct Japanese line rendered by YMM4 4.57.
// This probe isolates the fallback layer from WPF itemization.

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <dwrite_2.h>
#include <cstdio>
#include <cwchar>

class analysis_source final : public IDWriteTextAnalysisSource {
public:
    explicit analysis_source(const wchar_t *text_value, const wchar_t *locale_name)
        : text(text_value), locale(locale_name) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IDWriteTextAnalysisSource)) {
            *out = this;
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { return --refs; }

    HRESULT STDMETHODCALLTYPE GetTextAtPosition(UINT32 position, const WCHAR **out,
            UINT32 *length) override {
        if (!out || !length) return E_POINTER;
        const UINT32 size = static_cast<UINT32>(wcslen(text));
        if (position >= size) {
            *out = nullptr;
            *length = 0;
        } else {
            *out = text + position;
            *length = size - position;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetTextBeforePosition(UINT32 position, const WCHAR **out,
            UINT32 *length) override {
        if (!out || !length) return E_POINTER;
        const UINT32 size = static_cast<UINT32>(wcslen(text));
        position = position < size ? position : size;
        *length = position;
        *out = position ? text : nullptr;
        return S_OK;
    }
    DWRITE_READING_DIRECTION STDMETHODCALLTYPE GetParagraphReadingDirection() override {
        return DWRITE_READING_DIRECTION_LEFT_TO_RIGHT;
    }
    HRESULT STDMETHODCALLTYPE GetLocaleName(UINT32 position, UINT32 *length,
            const WCHAR **out) override {
        if (!length || !out) return E_POINTER;
        const UINT32 size = static_cast<UINT32>(wcslen(text));
        *length = position < size ? size - position : 0;
        *out = locale;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetNumberSubstitution(UINT32 position, UINT32 *length,
            IDWriteNumberSubstitution **substitution) override {
        if (!length || !substitution) return E_POINTER;
        const UINT32 size = static_cast<UINT32>(wcslen(text));
        *length = position < size ? size - position : 0;
        *substitution = nullptr;
        return S_OK;
    }

    const wchar_t *text;
    const wchar_t *locale;

private:
    ULONG refs = 1;
};

template <typename T>
static void release(T *object) {
    if (object) object->Release();
}

static void family_name(IDWriteFont *font, wchar_t *out, size_t count) {
    IDWriteFontFamily *family = nullptr;
    IDWriteLocalizedStrings *names = nullptr;
    out[0] = L'<'; out[1] = L'n'; out[2] = L'o'; out[3] = L'n'; out[4] = L'e'; out[5] = L'>'; out[6] = 0;
    if (!font) return;
    if (SUCCEEDED(font->GetFontFamily(&family))
            && SUCCEEDED(family->GetFamilyNames(&names)) && names->GetCount()) {
        UINT32 index = 0;
        BOOL exists = FALSE;
        if (SUCCEEDED(names->FindLocaleName(L"en-us", &index, &exists)) && !exists)
            index = 0;
        names->GetString(index, out, static_cast<UINT32>(count));
    }
    release(names);
    release(family);
}

static void probe_family(IDWriteFactory2 *factory2, IDWriteFontCollection *collection,
        IDWriteFontFallback *fallback, const wchar_t *sample, const wchar_t *locale,
        const wchar_t *base_family) {
    const UINT32 size = static_cast<UINT32>(wcslen(sample));
    wchar_t family[160] = L"<none>";
    UINT32 bad = 0;
    std::printf("--- base=%ls locale=%ls text=%ls\n", base_family, locale, sample);
    for (UINT32 i = 0; i < size; ++i) {
        analysis_source source(sample, locale);
        IDWriteFont *font = nullptr;
        UINT32 mapped = 0;
        FLOAT scale = 0.0f;
        HRESULT hr = fallback->MapCharacters(&source, i, 1, collection, base_family,
                DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, &mapped, &font, &scale);
        family_name(font, family, ARRAYSIZE(family));
        UINT32 codepoint = static_cast<UINT32>(sample[i]);
        BOOL has = FALSE;
        UINT16 glyph = 0;
        HRESULT has_hr = font ? font->HasCharacter(codepoint, &has) : E_FAIL;
        if (font && SUCCEEDED(has_hr)) {
            IDWriteFontFace *face = nullptr;
            if (SUCCEEDED(font->CreateFontFace(&face))) {
                face->GetGlyphIndices(&codepoint, 1, &glyph);
                release(face);
            }
        }
        const bool broken = !font || mapped != 1 || !has || glyph == 0;
        if (broken) ++bad;
        std::printf("  U+%04X mapped=%u family=%ls has=%d glyph=%u hr=0x%08lx%s\n",
                codepoint, mapped, family, has ? 1 : 0, glyph,
                static_cast<unsigned long>(hr), broken ? "  <== BROKEN" : "");
        release(font);
    }
    std::printf("  broken=%u/%u\n", bad, size);
}

int main() {
    IDWriteFactory *factory = nullptr;
    IDWriteFactory2 *factory2 = nullptr;
    IDWriteFontCollection *collection = nullptr;
    IDWriteFontFallback *fallback = nullptr;

    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown **>(&factory));
    if (SUCCEEDED(hr)) hr = factory->QueryInterface(&factory2);
    if (SUCCEEDED(hr)) hr = factory->GetSystemFontCollection(&collection, FALSE);
    if (SUCCEEDED(hr)) hr = factory2->GetSystemFontFallback(&fallback);
    if (FAILED(hr)) {
        std::printf("setup failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }

    const wchar_t *sample = L"日本語テストあいうえお";
    const wchar_t *bases[] = {L"Arial", L"Meiryo", L"MS Gothic", L"Noto Sans CJK JP"};
    const wchar_t *locales[] = {L"", L"ja-JP"};
    for (const wchar_t *base : bases) {
        for (const wchar_t *locale : locales) {
            probe_family(factory2, collection, fallback, sample, locale, base);
        }
    }

    release(fallback);
    release(collection);
    release(factory2);
    release(factory);
    return 0;
}
