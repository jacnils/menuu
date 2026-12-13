





#include <layout.hpp>
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <thread>

namespace layout {
    namespace {
        struct State {
            std::unique_ptr<Module> root{};
            bool default_flag{false};
            Variables variables{};
            std::map<std::string, Factory> registry{};
            std::function<void()> on_change{};
            bool poller_started{false};
        };



        State& state() {
            static State* s = new State;
            return *s;
        }

        std::map<std::string, Factory>& registry() { return state().registry; }



        std::mutex& registry_mutex() {
            static std::mutex* m = new std::mutex;
            return *m;
        }

        constexpr std::chrono::milliseconds poll_tick{50};

        void start_poller_if_needed();
    }

    int get_int(const Props& p, const std::string& key, int fallback) {
        const auto it = p.find(key);
        if (it == p.end()) return fallback;
        if (const auto* i = std::get_if<int>(&it->second)) return *i;
        if (const auto* d = std::get_if<double>(&it->second)) return static_cast<int>(*d);
        if (const auto* b = std::get_if<bool>(&it->second)) return *b ? 1 : 0;
        return fallback;
    }

    bool get_bool(const Props& p, const std::string& key, bool fallback) {
        const auto it = p.find(key);
        if (it == p.end()) return fallback;
        if (const auto* b = std::get_if<bool>(&it->second)) return *b;
        if (const auto* i = std::get_if<int>(&it->second)) return *i != 0;
        return fallback;
    }

    std::string get_string(const Props& p, const std::string& key, const std::string& fallback) {
        const auto it = p.find(key);
        if (it == p.end()) return fallback;
        if (const auto* s = std::get_if<std::string>(&it->second)) return *s;
        return fallback;
    }

    std::recursive_mutex& mutex() {
        static std::recursive_mutex* m = new std::recursive_mutex;
        return *m;
    }



    void set_variables(Variables vars) {
        std::lock_guard<std::recursive_mutex> lock(mutex());
        state().variables = std::move(vars);
    }

    bool Module::is_shown() const {
        if (!visible) return false;
        if (when.empty()) return true;


        try {
            return evaluate_condition(when, state().variables);
        } catch (const std::exception&) {
            return true;
        }
    }

    bool Module::hit(int x, int y, ClickType& click) {
        if (!rect.contains(x, y)) {
            return false;
        }

        click = ClickType::ClickWindow;
        return true;
    }



    Container::Container(Axis a) : axis(a) {
        type = a == Axis::Horizontal ? "row" : "column";
        id = type;
    }

    void Container::add(std::unique_ptr<Module> child) {
        child->parent = this;
        kids.push_back(std::move(child));
    }

    namespace {
        struct Child {
            Module* m{};
            Size natural{};
            int main{};
        };

        int main_of(const Size& s, Axis a) { return a == Axis::Horizontal ? s.w : s.h; }
        int cross_of(const Size& s, Axis a) { return a == Axis::Horizontal ? s.h : s.w; }

        int clamp_main(const Module& m, int v) {
            if (m.min_size > 0) v = std::max(v, m.min_size);
            if (m.max_size > 0) v = std::min(v, m.max_size);
            return std::max(v, 0);
        }
    }

    Size Container::measure() {
        int main = 0;
        int cross = 0;
        int count = 0;

        for (auto& k : kids) {
            if (!k->is_shown()) continue;

            const Size s = k->measure();
            main += clamp_main(*k, main_of(s, axis));
            cross = std::max(cross, cross_of(s, axis));
            count++;
        }

        if (count > 1) {
            main += gap * (count - 1);
        }

        const int hpad = pad_left + pad_right;
        const int vpad = pad_top + pad_bottom;

        return axis == Axis::Horizontal ? Size{main + hpad, cross + vpad} : Size{cross + hpad, main + vpad};
    }

    void Container::arrange(const Rect& r) {
        rect = r;

        const Rect inner{r.x + pad_left, r.y + pad_top, std::max(0, r.w - pad_left - pad_right), std::max(0, r.h - pad_top - pad_bottom)};
        const int avail = axis == Axis::Horizontal ? inner.w : inner.h;

        std::vector<Child> shown;
        for (auto& k : kids) {
            if (!k->is_shown()) {
                k->rect = Rect{inner.x, inner.y, 0, 0};
                continue;
            }

            const Size n = k->measure();
            shown.push_back({k.get(), n, clamp_main(*k, main_of(n, axis))});
        }

        if (shown.empty()) {
            return;
        }

        const int gaps = gap * static_cast<int>(shown.size() - 1);
        int used = gaps;
        int total_grow = 0;

        for (const auto& c : shown) {
            used += c.main;
            total_grow += std::max(c.m->grow_factor(), 0);
        }

        int leftover = avail - used;

        if (total_grow > 0) {
            if (leftover >= 0) {

                int given = 0;
                int last = -1;
                for (size_t i = 0; i < shown.size(); i++) {
                    if (shown[i].m->grow_factor() > 0) last = static_cast<int>(i);
                }

                for (size_t i = 0; i < shown.size(); i++) {
                    auto& c = shown[i];
                    if (c.m->grow_factor() <= 0) continue;

                    int extra = leftover * c.m->grow_factor() / total_grow;
                    if (static_cast<int>(i) == last) {
                        extra = leftover - given;
                    }

                    given += extra;
                    c.main = clamp_main(*c.m, c.main + extra);
                }
            } else {

                int deficit = -leftover;
                for (auto& c : shown) {
                    if (c.m->grow_factor() <= 0 || deficit <= 0) continue;

                    const int take = std::min(c.main, deficit);
                    c.main -= take;
                    deficit -= take;
                }
            }
        }

        int pos = axis == Axis::Horizontal ? inner.x : inner.y;
        const int cross_avail = axis == Axis::Horizontal ? inner.h : inner.w;

        for (const auto& c : shown) {
            int cross_size = cross_of(c.natural, axis);
            int cross_off = 0;

            switch (c.m->align) {
                case Align::Stretch: cross_size = cross_avail; break;
                case Align::Start:   break;
                case Align::Center:  cross_off = (cross_avail - cross_size) / 2; break;
                case Align::End:     cross_off = cross_avail - cross_size; break;
            }

            cross_size = std::min(cross_size, cross_avail);

            if (axis == Axis::Horizontal) {
                c.m->arrange(Rect{pos, inner.y + cross_off, c.main, cross_size});
            } else {
                c.m->arrange(Rect{inner.x + cross_off, pos, cross_size, c.main});
            }

            pos += c.main + gap;
        }
    }

    void Container::draw() {
        for (auto& k : kids) {
            if (k->is_shown()) k->draw();
        }
    }

    bool Container::hit(int x, int y, ClickType& click) {
        if (!rect.contains(x, y)) {
            return false;
        }


        for (auto it = kids.rbegin(); it != kids.rend(); ++it) {
            if ((*it)->is_shown() && (*it)->hit(x, y, click)) {
                return true;
            }
        }

        click = ClickType::ClickWindow;
        return true;
    }



    void register_type(const std::string& type, Factory factory) {
        std::lock_guard<std::mutex> lock(registry_mutex());
        registry()[type] = std::move(factory);
    }

    bool has_type(const std::string& type) {
        std::lock_guard<std::mutex> lock(registry_mutex());
        return registry().count(type) != 0;
    }

    namespace {
        void apply_common(Module& m, const Props& props) {
            m.props = props;
            m.grow = get_int(props, "grow", m.grow);
            m.min_size = get_int(props, "min", m.min_size);
            m.max_size = get_int(props, "max", m.max_size);
            m.visible = get_bool(props, "visible", m.visible);
            m.when = get_string(props, "when", m.when);

            if (!m.when.empty()) {
                Variables vars;
                {
                    std::lock_guard<std::recursive_mutex> lock(mutex());
                    vars = state().variables;
                }


                if (vars.get) evaluate_condition(m.when, vars);
            }
            m.id = get_string(props, "id", m.id.empty() ? m.type : m.id);

            if (props.count("align")) {
                const std::string a = get_string(props, "align", "stretch");
                if (a == "start") m.align = Align::Start;
                else if (a == "center") m.align = Align::Center;
                else if (a == "end") m.align = Align::End;
                else if (a == "stretch") m.align = Align::Stretch;
                else throw std::runtime_error("align must be start, center, end or stretch, not '" + a + "'");
            }
        }
    }

    std::unique_ptr<Module> build(const Node& node) {
        std::unique_ptr<Module> m;

        if (node.type == "row" || node.type == "column") {
            auto c = std::make_unique<Container>(node.type == "row" ? Axis::Horizontal : Axis::Vertical);
            c->gap = get_int(node.props, "gap", 0);


            const int all = get_int(node.props, "padding", 0);
            c->pad_left = get_int(node.props, "padding_left", all);
            c->pad_right = get_int(node.props, "padding_right", all);
            c->pad_top = get_int(node.props, "padding_top", all);
            c->pad_bottom = get_int(node.props, "padding_bottom", all);

            apply_common(*c, node.props);

            for (const auto& child : node.children) {
                c->add(build(child));
            }

            return c;
        }

        Factory factory;
        {
            std::lock_guard<std::mutex> lock(registry_mutex());
            const auto it = registry().find(node.type);
            if (it == registry().end()) {
                std::string known;
                for (const auto& r : registry()) {
                    known += (known.empty() ? "" : ", ") + r.first;
                }
                throw std::runtime_error("unknown module '" + node.type + "' (available: row, column, " + known + ")");
            }
            factory = it->second;
        }

        if (!node.children.empty()) {
            throw std::runtime_error("module '" + node.type + "' can't have children, only row and column can");
        }

        m = factory(node.props);
        if (!m) {
            throw std::runtime_error("module '" + node.type + "' could not be created");
        }

        if (m->type.empty()) m->type = node.type;
        apply_common(*m, node.props);

        return m;
    }



    void set_root(std::unique_ptr<Module> root) {
        std::lock_guard<std::recursive_mutex> lock(mutex());
        state().root = std::move(root);
        state().default_flag = false;
        start_poller_if_needed();
    }

    void mark_default(bool value) {
        std::lock_guard<std::recursive_mutex> lock(mutex());
        state().default_flag = value;
    }

    bool is_default() {
        std::lock_guard<std::recursive_mutex> lock(mutex());
        return state().default_flag;
    }

    void set_layout(const std::string& text) {

        set_root(build(parse(text)));
    }

    Module& root() {
        {
            std::lock_guard<std::recursive_mutex> lock(mutex());
            if (state().root) {
                return *state().root;
            }
        }

        build_default();

        std::lock_guard<std::recursive_mutex> lock(mutex());
        return *state().root;
    }

    void for_each(const std::function<void(Module&)>& fn) {
        std::lock_guard<std::recursive_mutex> lock(mutex());

        std::function<void(Module&)> walk = [&](Module& m) {
            fn(m);
            if (auto* kids = m.children()) {
                for (auto& k : *kids) walk(*k);
            }
        };

        if (state().root) walk(*state().root);
    }

    Module* find(const std::string& id) {
        Module* found = nullptr;
        for_each([&](Module& m) { if (!found && m.id == id) found = &m; });
        return found;
    }

    bool has_visible(const std::string& type) {
        bool any = false;


        std::function<void(Module&, bool)> walk = [&](Module& m, bool shown) {
            shown = shown && m.is_shown();
            if (shown && m.type == type) any = true;
            if (auto* kids = m.children()) {
                for (auto& k : *kids) walk(*k, shown);
            }
        };

        std::lock_guard<std::recursive_mutex> lock(mutex());
        if (state().root) walk(*state().root, true);

        return any;
    }

    bool set_visible(const std::string& id, bool visible) {
        bool any = false;
        for_each([&](Module& m) {
            if (m.id == id || m.type == id) {
                m.visible = visible;
                any = true;
            }
        });
        return any;
    }

    bool toggle(const std::string& id) {
        bool any = false;
        for_each([&](Module& m) {
            if (m.id == id || m.type == id) {
                m.visible = !m.visible;
                any = true;
            }
        });
        return any;
    }

    int preferred_height() {
        Module& r = root();
        std::lock_guard<std::recursive_mutex> lock(mutex());
        return r.is_shown() ? r.measure().h : 0;
    }

    void arrange(const Rect& area) {
        Module& r = root();
        std::lock_guard<std::recursive_mutex> lock(mutex());
        if (r.is_shown()) r.arrange(area);
    }

    void draw() {
        Module& r = root();
        std::lock_guard<std::recursive_mutex> lock(mutex());
        if (r.is_shown()) r.draw();
    }

    ClickType hit_test(int x, int y) {
        Module& r = root();
        std::lock_guard<std::recursive_mutex> lock(mutex());

        ClickType click = ClickType::ClickWindow;
        if (r.is_shown()) r.hit(x, y, click);

        return click;
    }

    void deliver_click(int button, int x, int y) {
        Module& r = root();
        std::lock_guard<std::recursive_mutex> lock(mutex());


        std::function<Module*(Module&)> find_at = [&](Module& m) -> Module* {
            if (!m.is_shown() || !m.rect.contains(x, y)) return nullptr;
            if (auto* kids = m.children()) {
                for (auto it = kids->rbegin(); it != kids->rend(); ++it) {
                    if (Module* hit = find_at(**it)) return hit;
                }
            }
            return &m;
        };

        if (Module* m = find_at(r)) {
            m->click(button, x, y);
        }
    }



    namespace {

        std::vector<Module*> shown_siblings(const Module& m, size_t& index, bool& horizontal) {
            std::vector<Module*> out;
            index = 0;
            horizontal = false;

            const auto* parent = dynamic_cast<const Container*>(m.parent);
            if (!parent) return out;

            horizontal = parent->axis == Axis::Horizontal;

            for (const auto& k : *parent->children()) {
                if (!k->is_shown()) continue;
                if (k.get() == &m) index = out.size();
                out.push_back(k.get());
            }

            return out;
        }


        std::optional<Fill> edge_fill(const Module& m, bool right_side) {
            if (const auto* kids = m.children()) {
                const Module* edge = nullptr;
                for (const auto& k : *kids) {
                    if (!k->is_shown()) continue;
                    if (right_side || !edge) edge = k.get();
                }
                return edge ? edge_fill(*edge, right_side) : std::nullopt;
            }

            return m.fill();
        }
    }

    Placement placement(const Module& m) {
        size_t index = 0;
        bool horizontal = false;
        const auto siblings = shown_siblings(m, index, horizontal);

        if (!horizontal || siblings.size() < 2) return Placement::Left;


        size_t first = siblings.size();
        size_t last = 0;
        for (size_t i = 0; i < siblings.size(); i++) {
            if (siblings[i]->grow_factor() > 0) {
                first = std::min(first, i);
                last = i;
            }
        }

        if (first < siblings.size()) {
            if (index < first) return Placement::Left;
            if (index > last) return Placement::Right;
            return Placement::Center;
        }


        if (index * 2 + 1 < siblings.size()) return Placement::Left;
        if (index * 2 + 1 > siblings.size()) return Placement::Right;
        return Placement::Center;
    }

    std::optional<Fill> neighbour_fill(const Module& m, bool right_side) {
        size_t index = 0;
        bool horizontal = false;
        const auto siblings = shown_siblings(m, index, horizontal);

        if (!horizontal) return std::nullopt;

        if (right_side) {
            if (index + 1 >= siblings.size()) return std::nullopt;
            return edge_fill(*siblings[index + 1], false);
        }

        if (index == 0) return std::nullopt;
        return edge_fill(*siblings[index - 1], true);
    }



    bool poll(std::chrono::steady_clock::time_point now) {
        std::lock_guard<std::recursive_mutex> lock(mutex());

        auto& root_module = state().root;
        if (!root_module || !root_module->is_shown()) return false;

        bool changed = false;

        std::function<void(Module&)> walk = [&](Module& m) {
            if (!m.is_shown()) return;

            const int interval = m.refresh_interval();
            if (interval > 0 && now - m.last_refresh >= std::chrono::milliseconds(interval)) {
                m.last_refresh = now;
                if (m.refresh()) changed = true;
            }

            if (auto* kids = m.children()) {
                for (auto& k : *kids) walk(*k);
            }
        };

        walk(*root_module);
        return changed;
    }

    namespace {
        void start_poller_if_needed() {
            auto& s = state();
            if (s.poller_started || !s.on_change || !s.root) return;

            bool wanted = false;
            std::function<void(Module&)> look = [&](Module& m) {
                if (m.refresh_interval() > 0) wanted = true;
                if (auto* kids = m.children()) {
                    for (auto& k : *kids) look(*k);
                }
            };
            look(*s.root);

            if (!wanted) return;

            s.poller_started = true;

            std::thread([] {
                for (;;) {
                    std::this_thread::sleep_for(poll_tick);

                    if (!poll()) continue;

                    std::function<void()> handler;
                    {
                        std::lock_guard<std::recursive_mutex> lock(mutex());
                        handler = state().on_change;
                    }

                    if (handler) handler();
                }
            }).detach();
        }
    }

    void set_change_handler(std::function<void()> handler) {
        std::lock_guard<std::recursive_mutex> lock(mutex());
        state().on_change = std::move(handler);
        start_poller_if_needed();
    }

    bool poller_running() {
        std::lock_guard<std::recursive_mutex> lock(mutex());
        return state().poller_started;
    }
}
