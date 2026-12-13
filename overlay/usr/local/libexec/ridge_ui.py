"""Application-local GTK styling and reusable list/detail controls."""
from gi.repository import Gdk, Gtk

CSS = b"""
window, dialog, .background { background:#202024; color:#f3f3f5; }
headerbar { background:#303035; border:none; border-bottom:1px solid #18181b;
            padding:6px 10px; box-shadow:none; }
headerbar .title { font-size:14px; font-weight:600; }
label { text-shadow:none; }
.heading { font-size:23px; font-weight:700; }
.detail { color:#bdbdc7; font-size:13px; }
.group-title { font-size:14px; font-weight:600; }
button, entry, combobox button { background:#35353b; color:#f6f6f8; border:1px solid #494950;
    border-radius:8px; padding:6px 12px; min-height:20px; text-shadow:none; box-shadow:none; }
entry { background:#242429; }
button:hover { background:#47474e; }
button:active { background:#28282e; }
button:disabled, button:disabled label { color:#919199; background:#303035; }
button.suggested-action { background:#574778; border-color:#786598; color:white; }
button.suggested-action:hover { background:#705993; }
button.destructive-action { color:#ffaaa8; }
button:focus, entry:focus { border-color:#b7a7ed; }
.rail, .rail viewport, .rail list { background:#29292e; }
.rail row { border-radius:8px; margin:2px 8px; padding:11px 12px; }
.rail row:hover { background:#35353d; }
.rail row:selected { background:#404048; box-shadow:inset 3px 0 #c5b4ff; }
.surface, treeview.view { background:#2c2c31; color:#f5f5f7; }
.surface { border:1px solid #393940; border-radius:10px; padding:2px; }
.record { padding:12px 14px; }
separator { background:#414147; min-height:1px; }
treeview.view:selected { background:#494358; }
treeview header button { background:#343439; border-radius:0; border-width:0 0 1px; }
.positive { color:#83dfbc; }
"""
def style(widget, name):
    widget.get_style_context().add_class(name)
    return widget


def setup(window, title):
    Gtk.Settings.get_default().set_property("gtk-application-prefer-dark-theme", True)
    provider = Gtk.CssProvider()
    provider.load_from_data(CSS)
    Gtk.StyleContext.add_provider_for_screen(Gdk.Screen.get_default(), provider,
                                             Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION)
    header = Gtk.HeaderBar(title=title, show_close_button=True)
    window.set_titlebar(header)
    return header


def label(text, role="detail"):
    widget = Gtk.Label(label=text, xalign=0, wrap=True, max_width_chars=64)
    return style(widget, role)


def column(space=6, **kwargs):
    return Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=space, **kwargs)


def record(parent, title, description, icon=None):
    if parent.get_children():
        parent.add(Gtk.Separator())
    row = style(Gtk.Box(spacing=14), "record")
    if icon:
        row.add(Gtk.Image.new_from_icon_name(icon, Gtk.IconSize.LARGE_TOOLBAR))
    content = column(3)
    content.add(label(title, "group-title"))
    if description:
        content.add(label(description))
    row.pack_start(content, True, True, 0)
    parent.add(row)
    return row


class Navigator(Gtk.Box):
    def __init__(self):
        super().__init__()
        sidebar = style(column(6, width_request=198), "rail")
        self.add(sidebar)
        self.search = Gtk.SearchEntry(placeholder_text="Find a tool", margin=10)
        sidebar.add(self.search)
        self.items = Gtk.ListBox(selection_mode=Gtk.SelectionMode.SINGLE)
        sidebar.add(self.items)
        self.empty = label("No tools found")
        self.empty.set_margin_start(16)
        self.empty.set_no_show_all(True)
        sidebar.add(self.empty)
        self.stack = Gtk.Stack(transition_type=Gtk.StackTransitionType.CROSSFADE,
                               transition_duration=120, homogeneous=False)
        self.pack_start(self.stack, True, True, 0)
        self.items.connect("row-selected", self.select)
        self.search.connect("search-changed", self.filter)
        self.search.connect("stop-search", lambda entry: entry.set_text(""))

    def page(self, title, icon, terms, widget):
        row = Gtk.ListBoxRow()
        row.terms = (title+" "+terms).casefold()
        row.key = title
        line = Gtk.Box(spacing=10)
        line.add(Gtk.Image.new_from_icon_name(icon, Gtk.IconSize.MENU))
        line.add(label(title, "group-title"))
        row.add(line)
        self.stack.add_named(widget, title)
        self.items.add(row)
        if len(self.items.get_children()) == 1:
            self.items.select_row(row)

    def select(self, _, row):
        if row:
            self.stack.set_visible_child_name(row.key)

    def filter(self, entry):
        query = entry.get_text().casefold().strip()
        visible = []
        for row in self.items.get_children():
            match = query in row.terms
            row.set_visible(match)
            if match:
                visible.append(row)
        self.empty.set_visible(not visible)
        if visible and self.items.get_selected_row() not in visible:
            self.items.select_row(visible[0])
