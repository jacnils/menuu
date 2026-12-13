




#include <image.hpp>
#include <list>
#include <mutex>

namespace {
    constexpr size_t cache_budget = 64u * 1024u * 1024u;

    struct CacheEntry {
        std::string key;
        std::shared_ptr<const Bitmap> bitmap;
        size_t bytes;
    };

    std::mutex cache_mutex;
    std::list<CacheEntry> cache_list;
    size_t cache_bytes = 0;
}

std::shared_ptr<const Bitmap> get_bitmap(const std::string& path, int max_w, int max_h) {
    const std::string key = path + "|" + std::to_string(max_w) + "x" + std::to_string(max_h);

    {
        std::lock_guard<std::mutex> lock(cache_mutex);

        for (auto it = cache_list.begin(); it != cache_list.end(); ++it) {
            if (it->key == key) {
                cache_list.splice(cache_list.begin(), cache_list, it);
                return it->bitmap;
            }
        }
    }


    std::shared_ptr<const Bitmap> bitmap;
    if (auto loaded = load_bitmap(path, max_w, max_h)) {
        bitmap = std::make_shared<const Bitmap>(std::move(*loaded));
    }

    const size_t bytes = bitmap ? bitmap->pixels.size() * sizeof(std::uint32_t) : 0;

    std::lock_guard<std::mutex> lock(cache_mutex);

    cache_list.push_front({key, bitmap, bytes});
    cache_bytes += bytes;


    while (cache_bytes > cache_budget && cache_list.size() > 1) {
        cache_bytes -= cache_list.back().bytes;
        cache_list.pop_back();
    }

    return bitmap;
}
