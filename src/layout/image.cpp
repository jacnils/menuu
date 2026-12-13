









#include <layout/modules.hpp>
#include <image.hpp>
#include <menuu.hpp>
#include <draw.hpp>
#include <options.hpp>
#include <algorithm>

#include "../../include/options.hpp"

namespace layout {
    namespace {
        class Image : public Module {
        public:
            [[nodiscard]] int size() const { return std::max(16, get_int(props, "size", std::max(imagewidth, imageheight))); }
            [[nodiscard]] int gaps() const { return std::max(0, get_int(props, "gaps", imagegaps)); }

            Size measure() override {
                if (!displayimage) return {0, 0};
                if (!any_image()) return {0, 0};

                const int box = size() + 2 * gaps();
                return {box, imageresize ? box : 0};
            }

            void draw() override {
                if (!selecteditem || !selecteditem->image || rect.w <= 0 || rect.h <= 0 || !displayimage) return;

                const int g = gaps();
                const int box_w = rect.w - 2 * g;
                const int box_h = rect.h - 2 * g;
                if (box_w <= 0 || box_h <= 0) return;

                const auto bmp = get_bitmap(selecteditem->image, std::min(box_w, size()), std::min(box_h, size()));
                if (!bmp) return;

                const int x = rect.x + g + (box_w - bmp->w) / 2;
                int y = rect.y + g;

                switch (get_int(props, "position", imageposition)) {
                    case 1: y = rect.y + rect.h - bmp->h - g; break;
                    case 2: y = rect.y + (rect.h - bmp->h) / 2; break;
                    case 3: y = rect.y + g + (box_h - bmp->h) / 2; break;
                    default: break;
                }

                ::draw.draw_image(const_cast<std::uint32_t*>(bmp->pixels.data()), {.x = x, .y = y, .w = bmp->w, .h = bmp->h}, true);
            }

            bool hit(int x, int y, ClickType& click) override {
                if (!displayimage) return false;
                if (!rect.contains(x, y)) return false;
                click = ClickType::ClickImage;
                return true;
            }

        private:
            static bool any_image() { return any_images; }
        };
    }

    void register_image_module() {
        register_type("image", [](const Props&) { return std::make_unique<Image>(); });
    }
}
