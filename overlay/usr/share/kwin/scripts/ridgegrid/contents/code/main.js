// Maintain independent tiling choices for each desktop and display.
const grids = new Set();
const excluded = new Set();
const original = new Map();
function key(output) { return workspace.currentDesktopForScreen(output).id + "/" + output.name; }
function eligible(w) {
    return w.normalWindow && !w.transient && !w.specialWindow && !w.fullScreen &&
        !w.minimized && w.resizeable && w.moveable && !w.onAllDesktops &&
        w.desktops.includes(workspace.currentDesktopForScreen(w.output)) && !excluded.has(String(w.internalId));
}
function layout() {
    for (const screen of workspace.screens) {
        if (!grids.has(key(screen))) continue;
        const wins = workspace.windowList().filter(w => eligible(w) && w.output === screen);
        if (!wins.length) continue;
        const area = workspace.clientArea(KWin.MaximizeArea,screen,workspace.currentDesktopForScreen(screen));
        const cols = Math.ceil(Math.sqrt(wins.length * (area.width < area.height ? .65 : 1)));
        const gap = 8;
        let index = 0;
        for (let x=0; x<cols; x++) {
            const rows = Math.ceil((wins.length-index)/(cols-x));
            for (let y=0; y<rows; y++) {
                const w = wins[index++];
                const id = String(w.internalId);
                if (!original.has(id)) original.set(id,w.frameGeometry);
                w.setMaximize(false,false);
                w.frameGeometry = {x:Math.round(area.x + x*area.width/cols)+gap,
                    y:Math.round(area.y + y*area.height/rows)+gap,
                    width:Math.floor(area.width/cols)-2*gap,height:Math.floor(area.height/rows)-2*gap};
            }
        }
    }
}
function restore(w) {
    const id = String(w.internalId);
    if (original.has(id)) w.frameGeometry = original.get(id);
    original.delete(id);
}
function watch(w) {
    w.minimizedChanged.connect(layout);
    w.fullScreenChanged.connect(layout);
    w.desktopsChanged.connect(layout);
    w.outputChanged.connect(layout);
    layout();
}
workspace.windowList().forEach(watch);
workspace.windowAdded.connect(watch);
workspace.windowRemoved.connect(w => {
    original.delete(String(w.internalId));
    excluded.delete(String(w.internalId));
    layout();
});
workspace.currentDesktopChanged.connect(layout);
workspace.screensChanged.connect(layout);
registerShortcut("RidgeGrid","Toggle automatic tiling","Meta+Shift+T",function(){
    const screen = workspace.activeScreen;
    if (!grids.delete(key(screen))) grids.add(key(screen));
    else workspace.windowList().filter(w => w.output === screen &&
        w.desktops.includes(workspace.currentDesktopForScreen(w.output))).forEach(restore);
    layout();
});
registerShortcut("RidgeFloat","Float or tile active window","Meta+Shift+F",function(){
    const w = workspace.activeWindow;
    if (!w) return;
    const id = String(w.internalId);
    if (!excluded.delete(id)) { excluded.add(id); restore(w); }
    layout();
});
