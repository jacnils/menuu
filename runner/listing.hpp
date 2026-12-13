

#pragma once

#include "config.hpp"
#include "util.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <regex>
#include <string>
#include <vector>

namespace listing {

struct SortOpts {
    bool numeric = false;
    bool reverse = false;
    bool icase_uniq = false;
};

inline SortOpts options(const Config& cfg) {
    SortOpts o;
    o.numeric = cfg.flag("SORT_BY_NUMBER");
    o.reverse = cfg.flag("SORT_IN_REVERSE");

    for (auto& t : cfg.list("SORT_ARGS")) {
        if (t.size() > 1 && t[0] == '-' && t[1] != '-') {
            if (t.find('n') != std::string::npos) o.numeric = true;
            if (t.find('r') != std::string::npos) o.reverse = true;
        }
    }
    for (auto& t : cfg.list("UNIQ_ARGS")) {
        if (t == "-i" || t == "--ignore-case") o.icase_uniq = true;
    }
    return o;
}

inline bool less(const std::string& a, const std::string& b, const SortOpts& o) {
    if (o.numeric) {
        char *ea = nullptr, *eb = nullptr;
        double da = std::strtod(a.c_str(), &ea), db = std::strtod(b.c_str(), &eb);
        bool na = ea != a.c_str(), nb = eb != b.c_str();
        if (na && nb && da != db) return da < db;
        if (na != nb) return !na;
    }
    std::string la = util::lower(a), lb = util::lower(b);
    if (la != lb) return la < lb;
    return a < b;
}

inline void sort_unique(std::vector<std::string>& v, const SortOpts& o, bool dedupe) {
    std::stable_sort(v.begin(), v.end(), [&](const std::string& a, const std::string& b) {
        return o.reverse ? less(b, a, o) : less(a, b, o);
    });
    if (dedupe) {
        v.erase(std::unique(v.begin(), v.end(),
                            [&](const std::string& a, const std::string& b) {
                                return o.icase_uniq ? util::lower(a) == util::lower(b) : a == b;
                            }),
                v.end());
    }
}


class Filter {
public:
    Filter(const std::string& pattern, const char* what) {
        if (pattern.empty()) return;
        try {
            re_ = std::regex(pattern, std::regex::extended);
            active_ = true;
        } catch (const std::regex_error&) {
            std::cerr << "menuu_run: invalid regular expression in " << what << ": '" << pattern << "'\n";
        }
    }
    bool active() const { return active_; }
    bool matches(const std::string& s) const { return active_ && std::regex_search(s, re_); }

private:
    std::regex re_;
    bool active_ = false;
};

}
