











#include <layout/modules.hpp>
#include <menuu.hpp>
#include <options.hpp>

#include "../../include/options.hpp"

namespace layout {
    namespace {
        Node make(const char* type) {
            Node n;
            n.type = type;
            return n;
        }

        Node make(const char* type, Props props) {
            Node n;
            n.type = type;
            n.props = std::move(props);
            return n;
        }
    }

    void build_default() {



        Node top = make("row");
        top.children.push_back(make("prompt"));
        top.children.push_back(make("input", {{"grow", 1}}));
        top.children.push_back(make("items", {{"id", std::string("inline_items")}, {"when", std::string("lines==0")}}));
        top.children.push_back(make("match_count"));
        top.children.push_back(make("mode"));
        top.children.push_back(make("caps"));

        Node list = make("row", {{"when", std::string("lines>0")}});
        if (has_type("image") && displayimage) {
            list.children.push_back(make("image"));
        }
        list.children.push_back(make("items", {{"when", std::string("lines>0")}}));

        Node root = make("column");
        if (itemposition) {

            root.children.push_back(std::move(list));
            root.children.push_back(std::move(top));
        } else {
            root.children.push_back(std::move(top));
            root.children.push_back(std::move(list));
        }

        set_root(build(root));
        mark_default(true);
    }

    void refresh_default() {
        if (is_default()) {
            build_default();
        }
    }
}
