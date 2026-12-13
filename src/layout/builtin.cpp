






















#include <layout/modules.hpp>
#include <menuu.hpp>
#include <draw.hpp>
#include <options.hpp>
#include <macros.hpp>
#include <algorithm>
#include <cstring>

namespace layout {
    namespace {
        int text_height() { return ctx.item_height; }

        int width_of(const char* s, bool markup) {
            return markup ? TEXTWM(s) : TEXTW(s);
        }



        Powerline make_powerline(const Module& m, bool legacy_enabled, int legacy_style) {
            Powerline pl;
            pl.enabled = !hidepowerline && legacy_enabled;
            pl.style = legacy_style;

            const auto it = m.props.find("powerline");
            if (it != m.props.end()) {
                if (const auto* b = std::get_if<bool>(&it->second)) {
                    pl.enabled = *b;
                } else if (const auto* i = std::get_if<int>(&it->second)) {
                    pl.enabled = true;
                    pl.style = std::clamp(*i, 0, 2);
                } else if (const auto* str = std::get_if<std::string>(&it->second)) {
                    if (*str == "none" || *str == "off" || *str == "false") pl.enabled = false;
                    else if (*str == "arrow") { pl.enabled = true; pl.style = 0; }
                    else if (*str == "slash") { pl.enabled = true; pl.style = 1; }
                    else if (*str == "rounded" || *str == "round" || *str == "circle") { pl.enabled = true; pl.style = 2; }
                }
            }

            const std::string edge = get_string(m.props, "edge", "auto");
            if (edge == "left") pl.right_edge = false;
            else if (edge == "right") pl.right_edge = true;
            else pl.right_edge = placement(m) == Placement::Left;

            const auto next_to = neighbour_fill(m, pl.right_edge);
            pl.outside = next_to ? next_to->color : col_menu;
            pl.outside_alpha = next_to ? next_to->alpha : alpha_menu;

            return pl;
        }



        class Prompt : public Module {
        public:
            Size measure() override {
                if (prompt.empty()) return {0, text_height()};

                return {ctx.prompt_width + (make_powerline(*this, powerlineprompt, promptpwlstyle).enabled ? ctx.powerline_width : 0), text_height()};
            }

            std::optional<Fill> fill() const override { return Fill{col_promptbg, alpha_promptbg}; }

            void draw() override {
                if (prompt.empty() || rect.w <= 0) return;
                drawprompt(rect.x, rect.y, ctx.prompt_width, make_powerline(*this, powerlineprompt, promptpwlstyle));
            }

            bool hit(int x, int y, ClickType& click) override {
                if (!rect.contains(x, y)) return false;
                click = ClickType::ClickPrompt;
                return true;
            }
        };



        class Input : public Module {
        public:


            [[nodiscard]] bool is_fixed() const {
                if (props.count("fixed")) return get_bool(props, "fixed", false);
                if (lines > 0 || !parent) return false;

                const auto* siblings = static_cast<const Module*>(parent)->children();
                if (!siblings) return false;

                for (const auto& s : *siblings) {
                    if (s.get() != this && s->type == "items" && s->is_shown()) return true;
                }
                return false;
            }

            [[nodiscard]] int grow_factor() const override { return is_fixed() ? 0 : grow; }

            std::optional<Fill> fill() const override { return Fill{col_inputbg, alpha_inputbg}; }

            Size measure() override {
                int w = get_int(props, "width", 0);
                if (w <= 0 && is_fixed()) w = ctx.input_width;

                return {w, text_height()};
            }

            void arrange(const Rect& r) override {
                rect = r;
                ctx.max_length = r.w;
            }

            void draw() override {
                if (rect.w <= 0) return;
                drawinput(rect.x, rect.y, rect.w);
            }

            bool hit(int x, int y, ClickType& click) override {
                if (!rect.contains(x, y)) return false;
                click = ClickType::ClickInput;
                return true;
            }
        };



        class Items : public Module {
        public:
            Items() { grow = 1; }

            std::optional<Fill> fill() const override { return Fill{col_itemnormbg, alpha_itemnormbg}; }

            [[nodiscard]] int arrow_w(bool left) const {
                if (left) return hidelarrow ? 0 : (pango_leftarrow ? TEXTWM(leftarrow) : TEXTW(leftarrow));
                return hiderarrow ? 0 : (pango_rightarrow ? TEXTWM(rightarrow) : TEXTW(rightarrow));
            }

            [[nodiscard]] int indent() const {

                return get_bool(props, "indent", indentitems) ? ctx.prompt_width : 0;
            }

            Size measure() override {
                return {0, (lines > 0 ? lines : 1) * ctx.item_height};
            }

            void arrange(const Rect& r) override {
                rect = r;
                ctx.list_width = r.w;
                calcoffsets();
            }

            void draw() override {
                if (hideitem || rect.w <= 0) return;

                if (lines > 0) {
                    draw_grid();
                } else if (matches) {
                    draw_inline();
                }
            }

            bool hit(int x, int y, ClickType& click) override {
                if (!rect.contains(x, y)) return false;

                click = ClickType::ClickWindow;

                if (lines > 0) {
                    const int rx = indent();
                    const int col_w = std::max(1, (rect.w - rx) / std::max(columns, 1));
                    const int col = (x - rect.x - rx) / col_w;
                    const int row = (y - rect.y) / ctx.item_height;

                    if (x - rect.x < rx || col >= columns || row >= lines) return true;

                    int index = col * lines + row;
                    for (item* it = currentitem; it != nextitem && it; it = it->right, index--) {
                        if (index == 0) {
                            click = ClickType::ClickItem;
                            mouseitem = it;
                            break;
                        }
                    }

                    return true;
                }


                const int lw = (previousitem && currentitem && currentitem->left) ? arrow_w(true) : 0;
                const int rw = nextitem ? arrow_w(false) : 0;

                if (lw && x < rect.x + lw) {
                    click = ClickType::ClickLeftArrow;
                } else if (rw && x >= rect.x + rect.w - rw) {
                    click = ClickType::ClickRightArrow;
                } else {
                    int pos = rect.x + lw;
                    for (item* it = currentitem; it != nextitem && it; it = it->right) {
                        const int w = item_icon_width() + (pango_item ? TEXTWM(it->text_without_sequences) : TEXTW(it->text_without_sequences));
                        if (x >= pos && x < pos + w) {
                            click = ClickType::ClickItem;
                            mouseitem = it;
                            break;
                        }
                        pos += w + (powerlineitems ? 2 * ctx.powerline_width : 0);
                    }
                }

                return true;
            }

        private:
            void draw_grid() {
                const int rx = indent();
                const int cols = std::max(columns, 1);
                const int col_w = (rect.w - rx) / cols;
                int i = 0;
                bool first = true;

                itemn = 0;

                for (item* it = currentitem; it != nextitem; it = it->right, i++) {
                    it->text_without_sequences = get_text_n_sgr(it);

                    drawitemtext(
                            it,
                            rect.x + rx + (i / lines) * col_w + (powerlineitems ? ctx.powerline_width : 0),
                            rect.y + (i % lines) * ctx.item_height,
                            col_w - (powerlineitems ? 2 * ctx.powerline_width : 0));

                    if (it == selecteditem && first) {
                        ctx.item_number = i;
                        first = false;
                    }

                    itemn = !itemn;
                }
            }

            void draw_inline() {
                const int lw = arrow_w(true);
                const int rw = arrow_w(false);
                int x = rect.x;

                if (!hidelarrow) {
                    x = drawlarrow(x, rect.y, lw);
                }

                ctx.item_number = 0;
                bool counting = true;

                const int right_edge = rect.x + rect.w - rw;

                for (item* it = currentitem; it != nextitem; it = it->right) {
                    it->text_without_sequences = get_text_n_sgr(it);

                    const int want = item_icon_width() + (pango_item ? TEXTWM(it->text_without_sequences) : TEXTW(it->text_without_sequences));
                    const int room = right_edge - x - (powerlineitems ? 2 * ctx.powerline_width : 0);

                    x = drawitemtext(it, x + (powerlineitems ? 2 * ctx.powerline_width : 0), rect.y, std::max(0, std::min(want, room)));

                    if (counting) ctx.item_number++;
                    if (it == selecteditem) counting = false;
                }

                if (!hiderarrow) {
                    drawrarrow(right_edge, rect.y, rw);
                }
            }
        };



        class MatchCount : public Module {
        public:
            Size measure() override { return {width_of(strings.number_text, pango_numbers), text_height()}; }
            std::optional<Fill> fill() const override { return Fill{col_numbg, alpha_numbg}; }
            void draw() override { if (rect.w > 0) drawnumber(rect.x, rect.y, rect.w, make_powerline(*this, powerlinecount, matchcountpwlstyle)); }
            bool hit(int x, int y, ClickType& click) override {
                if (!rect.contains(x, y)) return false;
                click = ClickType::ClickMatchCounter;
                return true;
            }
        };

        class Mode : public Module {
        public:
            Size measure() override { return {width_of(strings.mode_text, pango_mode), text_height()}; }
            std::optional<Fill> fill() const override { return Fill{col_modebg, alpha_modebg}; }
            void draw() override { if (rect.w > 0) drawmode(rect.x, rect.y, rect.w, make_powerline(*this, powerlinemode, modepwlstyle)); }
            bool hit(int x, int y, ClickType& click) override {
                if (!rect.contains(x, y)) return false;
                click = ClickType::ClickModeIndicator;
                return true;
            }
        };

        class Caps : public Module {
        public:
            Size measure() override {
                if (!strcmp(strings.caps_text, "")) return {0, text_height()};
                return {width_of(strings.caps_text, pango_caps), text_height()};
            }
            std::optional<Fill> fill() const override {
                if (!strcmp(strings.caps_text, "")) return std::nullopt;
                return Fill{col_capsbg, alpha_capsbg};
            }
            void draw() override { if (rect.w > 0) draw_caps_indicator(rect.x, rect.y, rect.w, make_powerline(*this, powerlinecaps, capspwlstyle)); }
            bool hit(int x, int y, ClickType& click) override {
                if (!rect.contains(x, y)) return false;
                click = ClickType::ClickCapsLockIndicator;
                return true;
            }
        };



        class Text : public Module {
        public:
            std::optional<Fill> fill() const override {
                if (!props.count("bg")) return std::nullopt;
                return Fill{get_string(props, "bg", col_menu), get_int(props, "alpha_bg", alpha_menu)};
            }

            Size measure() override {
                const std::string t = get_string(props, "text", "");
                return {t.empty() ? 0 : width_of(t.c_str(), get_bool(props, "markup", false)), text_height()};
            }

            void draw() override {
                const std::string t = get_string(props, "text", "");
                if (t.empty() || rect.w <= 0) return;

                ::draw.draw_text({.x = rect.x, .y = rect.y, .w = rect.w, .h = rect.h},
                        ctx.lrpad / 2, t, get_bool(props, "markup", false), {
                    .foreground = get_string(props, "fg", col_numfg),
                    .background = get_string(props, "bg", col_menu),
                    .foreground_alpha = get_int(props, "alpha_fg", 255),
                    .background_alpha = get_int(props, "alpha_bg", alpha_menu),
                });
            }
        };

        class Spacer : public Module {
        public:
            Size measure() override { return {get_int(props, "size", 0), get_int(props, "size", 0)}; }
            void draw() override {}
        };

        template <typename T>
        void add(const char* type) {
            register_type(type, [](const Props&) { return std::make_unique<T>(); });
        }

        void apply_items_props(const Props& p) {
            if (p.count("lines")) lines = std::max(0, get_int(p, "lines", lines));
            if (p.count("columns")) columns = std::max(1, get_int(p, "columns", columns));
        }


        Variables make_variables() {
            Variables v;

            v.names = {"lines", "columns", "has_matches", "input_length", "insert", "caps", "images", "selected"};
            v.get = [](const std::string& name) -> std::optional<long> {
                if (name == "lines") return lines;
                if (name == "columns") return columns;
                if (name == "has_matches") return matches ? 1 : 0;
                if (name == "input_length") return static_cast<long>(strlen(strings.input_text));
                if (name == "insert") return ctx.mode ? 1 : 0;
                if (name == "caps") return ctx.caps_state ? 1 : 0;
                if (name == "selected") return selecteditem ? 1 : 0;
                if (name == "images") return any_images ? 1 : 0;
                return std::nullopt;
            };

            return v;
        }

        struct Registrar {
            Registrar() {
                set_variables(make_variables());


                set_change_handler([] { redraw_all(); });
                add<Prompt>("prompt");
                add<Input>("input");
                add<MatchCount>("match_count");
                add<Mode>("mode");
                add<Caps>("caps");
                add<Text>("text");
                add<Spacer>("spacer");
                register_type("items", [](const Props& p) {
                    apply_items_props(p);
                    return std::make_unique<Items>();
                });
                register_image_module();
            }
        };

        Registrar registrar;
    }

    void sync_flags() {
        hideprompt = !has_visible("prompt");
        hideinput = !has_visible("input");
        hideitem = !has_visible("items");
        hidematchcount = !has_visible("match_count");
        hidemode = !has_visible("mode");
        hidecaps = !has_visible("caps");
        hideimage = !has_visible("image");


        itemicons = false;
        for_each([](Module& m) {
            if (m.type == "items" && m.is_shown() && get_bool(m.props, "icons", displayicons)) {
                itemicons = true;
            }
        });


        hidecaret = hidepretext = hidelarrow = hiderarrow = hidehighlight = false;
        hidepowerline = false;

        for_each([](Module& m) {
            if (m.type == "input") {
                hidecaret = !get_bool(m.props, "caret", true);
                hidepretext = !get_bool(m.props, "pretext", true);
            } else if (m.type == "items") {
                const bool arrows = get_bool(m.props, "arrows", true);
                hidelarrow = !get_bool(m.props, "left_arrow", arrows);
                hiderarrow = !get_bool(m.props, "right_arrow", arrows);
                hidehighlight = !get_bool(m.props, "highlight", true);
            }

            if (m.parent == nullptr && m.props.count("powerline")) {
                hidepowerline = !get_bool(m.props, "powerline", true);
            }
        });
    }
}
