# libmenuu
# Helpers for describing what menuu shows. They only build plain dicts, so everything here can also be written
# out by hand: Row(Prompt(), Input(grow=1)) is {"type": "row", "children": [{"type": "prompt"}, {"type": "input", "grow": 1}]}.
#
#   import menuu
#   from libmenuu.layout import *
#
#   menuu.set_layout(
#       Column(
#           Row(Prompt(), Input(grow=1), MatchCount(), Mode(), Caps()),
#           Row(Image(), Items(lines=10, grow=1)),
#       )
#   )
#
# Properties every module understands:
#   grow     share of the leftover space (0 = only as much as it needs)
#   min/max  size limits along the row/column
#   align    start, center, end or stretch (across the row/column)
#   id       a name to find it by, e.g. for menuu.call("toggle_module", "clock")
#   visible  False to start hidden
#   when     a condition such as "lines>0" or "input_length>0 and not insert", checked on every draw. The module is
#            only part of the layout while it holds. Variables: lines, columns, has_matches, input_length, insert,
#            caps, images, selected.
# Row and Column also take gap and padding.
#
# Powerline: Mode(powerline="arrow"), Caps(powerline=False), Prompt(edge="left") ... The shape is on the right edge of
# modules before the stretching part of the row, and turned around on the left edge of the ones after it ("edge"
# overrides this). It blends into the neighbouring module's color.
#
# Your own modules are Python classes: menuu.Segment (colored text with powerline ends), menuu.Module, menuu.Label:
#
#   import time
#   menuu.set_layout(Row(Prompt(), Input(grow=1), menuu.Label(text=lambda: time.strftime("%H:%M"))))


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
