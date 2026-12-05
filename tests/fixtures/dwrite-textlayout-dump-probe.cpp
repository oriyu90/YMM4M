// Decisive probe: dump the glyph ids that Wine's IDWriteTextLayout hands to a
// text renderer, using exactly the layout parameters WPF uses for the YMM4
// subtitle ("Arial", 45pt, whole string, no wrapping).
//
// Earlier probes showed that Wine's cmap, IDWriteTextAnalyzer::GetGlyphs,
// IDWriteFontFallback::MapCharacters and IDWriteGlyphRunAnalysis all handle
// U+30C6/U+30C8 correctly for Noto Sans CJK JP. If this probe also reports the
// correct glyph ids, the .notdef boxes seen in YMM4 are produced above
// DirectWrite (in WPF's managed text stack), not inside Wine's dwrite.

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <cstdio>
#include <cwchar>

static const wchar_t *sample = L"日本語テストあいうえお\u200b";

class dump_renderer final : public IDWriteTextRenderer {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IDWritePixelSnapping)
                || iid == __uuidof(IDWriteTextRenderer)) {
            *out = this;
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { return --refs; }

    HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void *, WINBOOL *disabled) override {
        *disabled = TRUE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentTransform(void *, DWRITE_MATRIX *transform) override {
        transform->m11 = 1.0f; transform->m12 = 0.0f;
        transform->m21 = 0.0f; transform->m22 = 1.0f;
        transform->dx = 0.0f; transform->dy = 0.0f;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void *, FLOAT *ppdip) override {
        *ppdip = 1.0f;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawGlyphRun(void *, FLOAT baseline_x, FLOAT baseline_y,
            DWRITE_MEASURING_MODE, const DWRITE_GLYPH_RUN *run,
            const DWRITE_GLYPH_RUN_DESCRIPTION *desc, IUnknown *) override {
        std::printf("glyphrun #%d count=%u emSize=%.1f x=%.2f y=%.2f bidi=%u text=",
                ++run_index, run->glyphCount, run->fontEmSize, baseline_x, baseline_y,
                run->bidiLevel);
        if (desc && desc->string) {
            for (UINT32 i = 0; i < desc->stringLength; ++i) {
                UINT32 c = desc->string[i];
                if (c >= 0x20 && c < 0x7f) std::putchar(static_cast<int>(c));
                else std::printf("\\u%04X", c);
            }
        }
        std::printf(" gids=");
        for (UINT32 i = 0; i < run->glyphCount; ++i)
            std::printf("%u,", run->glyphIndices[i]);
        std::printf("\n");
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawUnderline(void *, FLOAT, FLOAT,
            const DWRITE_UNDERLINE *, IUnknown *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE DrawStrikethrough(void *, FLOAT, FLOAT,
            const DWRITE_STRIKETHROUGH *, IUnknown *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE DrawInlineObject(void *, FLOAT, FLOAT,
            IDWriteInlineObject *, WINBOOL, WINBOOL, IUnknown *) override { return S_OK; }

private:
    ULONG refs = 1;
    int run_index = 0;
};

int main() {
    IDWriteFactory *factory = nullptr;
    IDWriteTextFormat *format = nullptr;
    IDWriteTextLayout *layout = nullptr;
    dump_renderer renderer;

    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown **>(&factory));
    if (FAILED(hr)) {
        std::printf("factory failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }
    hr = factory->CreateTextFormat(L"Arial", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 45.0f, L"", &format);
    if (FAILED(hr)) {
        std::printf("format failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }
    const UINT32 length = static_cast<UINT32>(wcslen(sample));
    hr = factory->CreateTextLayout(sample, length, format, 1920.0f, 1080.0f, &layout);
    if (FAILED(hr)) {
        std::printf("layout failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }

    // Same range properties WPF applies before drawing.
    layout->SetFontFamilyName(L"Arial", DWRITE_TEXT_RANGE{0, length});
    layout->SetFontSize(45.0f, DWRITE_TEXT_RANGE{0, length});
    layout->SetMaxWidth(1920.0f);

    hr = layout->Draw(nullptr, &renderer, 0.0f, 0.0f);
    std::printf("draw hr=0x%08lx\n", static_cast<unsigned long>(hr));

    layout->Release();
    format->Release();
    factory->Release();
    return 0;
}
