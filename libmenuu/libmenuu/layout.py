




































def _node(kind, children=(), **props):
    node = {"type": kind, **props}
    if children:
        node["children"] = list(children)
    return node


def Row(*children, **props):
    return _node("row", children, **props)


def Column(*children, **props):
    return _node("column", children, **props)


def Prompt(**props):
    return _node("prompt", **props)


def Input(**props):
    """props: fixed (width of a one line menu), width, caret, pretext"""
    return _node("input", **props)


def Items(**props):
    """props: lines, columns, indent, arrows (or left_arrow/right_arrow), highlight, icons (an image in front of each item)"""
    return _node("items", **props)


def MatchCount(**props):
    return _node("match_count", **props)


def Mode(**props):
    return _node("mode", **props)


def Caps(**props):
    return _node("caps", **props)


def Image(**props):
    """props: size, gaps, position (0 top, 1 bottom, 2 center, 3 top center)"""
    return _node("image", **props)


def Text(text, **props):
    """Static text. props: fg, bg, markup. For text that changes, use menuu.Label."""
    return _node("text", text=text, **props)


def Spacer(**props):
    """Empty room. props: size"""
    return _node("spacer", **props)


__all__ = ["Row", "Column", "Prompt", "Input", "Items", "MatchCount", "Mode", "Caps", "Image", "Text", "Spacer"]
