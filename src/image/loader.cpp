

#include <image.hpp>
#include <algorithm>
#include <cstring>

#ifdef MENUU_WINDOWS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <wincodec.h>
#elif defined(MENUU_IMLIB2)
#include <Imlib2.h>
#else
#include <cairo/cairo.h>
#endif

namespace {

    void fit(int w, int h, int max_w, int max_h, int& out_w, int& out_h) {
        out_w = w;
        out_h = h;

        if (max_w <= 0 || max_h <= 0 || (w <= max_w && h <= max_h)) {
            return;
        }

        const double scale = std::min(static_cast<double>(max_w) / w, static_cast<double>(max_h) / h);

        out_w = std::max(1, static_cast<int>(w * scale));
        out_h = std::max(1, static_cast<int>(h * scale));
    }
}

#ifdef MENUU_WINDOWS

namespace {
    template <typename T>
    struct ComPtr {
        T* p{nullptr};
        ComPtr() = default;
        ComPtr(const ComPtr&) = delete;
        ComPtr& operator=(const ComPtr&) = delete;
        ~ComPtr() { if (p) p->Release(); }
        T** operator&() { return &p; }
        T* operator->() const { return p; }
        explicit operator bool() const { return p != nullptr; }
    };

    std::wstring widen(const std::string& s) {
        if (s.empty()) return {};
        const int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
        if (len <= 0) return {};
        std::wstring ret(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), ret.data(), len);
        return ret;
    }


    struct ComInit {
        bool owns{false};
        ComInit() {
            const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            owns = SUCCEEDED(hr);
        }
        ~ComInit() { if (owns) CoUninitialize(); }
    };
}

std::optional<Bitmap> load_bitmap(const std::string& path, int max_w, int max_h) {
    ComInit com;

    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, reinterpret_cast<void**>(&factory)))) {
        return std::nullopt;
    }

    ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(factory->CreateDecoderFromFilename(widen(path).c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder))) {
        return std::nullopt;
    }

    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, &frame))) {
        return std::nullopt;
    }

    UINT w = 0, h = 0;
    if (FAILED(frame->GetSize(&w, &h)) || w == 0 || h == 0) {
        return std::nullopt;
    }

    int out_w, out_h;
    fit(static_cast<int>(w), static_cast<int>(h), max_w, max_h, out_w, out_h);

    IWICBitmapSource* source = frame.p;

    ComPtr<IWICBitmapScaler> scaler;
    if (out_w != static_cast<int>(w) || out_h != static_cast<int>(h)) {
        if (FAILED(factory->CreateBitmapScaler(&scaler)) ||
            FAILED(scaler->Initialize(frame.p, static_cast<UINT>(out_w), static_cast<UINT>(out_h), WICBitmapInterpolationModeCubic))) {
            return std::nullopt;
        }
        source = scaler.p;
    }


    ComPtr<IWICFormatConverter> converter;
    if (FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(source, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        return std::nullopt;
    }

    Bitmap bmp;
    bmp.w = out_w;
    bmp.h = out_h;
    bmp.pixels.resize(static_cast<size_t>(out_w) * static_cast<size_t>(out_h));

    if (FAILED(converter->CopyPixels(nullptr, static_cast<UINT>(out_w) * 4, static_cast<UINT>(bmp.pixels.size() * 4), reinterpret_cast<BYTE*>(bmp.pixels.data())))) {
        return std::nullopt;
    }

    return bmp;
}

#elif defined(MENUU_IMLIB2)

std::optional<Bitmap> load_bitmap(const std::string& path, int max_w, int max_h) {
    Imlib_Image loaded = imlib_load_image(path.c_str());
    if (!loaded) {
        return std::nullopt;
    }

    imlib_context_set_image(loaded);

    const int w = imlib_image_get_width();
    const int h = imlib_image_get_height();

    int out_w, out_h;
    fit(w, h, max_w, max_h, out_w, out_h);

    Imlib_Image scaled = loaded;
    if (out_w != w || out_h != h) {
        scaled = imlib_create_cropped_scaled_image(0, 0, w, h, out_w, out_h);
        if (!scaled) {
            imlib_free_image();
            return std::nullopt;
        }
        imlib_context_set_image(scaled);
    }

    const DATA32* data = imlib_image_get_data_for_reading_only();

    Bitmap bmp;
    bmp.w = out_w;
    bmp.h = out_h;
    bmp.pixels.resize(static_cast<size_t>(out_w) * static_cast<size_t>(out_h));


    for (size_t i = 0; i < bmp.pixels.size(); i++) {
        const std::uint32_t p = data[i];
        const std::uint32_t a = p >> 24;
        const std::uint32_t r = ((p >> 16) & 0xFF) * a / 255;
        const std::uint32_t g = ((p >> 8) & 0xFF) * a / 255;
        const std::uint32_t b = (p & 0xFF) * a / 255;
        bmp.pixels[i] = (a << 24) | (r << 16) | (g << 8) | b;
    }

    imlib_free_image();
    if (scaled != loaded) {
        imlib_context_set_image(loaded);
        imlib_free_image();
    }

    return bmp;
}

#else

std::optional<Bitmap> load_bitmap(const std::string& path, int max_w, int max_h) {
    cairo_surface_t* source = cairo_image_surface_create_from_png(path.c_str());
    if (cairo_surface_status(source) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(source);
        return std::nullopt;
    }

    const int w = cairo_image_surface_get_width(source);
    const int h = cairo_image_surface_get_height(source);

    int out_w, out_h;
    fit(w, h, max_w, max_h, out_w, out_h);

    cairo_surface_t* target = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, out_w, out_h);
    cairo_t* cr = cairo_create(target);

    cairo_scale(cr, static_cast<double>(out_w) / w, static_cast<double>(out_h) / h);
    cairo_set_source_surface(cr, source, 0, 0);
    cairo_paint(cr);
    cairo_destroy(cr);
    cairo_surface_flush(target);

    Bitmap bmp;
    bmp.w = out_w;
    bmp.h = out_h;
    bmp.pixels.resize(static_cast<size_t>(out_w) * static_cast<size_t>(out_h));

    const unsigned char* data = cairo_image_surface_get_data(target);
    const int stride = cairo_image_surface_get_stride(target);

    for (int y = 0; y < out_h; y++) {
        std::memcpy(bmp.pixels.data() + static_cast<size_t>(y) * out_w, data + static_cast<size_t>(y) * stride, static_cast<size_t>(out_w) * 4);
    }

    cairo_surface_destroy(target);
    cairo_surface_destroy(source);

    return bmp;
}

#endif
