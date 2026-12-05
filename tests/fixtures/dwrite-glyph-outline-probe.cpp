// Count outline figures/points that Wine's IDWriteFontFace::GetGlyphRunOutline
// emits per glyph id. WPF builds its text geometry through this call, so a
// glyph that yields no figures here is drawn as .notdef upstream.

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <d2d1.h>
#include <cstdio>
#include <cwchar>
#include <vector>

struct counting_sink final : public ID2D1SimplifiedGeometrySink {
    ULONG refs = 1;
    UINT32 figures = 0, points = 0;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        if (iid == __uuidof(IUnknown) || iid == __uuidof(ID2D1SimplifiedGeometrySink)) {
            *out = this;
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { return --refs; }

    void STDMETHODCALLTYPE SetFillMode(D2D1_FILL_MODE) override {}
    void STDMETHODCALLTYPE SetSegmentFlags(D2D1_PATH_SEGMENT) override {}
    void STDMETHODCALLTYPE BeginFigure(D2D1_POINT_2F, D2D1_FIGURE_BEGIN) override {
        ++figures;
        ++points;
    }
    void STDMETHODCALLTYPE AddLines(const D2D1_POINT_2F *pts, UINT32 count) override {
        points += count;
        (void)pts;
    }
    void STDMETHODCALLTYPE AddBeziers(const D2D1_BEZIER_SEGMENT *segs, UINT32 count) override {
        points += count;
        (void)segs;
    }
    void STDMETHODCALLTYPE EndFigure(D2D1_FIGURE_END) override {}
    HRESULT STDMETHODCALLTYPE Close() override { return S_OK; }
};

template <typename T>
static void release(T *object) {
    if (object) object->Release();
}

int main() {
    IDWriteFactory *factory = nullptr;
    IDWriteFontCollection *collection = nullptr;
    IDWriteFontFamily *family = nullptr;
    IDWriteFont *font = nullptr;
    IDWriteFontFace *face = nullptr;

    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown **>(&factory));
    if (SUCCEEDED(hr)) hr = factory->GetSystemFontCollection(&collection, FALSE);
    if (FAILED(hr)) {
        std::printf("setup failed hr=0x%08lx\n", static_cast<unsigned long>(hr));
        return 2;
    }

    UINT32 index = 0;
    BOOL exists = FALSE;
    hr = collection->FindFamilyName(L"Noto Sans CJK JP", &index, &exists);
    if (!exists) {
        std::printf("family not found\n");
        return 2;
    }
    collection->GetFontFamily(index, &family);
    family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, &font);
    font->CreateFontFace(&face);

    const UINT32 cps[] = { 0x65e5, 0x30c6, 0x30b9, 0x30c8, 0x3042 };
    UINT16 gids[5] = {};
    face->GetGlyphIndices(cps, 5, gids);

    const UINT16 targets[] = { 0, gids[1], gids[2], gids[3], gids[0], gids[4] };
    const char *labels[] = { "notdef", "te", "su", "to", "hi", "a" };
    for (int i = 0; i < 6; ++i) {
        counting_sink sink;
        UINT16 glyph = targets[i];
        hr = face->GetGlyphRunOutline(45.0f, &glyph, nullptr, nullptr, 1, FALSE, FALSE, &sink);
        std::printf("%-7s gid=%-6u hr=0x%08lx figures=%u points=%u\n", labels[i], glyph,
                static_cast<unsigned long>(hr), sink.figures, sink.points);
    }

    release(face);
    release(font);
    release(family);
    release(collection);
    release(factory);
    return 0;
}
