








#pragma once

#include <string>
#include <unordered_map>
#include <functional>
#include <sstream>
#include <vector>




namespace menuu::argument_manager {



    struct collection {
        std::size_t index{0};
        std::vector<std::string> arguments;
    };




    class argument_manager {
        public:





            explicit argument_manager(int argc, char** argv) : arguments(argv, argv + argc) {};




            explicit argument_manager(const std::vector<std::string>& args) : arguments(args) {};





            void push_back(const std::string& args, const std::function<void(collection&)>& callback);




            void execute(const std::function<void(const std::string& arg)>& callback);
        private:
            std::vector<std::string> arguments;
            std::unordered_map<std::string, std::function<void(collection&)>> flags;
    };
}

inline void menuu::argument_manager::argument_manager::push_back(const std::string& args, const std::function<void(collection&)>& callback) {
    std::stringstream ss(args);
    std::vector<std::string> tokens;

    for (std::string token; std::getline(ss, token, '|');) {
        tokens.push_back(token);
    }

    for (const auto& token : tokens) {
        flags[token] = callback;
    }
}

inline void menuu::argument_manager::argument_manager::execute(const std::function<void(const std::string& arg)>& callback) {
    for (std::size_t i{1}; i < arguments.size(); ++i) {
        if (flags.find(arguments[i]) != flags.end()) {
            collection col;

            col.index = i;
            col.arguments = arguments;

            flags[arguments[i]](col);

            i = col.index;
        } else {
            callback(arguments.at(i));
        }
    }
}
