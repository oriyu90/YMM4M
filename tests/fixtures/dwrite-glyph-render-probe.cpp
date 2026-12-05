// Render individual glyph ids through Wine's DirectWrite glyph run analysis and
// compare the resulting alpha textures.
//
// The YMM4M compatibility work observed .notdef boxes (GID 0 shape) for
// U+30C6 (テ) and U+30C8 (ト) although the cmap and the WPF shaping path
// return valid glyph ids for both characters. This probe rasterizes the glyph
// ids and prints a coarse ASCII picture plus the ink coverage, so that a
// broken glyph can be compared against the font's .notdef (GID 0).

#define INITGUID
#include <windows.h>
#include <dwrite.h>
#include <cstdio>
#include <cwchar>
#include <vector>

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

static void print_texture(const wchar_t *label, UINT16 gid, IDWriteFactory *factory,
        IDWriteFontFace *face) {
    UINT16 indices[1] = { gid };
    DWRITE_MATRIX transform = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };

    DWRITE_GLYPH_RUN run = {};
    run.fontFace = face;
    run.fontEmSize = 60.0f;
    run.glyphCount = 1;
    run.glyphIndices = indices;
    run.glyphAdvances = nullptr;
    run.glyphOffsets = nullptr;
    run.isSideways = FALSE;
    run.bidiLevel = 0;

    IDWriteGlyphRunAnalysis *analysis = nullptr;
    HRESULT hr = factory->CreateGlyphRunAnalysis(&run, 1.0f, &transform,
            DWRITE_RENDERING_MODE_NATURAL, DWRITE_MEASURING_MODE_NATURAL, 0.0f, 0.0f,
            &analysis);
    if (FAILED(hr) || !analysis) {
        std::wprintf(L"%s gid=%u analysis failed hr=0x%08lx\n", label, gid,
                static_cast<unsigned long>(hr));
        return;
    }

    RECT bounds = {};
    hr = analysis->GetAlphaTextureBounds(DWRITE_TEXTURE_CLEARTYPE_3x1, &bounds);
    if (FAILED(hr)) {
        std::wprintf(L"%s gid=%u bounds failed hr=0x%08lx\n", label, gid,
                static_cast<unsigned long>(hr));
        release(analysis);
        return;
    }

    UINT32 width = static_cast<UINT32>(bounds.right - bounds.left);
    UINT32 height = static_cast<UINT32>(bounds.bottom - bounds.top);
    std::vector<BYTE> pixels(static_cast<size_t>(width) * height * 3 + 8, 0);
    hr = analysis->CreateAlphaTexture(DWRITE_TEXTURE_CLEARTYPE_3x1, &bounds,
            pixels.data(), static_cast<UINT32>(pixels.size()));
    if (FAILED(hr)) {
        std::wprintf(L"%s gid=%u texture failed hr=0x%08lx\n", label, gid,
                static_cast<unsigned long>(hr));
        release(analysis);
        return;
    }

    // ClearType texture: three subpixel bytes per pixel, use the middle one.
    size_t ink = 0;
    for (UINT32 y = 0; y < height; ++y)
        for (UINT32 x = 0; x < width; ++x)
            if (pixels[(y * width + x) * 3 + 1] > 32) ++ink;

    std::wprintf(L"%s gid=%u size=%ux%u ink=%zu\n", label, gid, width, height, ink);
    const UINT32 rows = 10;
    const UINT32 cols = 16;
    for (UINT32 ry = 0; ry < rows; ++ry) {
        for (UINT32 rx = 0; rx < cols; ++rx) {
            UINT32 x0 = rx * width / cols, x1 = (rx + 1) * width / cols;
            UINT32 y0 = ry * height / rows, y1 = (ry + 1) * height / rows;
            size_t sum = 0, count = 0;
            for (UINT32 y = y0; y < y1 && y < height; ++y)
                for (UINT32 x = x0; x < x1 && x < width; ++x) {
                    sum += pixels[(y * width + x) * 3 + 1];
                    ++count;
                }
            double avg = count ? (double)sum / count : 0.0;
            std::putchar(avg > 160 ? '#' : avg > 80 ? '+' : avg > 20 ? '.' : ' ');
        }
        std::putchar('\n');
    }
    release(analysis);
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

    UINT32 family_count = collection->GetFontFamilyCount();
    for (UINT32 i = 0; i < family_count; ++i) {
        release(family);
        family = nullptr;
        if (FAILED(collection->GetFontFamily(i, &family)) || !family) continue;
        if (!family_name_is(family, L"Noto Sans CJK JP")) continue;
        release(font);
        font = nullptr;
        if (FAILED(family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font)) || !font)
            continue;
        release(face);
        face = nullptr;
        if (FAILED(font->CreateFontFace(&face)) || !face) continue;

        const UINT32 cps[] = { 0x65e5, 0x30c6, 0x30b9, 0x30c8, 0x3042 };
        UINT16 gids[5] = {};
        face->GetGlyphIndices(cps, 5, gids);
        std::printf("family-index=%u gids: hi=%u te=%u su=%u to=%u a=%u\n", i,
                gids[0], gids[1], gids[2], gids[3], gids[4]);

        print_texture(L"notdef", 0, factory, face);
        print_texture(L"te", gids[1], factory, face);
        print_texture(L"su", gids[2], factory, face);
        print_texture(L"to", gids[3], factory, face);
        print_texture(L"hi", gids[0], factory, face);
        break;
    }

    release(face);
    release(font);
    release(family);
    release(collection);
    release(factory);
    return 0;
}
