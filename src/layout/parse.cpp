










#include <layout.hpp>
#include <cctype>
#include <cstdlib>
#include <stdexcept>

namespace layout {
    namespace {
        struct Reader {
            const std::string& s;
            size_t pos{0};

            [[nodiscard]] bool done() const { return pos >= s.size(); }
            [[nodiscard]] char peek() const { return done() ? '\0' : s[pos]; }

            void skip_space() {
                while (!done() && std::isspace(static_cast<unsigned char>(s[pos]))) pos++;
            }

            [[noreturn]] void fail(const std::string& what) const {
                throw std::runtime_error("layout: " + what + " at position " + std::to_string(pos) + " in '" + s + "'");
            }

            void expect(char c) {
                skip_space();
                if (peek() != c) {
                    fail(std::string("expected '") + c + "'" + (done() ? " but the text ended" : std::string(" but found '") + peek() + "'"));
                }
                pos++;
            }

            std::string identifier() {
                skip_space();
                const size_t start = pos;
                while (!done() && (std::isalnum(static_cast<unsigned char>(s[pos])) || s[pos] == '_' || s[pos] == '-')) pos++;
                if (start == pos) fail("expected a name");
                return s.substr(start, pos - start);
            }
        };



        Value read_value(Reader& r) {
            r.skip_space();
            const char c = r.peek();

            if (c == '"' || c == '\'') {
                r.pos++;
                std::string out;
                while (!r.done() && r.peek() != c) {
                    if (r.peek() == '\\' && r.pos + 1 < r.s.size()) r.pos++;
                    out += r.s[r.pos++];
                }
                if (r.done()) r.fail("unterminated string");
                r.pos++;
                return out;
            }

            const size_t start = r.pos;
            while (!r.done() && (std::isalnum(static_cast<unsigned char>(r.peek())) || r.peek() == '.' || r.peek() == '-' || r.peek() == '+' || r.peek() == '_')) r.pos++;
            const std::string word = r.s.substr(start, r.pos - start);

            if (word.empty()) r.fail("expected a value");
            if (word == "true") return true;
            if (word == "false") return false;

            char* end = nullptr;
            const long i = std::strtol(word.c_str(), &end, 10);
            if (*end == '\0') return static_cast<int>(i);

            const double d = std::strtod(word.c_str(), &end);
            if (*end == '\0') return d;

            return word;
        }

        Node read_node(Reader& r) {
            Node n;
            n.type = r.identifier();

            r.skip_space();
            if (r.peek() == '#') {
                r.pos++;
                n.props["id"] = r.identifier();
            }

            r.skip_space();
            if (r.peek() != '(') {
                return n;
            }

            r.pos++;
            r.skip_space();

            while (r.peek() != ')') {
                if (r.done()) r.fail("missing ')'");


                const size_t save = r.pos;
                const std::string word = r.identifier();
                r.skip_space();

                if (r.peek() == '=') {
                    r.pos++;
                    n.props[word] = read_value(r);
                } else {
                    r.pos = save;
                    n.children.push_back(read_node(r));
                }

                r.skip_space();
                if (r.peek() == ',') {
                    r.pos++;
                    r.skip_space();
                } else if (r.peek() != ')') {
                    r.fail("expected ',' or ')'");
                }
            }

            r.pos++;
            return n;
        }



        struct Json {
            enum class Kind { Null, Bool, Int, Double, String, Array, Object } kind{Kind::Null};
            bool b{};
            double d{};
            int i{};
            std::string str{};
            std::vector<Json> array{};
            std::vector<std::pair<std::string, Json>> object{};
        };

        Json read_json(Reader& r);

        std::string read_json_string(Reader& r) {
            r.expect('"');
            std::string out;
            while (!r.done() && r.peek() != '"') {
                char c = r.s[r.pos++];
                if (c == '\\') {
                    if (r.done()) r.fail("unterminated string");
                    const char e = r.s[r.pos++];
                    switch (e) {
                        case 'n': out += '\n'; break;
                        case 't': out += '\t'; break;
                        case 'r': out += '\r'; break;
                        case 'b': out += '\b'; break;
                        case 'f': out += '\f'; break;
                        case 'u': {
                            if (r.pos + 4 > r.s.size()) r.fail("bad \\u escape");
                            unsigned cp = static_cast<unsigned>(std::strtoul(r.s.substr(r.pos, 4).c_str(), nullptr, 16));
                            r.pos += 4;
                            if (cp < 0x80) out += static_cast<char>(cp);
                            else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
                            else { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
                            break;
                        }
                        default: out += e; break;
                    }
                } else {
                    out += c;
                }
            }
            if (r.done()) r.fail("unterminated string");
            r.pos++;
            return out;
        }

        Json read_json(Reader& r) {
            r.skip_space();
            Json j;
            const char c = r.peek();

            if (c == '{') {
                r.pos++;
                j.kind = Json::Kind::Object;
                r.skip_space();
                while (r.peek() != '}') {
                    if (r.done()) r.fail("missing '}'");
                    r.skip_space();
                    std::string key = read_json_string(r);
                    r.expect(':');
                    j.object.emplace_back(std::move(key), read_json(r));
                    r.skip_space();
                    if (r.peek() == ',') r.pos++;
                    else if (r.peek() != '}') r.fail("expected ',' or '}'");
                    r.skip_space();
                }
                r.pos++;
            } else if (c == '[') {
                r.pos++;
                j.kind = Json::Kind::Array;
                r.skip_space();
                while (r.peek() != ']') {
                    if (r.done()) r.fail("missing ']'");
                    j.array.push_back(read_json(r));
                    r.skip_space();
                    if (r.peek() == ',') r.pos++;
                    else if (r.peek() != ']') r.fail("expected ',' or ']'");
                    r.skip_space();
                }
                r.pos++;
            } else if (c == '"') {
                j.kind = Json::Kind::String;
                j.str = read_json_string(r);
            } else {
                const size_t start = r.pos;
                while (!r.done() && (std::isalnum(static_cast<unsigned char>(r.peek())) || r.peek() == '.' || r.peek() == '-' || r.peek() == '+')) r.pos++;
                const std::string word = r.s.substr(start, r.pos - start);
                if (word == "true" || word == "false") { j.kind = Json::Kind::Bool; j.b = word == "true"; }
                else if (word == "null") { j.kind = Json::Kind::Null; }
                else {
                    char* end = nullptr;
                    const long v = std::strtol(word.c_str(), &end, 10);
                    if (!word.empty() && *end == '\0') { j.kind = Json::Kind::Int; j.i = static_cast<int>(v); }
                    else {
                        const double dv = std::strtod(word.c_str(), &end);
                        if (word.empty() || *end != '\0') r.fail("unexpected '" + (word.empty() ? std::string(1, c) : word) + "'");
                        j.kind = Json::Kind::Double; j.d = dv;
                    }
                }
            }

            return j;
        }

        Node node_from_json(const Json& j) {
            if (j.kind != Json::Kind::Object) {
                throw std::runtime_error("layout: every module must be an object like {\"type\": \"prompt\"}");
            }

            Node n;
            for (const auto& [key, value] : j.object) {
                if (key == "type") {
                    if (value.kind != Json::Kind::String) throw std::runtime_error("layout: \"type\" must be a string");
                    n.type = value.str;
                } else if (key == "children") {
                    if (value.kind != Json::Kind::Array) throw std::runtime_error("layout: \"children\" must be an array");
                    for (const auto& c : value.array) n.children.push_back(node_from_json(c));
                } else {
                    switch (value.kind) {
                        case Json::Kind::Bool:   n.props[key] = value.b; break;
                        case Json::Kind::Int:    n.props[key] = value.i; break;
                        case Json::Kind::Double: n.props[key] = value.d; break;
                        case Json::Kind::String: n.props[key] = value.str; break;
                        default: break;
                    }
                }
            }

            if (n.type.empty()) throw std::runtime_error("layout: a module is missing its \"type\"");
            return n;
        }
    }

    Node parse(const std::string& text) {
        Reader r{text};
        r.skip_space();

        if (r.done()) {
            throw std::runtime_error("layout: the layout is empty");
        }

        Node node;
        if (r.peek() == '{') {
            node = node_from_json(read_json(r));
        } else {
            node = read_node(r);
        }

        r.skip_space();
        if (!r.done()) {
            r.fail(std::string("unexpected '") + r.peek() + "'");
        }

        return node;
    }



    namespace {
        struct Cond {
            Reader r;
            const std::string& whole;
            const Variables& vars;

            Cond(const std::string& text, const Variables& v) : r{text}, whole(text), vars(v) {}

            [[noreturn]] void fail(const std::string& what) const {
                throw std::runtime_error("condition '" + whole + "': " + what);
            }

            bool word(const char* w) {
                r.skip_space();
                const size_t n = std::char_traits<char>::length(w);
                if (r.s.compare(r.pos, n, w) != 0) return false;
                const size_t end = r.pos + n;

                if (std::isalpha(static_cast<unsigned char>(w[0])) && end < r.s.size() &&
                        (std::isalnum(static_cast<unsigned char>(r.s[end])) || r.s[end] == '_')) {
                    return false;
                }
                r.pos = end;
                return true;
            }

            bool symbol(const char* sym) {
                r.skip_space();
                const size_t n = std::char_traits<char>::length(sym);
                if (r.s.compare(r.pos, n, sym) != 0) return false;
                r.pos += n;
                return true;
            }

            long expr() {
                long v = term();
                while (word("or") || symbol("||")) {
                    const long rhs = term();
                    v = (v != 0 || rhs != 0) ? 1 : 0;
                }
                return v;
            }

            long term() {
                long v = factor();
                while (word("and") || symbol("&&")) {
                    const long rhs = factor();
                    v = (v != 0 && rhs != 0) ? 1 : 0;
                }
                return v;
            }

            long factor() {
                if (word("not") || (symbol("!") && true)) {
                    return factor() == 0 ? 1 : 0;
                }
                return comparison();
            }

            long comparison() {
                const long lhs = value();


                if (symbol("==")) return lhs == value();
                if (symbol("!=")) return lhs != value();
                if (symbol(">=")) return lhs >= value();
                if (symbol("<=")) return lhs <= value();
                if (symbol(">")) return lhs > value();
                if (symbol("<")) return lhs < value();

                return lhs;
            }

            long value() {
                r.skip_space();

                if (r.peek() == '(') {
                    r.pos++;
                    const long v = expr();
                    if (!symbol(")")) fail("missing ')'");
                    return v;
                }

                const size_t start = r.pos;
                if (r.peek() == '-' || r.peek() == '+') r.pos++;

                if (std::isdigit(static_cast<unsigned char>(r.peek()))) {
                    while (std::isdigit(static_cast<unsigned char>(r.peek()))) r.pos++;
                    return std::strtol(r.s.substr(start, r.pos - start).c_str(), nullptr, 10);
                }

                r.pos = start;
                if (!(std::isalpha(static_cast<unsigned char>(r.peek())) || r.peek() == '_')) {
                    fail(r.done() ? "the condition ended too early" : std::string("unexpected '") + r.peek() + "'");
                }

                while (std::isalnum(static_cast<unsigned char>(r.peek())) || r.peek() == '_') r.pos++;
                const std::string name = r.s.substr(start, r.pos - start);

                if (name == "true") return 1;
                if (name == "false") return 0;

                const auto v = vars.get ? vars.get(name) : std::nullopt;
                if (!v) {
                    std::string known;
                    for (const auto& n : vars.names) known += (known.empty() ? "" : ", ") + n;
                    fail("unknown variable '" + name + "'" + (known.empty() ? "" : " (available: " + known + ")"));
                }

                return *v;
            }
        };
    }

    bool evaluate_condition(const std::string& expression, const Variables& vars) {
        Cond c(expression, vars);

        if (expression.find_first_not_of(" \t") == std::string::npos) {
            c.fail("it is empty");
        }

        const long v = c.expr();

        c.r.skip_space();
        if (!c.r.done()) {
            c.fail(std::string("unexpected '") + c.r.peek() + "'");
        }

        return v != 0;
    }
}
