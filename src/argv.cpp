

#include <cstring>
#include <argv.hpp>
#include <config/config.hpp>
#include <options.hpp>
#include <menuu.hpp>
#include <schemes.hpp>
#if X11
#include <x11/xrdb.hpp>
#endif
#include <cstdlib>
#include <iostream>
#include <string>
#include <sort.hpp>
#include <functions.hpp>
#include <py/python.hpp>
#include <layout.hpp>
#ifndef MENUU_ARGUMENT_MANAGER_IMPL
#define MENUU_ARGUMENT_MANAGER_IMPL
#endif
#include <argument_manager.hpp>

char* _strstr(const char* f, const char* s) {
	return strstr(const_cast<char*>(f), const_cast<char*>(s));
}

void readargs(int argc, char** argv) {
    menuu::argument_manager::argument_manager am(argc, argv);
    am.push_back("-h|--help|/h|/help|help", [](const menuu::argument_manager::collection&) {
        usage(EXIT_SUCCESS);
        exit(EXIT_SUCCESS);
    });
    am.push_back("-v|--version|/v|/version|version", [](const menuu::argument_manager::collection&) {
        fprintf(stdout, "menuu %s\n", VERSION);
        exit(EXIT_SUCCESS);
    });
    am.push_back("-lcfg|--load-config|/lcfg|/load-config|load-config", [](const menuu::argument_manager::collection&) {
        loadconfig = true;
    });
    am.push_back("-ncfg|--no-load-config|/ncfg|/no-load-config|no-load-config", [](const menuu::argument_manager::collection&) {
        loadconfig = false;
    });
    am.push_back("-x11|--x11|/x11|/x11|x11", [](const menuu::argument_manager::collection&) {
        protocol = 0;
        protocol_override = 1;
    });
    am.push_back("-wl|--wayland|/wl|/wayland|wayland", [](const menuu::argument_manager::collection& collection) {
        protocol = 1;
        protocol_override = 1;
    });
    am.push_back("-cf|--config-file|/cf|/config-file|config-file", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -c/--config flag requires a file to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        configfile = collection.arguments.at(++collection.index);
    });



    am.execute([](const std::string&) {});

    conf_init();

    am = menuu::argument_manager::argument_manager(argc, argv);
    am.push_back("-h|--help|/h|/help|help", [](const menuu::argument_manager::collection&) {});
    am.push_back("-v|--version|/v|/version|version", [](const menuu::argument_manager::collection&) {});
    am.push_back("-lcfg|--load-config|/lcfg|/load-config|load-config", [](const menuu::argument_manager::collection&) {});
    am.push_back("-ncfg|--no-load-config|/ncfg|/no-load-config|no-load-config", [](const menuu::argument_manager::collection&) {});
    am.push_back("-x11|--x11|/x11|/x11|x11", [](const menuu::argument_manager::collection&) {});
    am.push_back("-wl|--wayland|/wl|/wayland|wayland", [](const menuu::argument_manager::collection&) {});
    am.push_back("-cf|--config-file|/cf|/config-file|config-file", [](const menuu::argument_manager::collection&) {});
    am.push_back("-xrdb|--xrdb|/xrdb|/xrdb|xrdb", [](const menuu::argument_manager::collection&) {
        xresources = true;
    });
    am.push_back("-nxrdb|--no-xrdb|/nxrdb|/no-xrdb|no-xrdb", [](const menuu::argument_manager::collection&) {
        xresources = false;
    });


#if WAYLAND
    if (protocol) {
        if (connect_display(&state)) {
            protocol = false;
        }
    }

#if X11
    if (getenv("GNOME_SETUP_DISPLAY")) {
        protocol = false;
    }
#endif
#endif


#if X11
    if (xresources && !protocol) {
        XrmInitialize();
        load_xresources();
    }
#endif

    am = menuu::argument_manager::argument_manager(argc, argv);


    am.push_back("-h|--help|/h|/help|help", [](const menuu::argument_manager::collection&) {});
    am.push_back("-v|--version|/v|/version|version", [](const menuu::argument_manager::collection&) {});
    am.push_back("-lcfg|--load-config|/lcfg|/load-config|load-config", [](const menuu::argument_manager::collection&) {});
    am.push_back("-ncfg|--no-load-config|/ncfg|/no-load-config|no-load-config", [](const menuu::argument_manager::collection&) {});
    am.push_back("-ltm|--load-theme|/ltm|/load-theme|load-theme", [](const menuu::argument_manager::collection&) {});
    am.push_back("-nltm|--no-load-theme|/nltm|/no-load-theme|no-load-theme", [](const menuu::argument_manager::collection&) {});
    am.push_back("-lbi|--load-binds|/lbi|/load-binds|load-binds", [](const menuu::argument_manager::collection&) {});
    am.push_back("-nlbi|--no-load-binds|/nlbi|/no-load-binds|no-load-binds", [](const menuu::argument_manager::collection&) {});
    am.push_back("-x11|--x11|/x11|/x11|x11", [](const menuu::argument_manager::collection&) {});
    am.push_back("-wl|--wayland|/wl|/wayland|wayland", [](const menuu::argument_manager::collection&) {});
    am.push_back("-cf|--config-file|/cf|/config-file|config-file", [](menuu::argument_manager::collection&c) {c.index++;});
    am.push_back("-bf|--bind-file|/bf|/bind-file|bind-file", [](menuu::argument_manager::collection&c) {c.index++;});
    am.push_back("-tm|--theme-file|/tm|/theme-file|theme-file", [](menuu::argument_manager::collection&c) {c.index++;});
    am.push_back("-xrdb|--xrdb|/xrdb|/xrdb|xrdb", [](const menuu::argument_manager::collection&) {});
    am.push_back("-nxrdb|--no-xrdb|/nxrdb|/no-xrdb|no-xrdb", [](const menuu::argument_manager::collection&) {});


    am.push_back("-mh|--line-height|/mh|/line-height|line-height", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -mh/--line-height flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        lineheight = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-cw|--center-width|/cw|/center-width|center-width", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -cw/--center-width flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        centerwidth = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-l|--lines|/l|/lines|lines", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -l/--lines flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        lines = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-g|--columns|/g|/columns|columns", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -g/--columns flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        columns = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-ml|--min-lines|/ml|/min-lines|min-lines", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ml/--min-lines flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        minlines = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-cd|--cache-dir|/cd|/cache-dir|cache-dir", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -cd/--cache-dir flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        cachedir = collection.arguments.at(++collection.index);
    });
    am.push_back("-ix|--print-index|/ix|/print-index|print-index", [](menuu::argument_manager::collection&) {
        printindex = true;
    });
    am.push_back("-nix|--no-print-index|/nix|/no-print-index|no-print-index", [](menuu::argument_manager::collection&) {
        printindex = false;
    });
    am.push_back("-f|--fast|/f|/fast|fast", [](menuu::argument_manager::collection&) {
        fast = true;
    });
    am.push_back("-r|--incremental|/r|/incremental|incremental", [](menuu::argument_manager::collection&) {
        incremental = true;
    });
    am.push_back("-nr|--no-incremental|/nr|/no-incremental|no-incremental", [](menuu::argument_manager::collection&) {
        incremental = false;
    });
    am.push_back("-rm|--require-match|/rm|/require-match|require-match", [](menuu::argument_manager::collection&) {
        requirematch = true;
    });
    am.push_back("-nrm|--no-require-match|/nrm|/no-require-match|no-require-match", [](menuu::argument_manager::collection&) {
        requirematch = false;
    });
    am.push_back("-ma|--mark-items|/ma|/mark-items|mark-items", [](menuu::argument_manager::collection&) {
        mark = true;
    });
    am.push_back("-nma|--no-mark-items|/nma|/no-mark-items|no-mark-items", [](menuu::argument_manager::collection&) {
        mark = false;
    });
    am.push_back("-F|--fuzzy|/F|/fuzzy|fuzzy", [](menuu::argument_manager::collection&) {
        fuzzy = true;
    });
    am.push_back("-NF|--no-fuzzy|/NF|/no-fuzzy|no-fuzzy", [](menuu::argument_manager::collection&) {
        fuzzy = false;
    });
    am.push_back("-R|--regex|/R|/regex|regex", [](menuu::argument_manager::collection&) {
        regex = true;
    });
    am.push_back("-NR|--no-regex|/NR|/no-regex|no-regex", [](menuu::argument_manager::collection&) {
        regex = false;
    });
    am.push_back("-P|--password|/P|/password|password", [](menuu::argument_manager::collection&) {
        passwd = true;
    });
    am.push_back("-nP|--no-password|/nP|/no-password|no-password", [](menuu::argument_manager::collection&) {
        passwd = false;
    });
    am.push_back("-p|--prompt|/p|/prompt|prompt", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -p/--prompt flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        prompt = collection.arguments.at(++collection.index);
    });
    am.push_back("-pt|--pretext|/pt|/pretext|pretext", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -pt/--pretext flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        pretext = collection.arguments.at(++collection.index);
    });
    am.push_back("-It|--input|/It|/input|input", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -It/--input flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        input = collection.arguments.at(++collection.index);
    });
    am.push_back("-ip|--indent|/ip|/indent|indent", [](menuu::argument_manager::collection&) {
        indentitems = true;
    });
    am.push_back("-nip|--no-indent|/nip|/no-indent|no-indent", [](menuu::argument_manager::collection&) {
        indentitems = false;
    });
    am.push_back("-ci|--color-items|/ci|/color-items|color-items", [](menuu::argument_manager::collection&) {
        coloritems = true;
    });
    am.push_back("-nci|--no-color-items|/nci|/no-color-items|no-color-items", [](menuu::argument_manager::collection&) {
        coloritems = false;
    });
    am.push_back("-sgr|--sgr|/sgr|/sgr|sgr", [](menuu::argument_manager::collection&) {
        sgr = true;
    });
    am.push_back("-nsgr|--no-sgr|/nsgr|/no-sgr|no-sgr", [](menuu::argument_manager::collection&) {
        sgr = false;
    });
    am.push_back("-a|--alpha|/a|/alpha|alpha", [](menuu::argument_manager::collection&) {
        alpha = true;
    });
    am.push_back("-na|--no-alpha|/na|/no-alpha|no-alpha", [](menuu::argument_manager::collection&) {
        alpha = false;
    });
    am.push_back("-tp|--allow-typing|/tp|/allow-typing|allow-typing", [](menuu::argument_manager::collection&) {
        type = true;
    });
    am.push_back("-nt|--no-allow-typing|/nt|/no-allow-typing|no-allow-typing", [](menuu::argument_manager::collection&) {
        type = false;
    });
    am.push_back("-ol|--override-lines|/ol|/override-lines|override-lines", [](menuu::argument_manager::collection&) {
        overridelines = true;
    });
    am.push_back("-nol|--no-override-lines|/nol|/no-override-lines|no-override-lines", [](menuu::argument_manager::collection&) {
        overridelines = false;
    });
    am.push_back("-oc|--override-columns|/oc|/override-columns|override-columns", [](menuu::argument_manager::collection&) {
        overridecolumns = true;
    });
    am.push_back("-noc|--no-override-columns|/noc|/no-override-columns|no-override-columns", [](menuu::argument_manager::collection&) {
        overridecolumns = false;
    });
    am.push_back("-x|--x-position|/x|/x-position|x-position", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -x/--x-position flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        xpos = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-y|--y-position|/y|/y-position|y-position", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -y/--y-position flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        ypos = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-n|--preselect|/n|/preselect|preselect", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -n/--preselect flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        preselected = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-z|--width|/z|/width|width", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -z/--width flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        menuwidth = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-nmt|--normal-mode-text|/nmt|/normal-mode-text|normal-mode-text", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nmt/--normal-mode-text flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        normtext = collection.arguments.at(++collection.index);
    });
    am.push_back("-imt|--insert-mode-text|/imt|/insert-mode-text|insert-mode-text", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -imt/--insert-mode-text flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        instext = collection.arguments.at(++collection.index);
    });
    am.push_back("-clon|--caps-lock-on-text|/clon|/caps-lock-on-text|caps-lock-on-text", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -clon/--caps-lock-on-text flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        capslockontext = collection.arguments.at(++collection.index);
    });
    am.push_back("-clof|--caps-lock-off-text|/clof|/caps-lock-off-text|caps-lock-off-text", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -clof/--caps-lock-off-text flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        capslockofftext = collection.arguments.at(++collection.index);
    });
    am.push_back("-bw|--border-width|/bw|/border-width|border-width", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -bw/--border-width flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        borderwidth = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-sort|--sort|/sort|/sort|sort", [](menuu::argument_manager::collection&) {
        sortmatches = true;
    });
    am.push_back("-nsort|--no-sort|/nsort|/no-sort|no-sort", [](menuu::argument_manager::collection&) {
        sortmatches = false;
    });
    am.push_back("-pri|--priority|/pri|/priority|priority", [](menuu::argument_manager::collection& collection) {




        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -p/--priority flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        const auto& items = tokenize(collection.arguments.at(++collection.index), ",");


        const auto length = items.size();
        hpitems = new char*[length];
        for (size_t i = 0; i < length; ++i) {
            hpitems[i] = strdup(items.at(i).c_str());
        }

        hplength = static_cast<int>(length);
    });
    am.push_back("-s|--case-sensitive|/s|/case-sensitive|case-sensitive", [](menuu::argument_manager::collection&) {
        casesensitive = true;
    });
    am.push_back("-ncs|--no-case-sensitive|/ncs|/no-case-sensitive|no-case-sensitive", [](menuu::argument_manager::collection&) {
        casesensitive = false;
    });
    am.push_back("-ci|--case-insensitive|/ci|/case-insensitive|case-insensitive", [](menuu::argument_manager::collection&) {
        casesensitive = false;
    });
    am.push_back("-nm|--normal|/nm|/normal|normal", [](menuu::argument_manager::collection&) {
        mode = 0;
    });
    am.push_back("-im|--insert|/im|/insert|insert", [](menuu::argument_manager::collection&) {
        mode = 1;
    });
    am.push_back("-t|--top|/t|/top|top", [](menuu::argument_manager::collection&) {
        menuposition = 1;
    });
    am.push_back("-b|--bottom|/b|/bottom|bottom", [](menuu::argument_manager::collection&) {
        menuposition = 0;
    });
    am.push_back("-c|--center|/c|/center|center", [](menuu::argument_manager::collection&) {
        menuposition = 2;
    });
    am.push_back("-itt|--item-top|/itt|/item-top|item-top", [](menuu::argument_manager::collection&) {
        itemposition = 1;
    });
    am.push_back("-itb|--item-bottom|/itb|/item-bottom|item-bottom", [](menuu::argument_manager::collection&) {
        itemposition = 0;
    });
    am.push_back("-L|--layout|/L|/layout|layout", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -L/--layout flag requires a layout to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        layout_spec = collection.arguments.at(++collection.index);
    });
    am.push_back("-M|--module|/M|/module|module", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -M/--module flag requires a Python file to be specified.\n";
            std::exit(EXIT_FAILURE);
        }


        if (!py_run_file(collection.arguments.at(++collection.index))) {
            std::exit(EXIT_FAILURE);
        }
    });
    am.push_back("-m|--monitor|/m|/monitor|monitor", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -m/--monitor flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        mon = stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-w|--embed|/w|/embed|embed", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -w/--embed flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

#if X11
        x11.embed = collection.arguments.at(++collection.index);
#else
        ++collection.index;
#endif
    });
    am.push_back("-H|--hist-file|/H|/hist-file|hist-file", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -H/--hist-file flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        histfile = collection.arguments.at(++collection.index);
    });
    am.push_back("-lf|--list-file|/lf|/list-file|list-file", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -lf/--list-file flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        listfile = collection.arguments.at(++collection.index);
    });
    am.push_back("-ig|--image-gaps|/ig|/image-gaps|image-gaps", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ig/--image-gaps flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        imagegaps = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-txp|--text-padding|/txp|/text-padding|text-padding", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -txp/--text-padding flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        textpadding = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-lp|--vertical-padding|/lp|/vertical-padding|vertical-padding", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -lp/--vertical-padding flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        menupaddingv = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-hp|--horizontal-padding|/hp|/horizontal-padding|horizontal-padding", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -hp/--horizontal-padding flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        menupaddingh = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-vem|--vertical-margin|/vem|/vertical-margin|vertical-margin", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -vem/--vertical-margin flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        menumarginv = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-hom|--horizontal-margin|/hom|/horizontal-margin|horizontal-margin", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -hom/--horizontal-margin flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        menumarginh = std::stoi(collection.arguments.at(++collection.index));
    });
    am.push_back("-la|--left-arrow-symbol|/la|/left-arrow-symbol|left-arrow-symbol", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -la/--left-arrow-symbol flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        leftarrow = collection.arguments.at(++collection.index);
    });
    am.push_back("-ra|--right-arrow-symbol|/ra|/right-arrow-symbol|right-arrow-symbol", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ra/--right-arrow-symbol flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        rightarrow = collection.arguments.at(++collection.index);
    });
    am.push_back("-is|--image-size|/is|/image-size|image-size", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -is/--image-size flag requires a value to be specified. Either WIDTHxHEIGHT or SIZE.\n";
            std::exit(EXIT_FAILURE);
        }


        const auto& items = tokenize(collection.arguments.at(++collection.index), "x");
        if (items.size() != 2) {
            try {
                imagewidth = imageheight = std::stoi(collection.arguments.at(collection.index));
            } catch (const std::invalid_argument&) {
                std::cerr << "The -is/--image-size flag requires a value to be specified. The argument specified is invalid. Either WIDTHxHEIGHT or SIZE.\n";
                std::exit(EXIT_FAILURE);
            }
        } else {
            imagewidth = std::stoi(items.at(0));
            imageheight = std::stoi(items.at(1));
        }
    });
    am.push_back("-it|--image-top|/it|/image-top|image-top", [](menuu::argument_manager::collection&) {
        imageposition = 0;
    });
    am.push_back("-ib|--image-bottom|/ib|/image-bottom|image-bottom", [](menuu::argument_manager::collection&) {
        imageposition = 1;
    });
    am.push_back("-ic|--image-center|/ic|/image-center|image-center", [](menuu::argument_manager::collection&) {
        imageposition = 2;
    });
    am.push_back("-itc|--image-topcenter|/itc|/image-topcenter|image-topcenter", [](menuu::argument_manager::collection&) {
        imageposition = 3;
    });
    am.push_back("-di|--display-icons|/di|/display-icons|display-icons", [](menuu::argument_manager::collection&) {
        displayicons = true;
    });
    am.push_back("-df|--display-image|/df|/display-image|display-image", [](menuu::argument_manager::collection&) {
        displayimage = true;
    });
    am.push_back("-ndi|--no-display-icons|/ndi|/no-display-icons|no-display-icons", [](menuu::argument_manager::collection&) {
        displayicons = false;
    });
    am.push_back("-ndf|--no-display-image|/ndf|/no-display-image|no-display-image", [](menuu::argument_manager::collection&) {
        displayimage = false;
    });
    am.push_back("-ir|--image-resize|/ir|/image-resize|image-resize", [](menuu::argument_manager::collection&) {
        imageresize = true;
    });
    am.push_back("-nir|--no-image-resize|/nir|/no-image-resize|no-image-resize", [](menuu::argument_manager::collection&) {
        imageresize = false;
    });
    am.push_back("-wm|--managed|/wm|/managed|managed", [](menuu::argument_manager::collection&) {
        managed = true;
    });
    am.push_back("-nwm|--unmanaged|/nwm|/unmanaged|unmanaged", [](menuu::argument_manager::collection&) {
        managed = false;
    });
    am.push_back("-gk|--grab-keyboard|/gk|/grab-keyboard|grab-keyboard", [](menuu::argument_manager::collection&) {
        grabkeyboard = true;
    });
    am.push_back("-ngk|--no-grab-keyboard|/ngk|/no-grab-keyboard|no-grab-keyboard", [](menuu::argument_manager::collection&) {
        grabkeyboard = false;
    });
    am.push_back("-fn|--font|/fn|/font|font", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -fn/--font flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        font = collection.arguments.at(++collection.index);
    });
    am.push_back("-nif|--normal-item-foreground|/nif|/normal-item-foreground|normal-item-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nif/--normal-item-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-nib|--normal-item-background|/nib|/normal-item-background|normal-item-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nib/--normal-item-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-nnif|--normal-next-item-foreground|/nnif|/normal-next-item-foreground|normal-next-item-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nnif/--normal-next-item-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormfg2 = collection.arguments.at(++collection.index);
    });
    am.push_back("-nnib|--normal-next-item-background|/nnib|/normal-next-item-background|normal-next-item-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nnib/--normal-next-item-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormbg2 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sif|--selected-item-foreground|/sif|/selected-item-foreground|selected-item-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sif/--selected-item-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemselfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-sib|--selected-item-background|/sib|/selected-item-background|selected-item-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sib/--selected-item-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemselbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-npf|--normal-item-priority-foreground|/npf|/normal-item-priority-foreground|normal-item-priority-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -npf/--normal-item-priority-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormprifg = collection.arguments.at(++collection.index);
    });
    am.push_back("-npb|--normal-item-priority-background|/npb|/normal-item-priority-background|normal-item-priority-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -npb/--normal-item-priority-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormpribg = collection.arguments.at(++collection.index);
    });
    am.push_back("-spf|--selected-item-priority-foreground|/spf|/selected-item-priority-foreground|selected-item-priority-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -spf/--selected-item-priority-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemselprifg = collection.arguments.at(++collection.index);
    });
    am.push_back("-spb|--selected-item-priority-background|/spb|/selected-item-priority-background|selected-item-priority-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -spb/--selected-item-priority-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemselpribg = collection.arguments.at(++collection.index);
    });
    am.push_back("-pfg|--prompt-foreground|/pfg|/prompt-foreground|prompt-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -pfg/--prompt-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_promptfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-pbg|--prompt-background|/pbg|/prompt-background|prompt-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -pbg/--prompt-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_promptbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-ifg|--input-foreground|/ifg|/input-foreground|input-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ifg/--input-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_inputfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-ibg|--input-background|/ibg|/input-background|input-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ibg/--input-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_inputbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-ptfg|--pretext-foreground|/ptfg|/pretext-foreground|pretext-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ptfg/--pretext-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_pretextfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-ptbg|--pretext-background|/ptbg|/pretext-background|pretext-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -ptbg/--pretext-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_pretextbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-mnbg|--menu-background|/mnbg|/menu-background|menu-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -mnbg/--menu-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_menu = collection.arguments.at(++collection.index);
    });
    am.push_back("-nhf|--normal-highlight-foreground|/nhf|/normal-highlight-foreground|normal-highlight-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nhf/--normal-highlight-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_hlnormfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-nhb|--normal-highlight-background|/nhb|/normal-highlight-background|normal-highlight-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nhb/--normal-highlight-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_hlnormbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-shf|--selected-highlight-foreground|/shf|/selected-highlight-foreground|selected-highlight-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -shf/--selected-highlight-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_hlselfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-shb|--selected-highlight-background|/shb|/selected-highlight-background|selected-highlight-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -shb/--selected-highlight-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_hlselbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-nfg|--number-foreground|/nfg|/number-foreground|number-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nfg/--number-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_numfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-nbg|--number-background|/nbg|/number-background|number-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nbg/--number-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_numbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-mfg|--mode-foreground|/mfg|/mode-foreground|mode-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -mfg/--mode-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_modefg = collection.arguments.at(++collection.index);
    });
    am.push_back("-mbg|--mode-background|/mbg|/mode-background|mode-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -mbg/--mode-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_modebg = collection.arguments.at(++collection.index);
    });
    am.push_back("-laf|--left-arrow-foreground|/laf|/left-arrow-foreground|left-arrow-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -laf/--left-arrow-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_larrowfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-raf|--right-arrow-foreground|/raf|/right-arrow-foreground|right-arrow-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -raf/--right-arrow-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_rarrowfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-lab|--left-arrow-background|/lab|/left-arrow-background|left-arrow-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -lab/--left-arrow-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_larrowbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-rab|--right-arrow-background|/rab|/right-arrow-background|right-arrow-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -rab/--right-arrow-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_rarrowbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-cfc|--caret-foreground|/cfc|/caret-foreground|caret-foreground", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -cfc/--caret-foreground flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_caretfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-cbc|--caret-background|/cbc|/caret-background|caret-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -cbc/--caret-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_caretbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-bc|--border-background|/bc|/border-background|border-background", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -bc/--border-background flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_border = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr0|--sgr0|/sgr0|/sgr0|sgr0", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr0/--sgr0 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr1 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr1|--sgr1|/sgr1|/sgr1|sgr1", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr1/--sgr1 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr1 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr2|--sgr2|/sgr2|/sgr2|sgr2", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr2/--sgr2 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr2 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr3|--sgr3|/sgr3|/sgr3|sgr3", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr3/--sgr3 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr3 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr4|--sgr4|/sgr4|/sgr4|sgr4", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr4/--sgr4 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr4 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr5|--sgr5|/sgr5|/sgr5|sgr5", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr5/--sgr5 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr5 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr6|--sgr6|/sgr6|/sgr6|sgr6", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr6/--sgr6 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr6 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr7|--sgr7|/sgr7|/sgr7|sgr7", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr7/--sgr7 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr7 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr8|--sgr8|/sgr8|/sgr8|sgr8", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr8/--sgr8 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr8 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr9|--sgr9|/sgr9|/sgr9|sgr9", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr9/--sgr9 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr9 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr10|--sgr10|/sgr10|/sgr10|sgr10", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr10/--sgr10 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr10 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr11|--sgr11|/sgr11|/sgr11|sgr11", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr11/--sgr11 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr11 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr12|--sgr12|/sgr12|/sgr12|sgr12", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr12/--sgr12 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr12 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr13|--sgr13|/sgr13|/sgr13|sgr13", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr13/--sgr13 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr13 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr14|--sgr14|/sgr14|/sgr14|sgr14", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr14/--sgr14 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr14 = collection.arguments.at(++collection.index);
    });
    am.push_back("-sgr15|--sgr15|/sgr15|/sgr15|sgr15", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sgr15/--sgr15 flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_sgr15 = collection.arguments.at(++collection.index);
    });
    am.push_back("-S", [](menuu::argument_manager::collection&) {
        sortmatches = false;
    });
    am.push_back("-i", [](menuu::argument_manager::collection&) {
        casesensitive = false;
    });


    am.push_back("-nb", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nb flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_menu = collection.arguments.at(++collection.index);
    });
    am.push_back("-nf", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -nf flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemnormfg = collection.arguments.at(++collection.index);
    });
    am.push_back("-sb", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sb flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemselbg = collection.arguments.at(++collection.index);
    });
    am.push_back("-sf", [](menuu::argument_manager::collection& collection) {
        if (collection.arguments.size() <= collection.index + 1) {
            std::cerr << "The -sf flag requires a value to be specified.\n";
            std::exit(EXIT_FAILURE);
        }

        col_itemselfg = collection.arguments.at(++collection.index);
    });

    am.execute([](const std::string& arg) {
        std::cerr << "Unknown argument(s) provided: " << arg << "\n";
        std::exit(EXIT_FAILURE);
    });
}

void usage(int status) {

    fputs("menuu ", status ? stderr : stdout);
    fputs(VERSION, status ? stderr : stdout);
    fputs(": fancy dynamic menu\n\n"
            "- Arguments -\n"
            "menuu -mh,      --line-height <height>                      Set menuu line height to <height>\n"
            "menuu -cw,      --center-width <width>                      Set width to <width> when centered\n"
            "menuu -l,       --lines <line>                              Set line count to stdin\n"
            "menuu -g,       --columns <grid>                            Set the number of grids to <grid>\n"
            "menuu -ml,      --min-lines <lines>                         Minimum number of lines allowed\n"
            "menuu -cd,      --cache-dir <dir>                           Set cache directory to <dir>\n"
            "menuu -ix,      --print-index                               Print index instead of actual text\n"
            "menuu -nix,     --no-print-index                            Don't print index instead of actual text\n"
            "menuu -f,       --fast                                      Grabs keyboard before reading stdin\n"
            "menuu -r,       --incremental                               Print text every time a key is pressed\n"
            "menuu -nr,      --no-incremental                            Don't print text every time a key is pressed\n"
            "menuu -rm,      --require-match                             Require that input text matches an item\n"
            "menuu -nrm,     --no-require-match                          Don't require that input text matches an item\n"
            "menuu -ma,      --mark-items                                Allow marking/selecting multiple items\n"
            "menuu -nma,     --no-mark-items                             Don't allow marking/selecting multiple items\n"
            "menuu -F,       --fuzzy                                     Enable fuzzy matching\n"
            "menuu -NF,      --no-fuzzy                                  Disable fuzzy matching\n"
            "menuu -R,       --regex                                     Enable regex matching\n"
            "menuu -NR,      --no-regex                                  Disable regex matching\n"
            "menuu -P,       --password                                  Hide characters\n"
            "menuu -nP,      --no-password                               Don't hide characters\n"
            "menuu -p,       --prompt <text>                             Set menuu prompt text to <text>\n"
            "menuu -pt,      --pretext <text>                            Set menuu pretext to <text>\n"
            "menuu -It,      --input <text>                              Set initial input text to <text>\n"
            "menuu -ip,      --indent                                    Indent items to prompt width\n"
            "menuu -nip,     --no-indent                                 Don't indent items to prompt width\n"
            "menuu -ci,      --color-items                               Color items\n"
            "menuu -nci,     --no-color-items                            Don't color items\n"
            "menuu -sgr,     --sgr                                       Interpret SGR sequences\n"
            "menuu -nsgr,    --no-sgr                                    Display SGR sequences as text\n"
            "menuu -a,       --alpha                                     Enable alpha\n"
            "menuu -na,      --no-alpha                                  Disable alpha\n"
            "menuu -tp,      --allow-typing                              Allow the user to type\n"
            "menuu -nt,      --no-allow-typing                           Don't allow typing, the user must select an option\n"
            "menuu -ol,      --override-lines                            Allow keybinds to override lines\n"
            "menuu -oc,      --override-columns                          Allow keybinds to override columns\n"
            "menuu -nol,     --no-override-lines                         Don't allow keybinds to override lines\n"
            "menuu -noc,     --no-override-columns                       Don't allow keybinds to override columns\n"
            , status ? stderr : stdout);

    fputs(
            "menuu -x,       --x-position <x offset>                     Offset menuu x position by <x offset> (X11 and Windows only)\n"
            "menuu -y,       --y-position <y offset>                     Offset menuu y position by <y offset> (X11 and Windows only)\n"
            "menuu -n,       --preselect <line>                          Preselect <line> in the list of items\n"
            "menuu -z,       --width <width>                             Width of the menuu window\n"
            "menuu -nmt,     --normal-mode-text <text>                   Set normal mode text to <text>\n"
            "menuu -imt,     --insert-mode-text <text>                   Set insert mode text to <text>\n"
            "menuu -clon,    --caps-lock-on-text <text>                  Set caps lock on text to <text>\n"
            "menuu -clof,    --caps-lock-off-text <text>                 Set caps lock off text to <text>\n"
            "menuu -bw,      --border-width <width>                      Set width of the border to <width>. 0 will disable the border (X11 and Windows only)\n"
            "menuu -so,      --sort                                      Sort matches\n"
            "menuu -nso,     --no-sort                                   Don't sort matches\n"
            "menuu -pri,     --priority <pri1,pri2,pri3>                 Specify a list of items that take priority\n"
            "menuu -s,       --case-sensitive                            Use case-sensitive matching\n"
            "menuu -ns,      --case-insensitive                          Use case-insensitive matching\n"
            "menuu -nm,      --normal                                    Start menuu in normal mode\n"
            "menuu -im,      --insert                                    Start menuu in insert mode\n"
            "menuu -t,       --top                                       Position menuu at the top of the screen\n"
            "menuu -b,       --bottom                                    Position menuu at the bottom of the screen\n"
            "menuu -c,       --center                                    Position menuu at the center of the screen\n"
            "menuu -itt,     --item-top                                  Position items above all other elements\n"
            "menuu -itb,     --item-bottom                               Position items below all other elements\n"
            , status ? stderr : stdout);


    fputs(
            "menuu -L,       --layout <layout>                           What to show and where, e.g. 'row(prompt, input(grow=1), items)'\n"
            "menuu -M,       --module <file.py>                          Run a Python file that defines modules for use in a layout\n"
            "menuu -xrdb,    --xrdb                                      Load .Xresources on runtime (X11 only)\n"
            "menuu -nxrdb,   --no-xrdb                                   Don't load .Xresources on runtime (X11 only)\n"
            "menuu -m,       --monitor <monitor>                         Specify a monitor to run menuu on (X11 and Windows only)\n"
            "menuu -w,       --embed <window id>                         Embed menuu inside <window id> (X11 only)\n"
            "menuu -H,       --hist-file <hist file>                     Specify a file to save the history to\n"
            "menuu -lf,      --list-file <list file>                     Specify a file to load entries from\n"
            "menuu -ig,      --image-gaps <gaps>                         Set image gaps to <gaps>\n"
            "menuu -txp,     --text-padding <padding>                    Set text padding to <padding>\n"
            "menuu -lp,      --vertical-padding <padding>                Set the vertical padding to <padding>\n"
            "menuu -hp,      --horizontal-padding <padding>              Set the horizontal padding to <padding>\n"
            "menuu -vem,     --vertical-margin <margin>                  Set the vertical margin to <margin>\n"
            "menuu -hom,     --horizontal-margin <margin>                Set the horizontal margin to <margin>\n"
            "menuu -la,      --left-arrow-symbol <symbol>                Set the left arrow to <symbol>\n"
            "menuu -ra,      --right-arrow-symbol <symbol>               Set the right arrow to <symbol>\n"
            , status ? stderr : stdout);


    fputs(
            "menuu -is,      --image-size <size>                         Set image size to <size>\n"
            "menuu -it,      --image-top                                 Position the image at the top\n"
            "menuu -ib,      --image-bottom                              Position the image at the bottom\n"
            "menuu -ic,      --image-center                              Position the image in the center\n"
            "menuu -itc,     --image-topcenter                           Position the image in the top center\n"
            "menuu -di,      --display-icons                             Display the images as icons\n"
            "menuu -df,      --display-image                             Display the images as images in the image pane\n"
            "menuu -ndi,     --no-display-icons                          Don't display the images as icons\n"
            "menuu -ndf,     --no-display-image                          Don't display the images as images in the image pane\n"
            "menuu -ir,      --image-resize                              Allow menuu to resize itself to fit the image\n"
            "menuu -nir,     --no-image-resize                           Don't allow menuu to resize itself to fit the image\n"
            , status ? stderr : stdout);


    fputs(
            "menuu -wm,      --managed, --x11-client                     Spawn menuu as a window manager controlled client/window (X11 and Windows only)\n"
            "menuu -nwm,     --unmanaged                                 Don't spawn menuu as a window manager controlled client/window (X11 and Windows only)\n"
            "menuu -gk,      --grab-keyboard                             Grab keyboard on runtime\n"
            "menuu -ngk,     --no-grab-keyboard                          Don't grab keyboard on runtime\n"
            "menuu -cf,      --config-file <file>                        Set config file to load to <file>\n"
            "menuu -lcfg,    --load-config                               Load menuu configuration (~/.config/menuu/menuu.conf)\n"
            "menuu -ncfg,    --no-load-config                            Don't load menuu configuration (~/.config/menuu/menuu.conf)\n"
            "menuu -bf,      --bind-file <file>                          Exclusively load binds from <file>\n"
            "menuu -lbi,     --load-binds                                Load menuu binds (~/.config/menuu/binds.conf)\n"
            "menuu -nlbi,    --no-load-binds                             Don't load menuu binds (~/.config/menuu/binds.conf)\n"
            "menuu -tm,      --theme-file <theme>                             Load theme <theme>\n"
            "menuu -ltm,     --load-theme                                Load theme\n"
            "menuu -nltm,    --no-load-theme                             Don't load theme\n"
            "menuu -x11,     --x11                                       Run menuu in X11 mode\n"
            "menuu -wl,      --wayland                                   Run menuu in Wayland mode\n"
            "\n", status ? stderr : stdout);


    fputs(
            "- Appearance arguments -\n"
            "menuu -fn,      --font  <font>                              Set the menuu font to <font>\n"
            "menuu -nif,     --normal-item-foreground <color>            Set the normal item foreground color\n"
            "menuu -nib,     --normal-item-background <color>            Set the normal item background color\n"
            "menuu -nnif,    --normal-next-item-foreground <color>       Set the normal next item foreground color\n"
            "menuu -nnib,    --normal-next-item-background <color>       Set the normal next item background color\n"
            "menuu -sif,     --selected-item-foreground <color>          Set the selected item foreground color\n"
            "menuu -sib,     --selected-item-background <color>          Set the selected item background color\n"
            "menuu -npf,     --normal-item-priority-foreground <color>   Set the normal item (high priority) foreground color\n"
            "menuu -npb,     --normal-item-priority-background <color>   Set the normal item (high priority) background color\n"
            "menuu -spf,     --selected-item-priority-foreground <color> Set the selected item (high priority) foreground color\n"
            "menuu -spb,     --selected-item-priority-background <color> Set the selected item (high priority) background color\n"
            "menuu -pfg,     --prompt-foreground <color>                 Set the prompt foreground color\n"
            "menuu -pbg,     --prompt-background <color>                 Set the prompt background color\n"
            "menuu -ifg,     --input-foreground <color>                  Set input foreground color\n"
            "menuu -ibg,     --input-background <color>                  Set input background color\n"
            "menuu -ptfg,    --pretext-foreground <color>                Set pretext foreground color\n"
            "menuu -ptbg,    --pretext-background <color>                Set pretext background color\n"
            "menuu -mnbg,    --menu-background <color>                   Set the menu background color\n"
            "menuu -nhf,     --normal-highlight-foreground <color>       Set the normal highlight foreground color\n"
            "menuu -nhb,     --normal-highlight-background <color>       Set the normal highlight background color\n"
            "menuu -shf,     --selected-highlight-foreground <color>     Set the selected highlight foreground color\n"
            "menuu -shb,     --selected-highlight-background <color>     Set the selected highlight background color\n"
            "menuu -nfg,     --number-foreground <color>                 Set the foreground color for the match count\n"
            "menuu -nbg,     --number-background <color>                 Set the background color for the match count\n"
            "menuu -mfg,     --mode-foreground <color>                   Set the foreground color for the mode indicator\n"
            "menuu -mbg,     --mode-background <color>                   Set the background color for the mode indicator\n"
            "menuu -laf,     --left-arrow-foreground <color>             Set the left arrow foreground color\n"
            "menuu -raf,     --right-arrow-foreground <color>            Set the right arrow foreground color\n"
            "menuu -lab,     --left-arrow-background <color>             Set the left arrow background color\n"
            "menuu -rab,     --right-arrow-background <color>            Set the right arrow background color\n"
            "menuu -cfc,     --caret-foreground <color>                  Set the caret foreground color\n"
            "menuu -cbc,     --caret-background <color>                  Set the caret background color\n"
            "menuu -bc,      --border-background <color>                 Set the border color\n"
            , status ? stderr : stdout);


    fputs(
            "menuu -sgr0,    --sgr0 <color>                              Set the SGR 0 color\n"
            "menuu -sgr1,    --sgr1 <color>                              Set the SGR 1 color\n"
            "menuu -sgr2,    --sgr2 <color>                              Set the SGR 2 color\n"
            "menuu -sgr3,    --sgr3 <color>                              Set the SGR 3 color\n"
            "menuu -sgr4,    --sgr4 <color>                              Set the SGR 4 color\n"
            "menuu -sgr5,    --sgr5 <color>                              Set the SGR 5 color\n"
            "menuu -sgr6,    --sgr6 <color>                              Set the SGR 6 color\n"
            "menuu -sgr7,    --sgr7 <color>                              Set the SGR 7 color\n"
            "menuu -sgr8,    --sgr8 <color>                              Set the SGR 8 color\n"
            "menuu -sgr9,    --sgr9 <color>                              Set the SGR 9 color\n"
            "menuu -sgr10,   --sgr10 <color>                             Set the SGR 10 color\n"
            "menuu -sgr11,   --sgr11 <color>                             Set the SGR 11 color\n"
            "menuu -sgr12,   --sgr12 <color>                             Set the SGR 12 color\n"
            "menuu -sgr13,   --sgr13 <color>                             Set the SGR 13 color\n"
            "menuu -sgr14,   --sgr14 <color>                             Set the SGR 14 color\n"
            "menuu -sgr15,   --sgr15 <color>                             Set the SGR 15 color\n"
            "\n", status ? stderr : stdout);


    fputs(
            "- dmenu compatibility -\n"
            "menuu -S                                                    Don't sort matches\n"
            "menuu -i                                                    Use case-insensitive matching\n"
            "menuu -nb <color>                                           Set the normal background color\n"
            "menuu -nf <color>                                           Set the normal foreground color\n"
            "menuu -sb <color>                                           Set the selected background color\n"
            "menuu -sf <color>                                           Set the selected foreground color\n"
            "\n"
            "See the menuu(1) man page for more information.\n"
            , status ? stderr : stdout);

    exit(status);
}
