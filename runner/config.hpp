

#pragma once

#include <map>
#include <string>
#include <vector>

class Config {
public:


    void load();

    bool has(const std::string& key) const { return values_.count(key) != 0; }
    std::string get(const std::string& key) const;
    bool flag(const std::string& key) const;
    std::vector<std::string> list(const std::string& key) const;
    void set(const std::string& key, const std::string& value) { values_[key] = value; }

    std::string config_dir;
    std::string cache_dir;

private:
    std::string lookup(const std::string& name) const;
    std::string expand(const std::string& s, int depth = 0) const;
    void parse_file(const std::string& path);
    void write_default(const std::string& path) const;

    std::map<std::string, std::string> values_;
};
