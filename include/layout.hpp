#pragma once

#include <functional>
#include <map>
#include <memory>
#include <mouse.hpp>
#include <mutex>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include <chrono>

namespace layout {
    struct Size {
        int w{};
        int h{};
    };

    struct Rect {
        int x{};
        int y{};
        int w{};
        int h{};

        [[nodiscard]] bool contains(int px, int py) const {
            return px >= x && px < x + w && py >= y && py < y + h;
        }
    };

    enum class Axis { Horizontal, Vertical };

    struct Fill {
        std::string color{};
        int alpha{255};
    };

    enum class Placement { Left, Center, Right };
    enum class Align { Start, Center, End, Stretch };

    using Value = std::variant<std::monostate, bool, int, double, std::string>;
    using Props = std::map<std::string, Value>;

    [[nodiscard]] int get_int(const Props& p, const std::string& key, int fallback);
    [[nodiscard]] bool get_bool(const Props& p, const std::string& key, bool fallback);
    [[nodiscard]] std::string get_string(const Props& p, const std::string& key, const std::string& fallback);

    class Module {
    public:
        std::string type{};
        std::string id{};
        Props props{};

        int grow{0};
        int min_size{0};
        int max_size{0};
        Align align{Align::Stretch};
        bool visible{true};
        std::string when{};

        Rect rect{};
        Module* parent{nullptr};

        Module() = default;
        virtual ~Module() = default;
        Module(const Module&) = delete;
        Module& operator=(const Module&) = delete;

        [[nodiscard]] virtual std::optional<Fill> fill() const { return std::nullopt; }
        [[nodiscard]] bool is_shown() const;
        [[nodiscard]] virtual int grow_factor() const { return grow; }

        [[nodiscard]] virtual int refresh_interval() const { return 0; }
        virtual bool refresh() { return false; }
        std::chrono::steady_clock::time_point last_refresh{};

        virtual Size measure() = 0;
        virtual void arrange(const Rect& r) { rect = r; }
        virtual void draw() = 0;

        virtual void click(int button, int x, int y) { (void)button; (void)x; (void)y; }
        virtual bool hit(int x, int y, ClickType& click);

        [[nodiscard]] virtual const std::vector<std::unique_ptr<Module>>* children() const { return nullptr; }
        virtual std::vector<std::unique_ptr<Module>>* children() { return nullptr; }
    };

    class Container : public Module {
    public:
        Axis axis{Axis::Horizontal};
        int gap{0};
        int pad_left{0}, pad_top{0}, pad_right{0}, pad_bottom{0};

        explicit Container(Axis a);

        Size measure() override;
        void arrange(const Rect& r) override;
        void draw() override;
        bool hit(int x, int y, ClickType& click) override;

        void add(std::unique_ptr<Module> child);

        [[nodiscard]] const std::vector<std::unique_ptr<Module>>* children() const override { return &kids; }
        std::vector<std::unique_ptr<Module>>* children() override { return &kids; }

    private:
        std::vector<std::unique_ptr<Module>> kids{};
    };

    struct Node {
        std::string type{};
        Props props{};
        std::vector<Node> children{};
    };

    struct Variables {
        std::function<std::optional<long>(const std::string&)> get{};
        std::vector<std::string> names{};
    };

    void set_variables(Variables vars);

    bool evaluate_condition(const std::string& expression, const Variables& vars);

    using Factory = std::function<std::unique_ptr<Module>(const Props&)>;

    void register_type(const std::string& type, Factory factory);
    [[nodiscard]] bool has_type(const std::string& type);

    std::unique_ptr<Module> build(const Node& node);

    Node parse(const std::string& text);

    [[nodiscard]] Placement placement(const Module& m);
    [[nodiscard]] std::optional<Fill> neighbour_fill(const Module& m, bool right_side);

    void set_root(std::unique_ptr<Module> root);
    void set_layout(const std::string& text);

    void build_default();

    Module& root();

    [[nodiscard]] Module* find(const std::string& id);
    [[nodiscard]] bool has_visible(const std::string& type);
    bool set_visible(const std::string& id, bool visible);
    bool toggle(const std::string& id);

    int preferred_height();

    void arrange(const Rect& area);

    void draw();

    ClickType hit_test(int x, int y);

    void deliver_click(int button, int x, int y);

    void for_each(const std::function<void(Module&)>& fn);





    bool poll(std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now());




    void set_change_handler(std::function<void()> handler);

    [[nodiscard]] bool poller_running();

    std::recursive_mutex& mutex();
}
