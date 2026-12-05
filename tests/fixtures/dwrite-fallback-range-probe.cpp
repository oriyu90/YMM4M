// Range based DirectWrite font fallback probe.
//
// WPF creates an IDWriteTextLayout with the base family "Arial" and lets
// DirectWrite resolve every character through IDWriteFontFallback. Wine maps
// characters per Unicode range, so a whole katakana run can end up in a
// different family than the kanji run. This probe reports the family that
// Wine's fallback selects for each range of the YMM4 subtitle sample and
// whether that family really contains the characters of the range.

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <dwrite_2.h>
#include <cstdio>
#include <cwchar>

class analysis_source final : public IDWriteTextAnalysisSource {
public:
    analysis_source(const wchar_t *text_value, const wchar_t *locale_name)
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
    out[0] = L'<';
    out[1] = L'n';
    out[2] = L'o';
    out[3] = L'n';
    out[4] = L'e';
    out[5] = L'>';
    out[6] = 0;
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

    const wchar_t *text = L"日本語テストあいうえお";
    const wchar_t *locales[] = {L"", L"ja-JP"};
    struct range { UINT32 position; UINT32 length; const char *label; };
    range ranges[] = {
        {0, 12, "whole"},
        {0, 3, "kanji"},
        {3, 3, "kana"},
        {6, 5, "hira"},
        {3, 1, "te"},
        {6, 1, "a"},
    };

    for (const wchar_t *locale : locales) {
        for (const range &r : ranges) {
            analysis_source source(text, locale);
            IDWriteFont *font = nullptr;
            UINT32 mapped = 0;
            FLOAT scale = 0.0f;
            hr = fallback->MapCharacters(&source, r.position, r.length, collection, L"Arial",
                    DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                    DWRITE_FONT_STRETCH_NORMAL, &mapped, &font, &scale);
            wchar_t name[160] = L"";
            family_name(font, name, ARRAYSIZE(name));
            std::printf("locale=%ls range=%-6s hr=0x%08lx mapped=%u family=%ls",
                    locale, r.label, static_cast<unsigned long>(hr), mapped, name);
            if (font) {
                std::printf(" coverage=");
                for (UINT32 i = 0; i < mapped; ++i) {
                    UINT32 codepoint = text[r.position + i];
                    BOOL has = FALSE;
                    font->HasCharacter(codepoint, &has);
                    std::printf("%04X=%d,", codepoint, has ? 1 : 0);
                }
            }
            std::printf("\n");
            release(font);
        }
    }

    release(fallback);
    release(collection);
    release(factory2);
    release(factory);
    return 0;
}
