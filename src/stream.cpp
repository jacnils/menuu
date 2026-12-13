

#include <stream.hpp>
#include <sort.hpp>
#include <menuu.hpp>
#include <filesystem>
#include <iostream>

void read_stdin() {
    char buf[sizeof strings.input_text], *p;
    size_t i, itemsiz = 0;
    unsigned int tmpmax = 0;

    if (passwd) {
        ctx.input_width = lines = 0;
        return;
    }

    if (!listfile.empty() && std::filesystem::is_regular_file(listfile)) {
        readfile();
        return;
    }

    int o = 0;


    for (i = 0; fgets(buf, sizeof buf, stdin); i++) {
        if (i + 1 >= itemsiz) {
            itemsiz += 256;
            if (!(items = static_cast<item*>(realloc(items, itemsiz * sizeof(*items)))))
                die("menuu: cannot realloc %zu bytes:", itemsiz * sizeof(*items));
        }
        if ((p = strchr(buf, '\n')))
            *p = '\0';
        if (!(items[i].raw_text = strdup(buf)))
            die("menuu: cannot strdup %u bytes:", strlen(buf) + 1);
        items[i].high_priority = arrayhas(hpitems, hplength, items[i].raw_text);
        const auto tmpmax = draw.get_font_manager().estimate_length(buf, true).first;
        if (tmpmax > ctx.input_width) {
            ctx.input_width = tmpmax;
        }

        items[i].index = i;

        if (parsemarkup(i)) {
            o = 1;
        }

        if (o) {
            ;
        }
    }



    if (items) {
        items[i].raw_text = nullptr;
        items[i].image = nullptr;
    }

    lines = MAX(MIN(lines, i), minlines);
}

void readfile() {
    if (passwd){
        ctx.input_width = lines = 0;
        return;
    }

    size_t len;
    static size_t c = 0;
    char *l;

    FILE *lf = fopen(listfile.c_str(), "r");

    if (!lf) return;

    items = nullptr;
    listsize = 0;

    for (;;) {
        l = nullptr;
        len = 0;

        if (-1 == menuu_getline(&l, &len, lf)) {
            if (ferror(lf)) die("menuu: failed to read file\n");
            free(l);
            break;
        }

        if (c == listsize) {
            c += 64 * sizeof(char*);
            list = static_cast<char**>(realloc(list, c));
            if (!list) die("menuu: failed to realloc memory");
        }

        strtok(l, "\n");
        list[listsize] = l;
        listsize++;
    }

    if (fclose(lf)) {
        die("menuu: failed to close file %s\n", listfile);
    }

    if (!list_items) {
        list_items = items;
        items = static_cast<item*>(calloc(listsize + 1, sizeof(struct item)));
        if (!items) die("menuu: cannot alloc memory\n");

        int i = 0;
        int o = 0;

        for (i = 0; i < listsize; i++) {
            items[i].raw_text = list[i];

            if (parsemarkup(i)) {
                o = 1;
            }

            if (o) {
                ;
            }
        }

        lines = MAX(columns == 1 ? i : MIN(i, lines), minlines);


        if (i == ctx.line_count) {
            ctx.list_changed = 0;
            ctx.line_count = i;
        } else {
            ctx.line_count = i;
            ctx.list_changed = 1;

#ifdef MENUU_WINDOWS
            resize_client();
#else

            if (!protocol) {
                resize_client();
            }
#endif
        }
    } else {
        free(items);
        items = list_items;
        list_items = nullptr;
    }
}



int parsemarkup(int index) {
    char *text = items[index].raw_text;
    size_t prefix = 0;

    items[index].image = nullptr;

    if (!strncmp("IMG:", text, strlen("IMG:"))) {
        prefix = strlen("IMG:");
    } else if (!strncmp("img://", text, strlen("img://"))) {
        prefix = strlen("img://");
    } else {
        return 0;
    }

    const char *tab = strchr(text + prefix, '\t');
    if (!tab) {
        return 0;
    }

    const size_t length = static_cast<size_t>(tab - (text + prefix));

    if (!(items[index].image = static_cast<char*>(malloc(length + 1)))) {
        fprintf(stderr, "menuu: cannot malloc %zu bytes\n", length + 1);
        return 0;
    }

    memcpy(items[index].image, text + prefix, length);
    items[index].image[length] = '\0';

    items[index].raw_text = const_cast<char*>(tab + 1);
    any_images = true;

    return 1;
}
