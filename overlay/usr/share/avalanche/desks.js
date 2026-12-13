// Invoked in KWin for one save or restore request. Never read window titles.
function current(w) {
    return w.normalWindow && !w.transient && !w.specialWindow && !w.onAllDesktops &&
        w.desktops.includes(workspace.currentDesktopForScreen(w.output)) && w.desktopFileName &&
        !String(w.desktopFileName).includes("ridge-desktop");
}
function rect(w) {
    return workspace.clientArea(KWin.MaximizeArea,w.output,workspace.currentDesktopForScreen(w.output));
}
function send(method,payload) {
    callDBus("org.avalanche.Desks","/Desks","org.avalanche.Desks",method,JSON.stringify(payload));
}
if (operation === "save") {
    send("Captured",workspace.windowList().filter(current).map(w=>{
        const a = rect(w), g = w.frameGeometry;
        return {app:String(w.desktopFileName), output:w.output.name,
          x:(g.x-a.x)/a.width,y:(g.y-a.y)/a.height,width:g.width/a.width,height:g.height/a.height};
    }));
} else {
    function place(w) {
        if (!current(w)) return;
        const idx = saved.findIndex(s => s.app === String(w.desktopFileName));
        if (idx < 0) return;
        const s = saved.splice(idx,1)[0];
        const screen = workspace.screens.find(o=>o.name===s.output) || workspace.activeScreen;
        const a = workspace.clientArea(KWin.MaximizeArea,screen,workspace.currentDesktopForScreen(screen));
        const width = Math.min(a.width,Math.max(160,Math.round(a.width*s.width)));
        const height = Math.min(a.height,Math.max(120,Math.round(a.height*s.height)));
        w.minimized = false;
        w.setMaximize(false,false);
        w.frameGeometry = {width,height,
            x:a.x+Math.min(a.width-width,Math.max(0,Math.round(a.width*s.x))),
            y:a.y+Math.min(a.height-height,Math.max(0,Math.round(a.height*s.y)))};
    }
    workspace.windowList().forEach(place);
    workspace.windowAdded.connect(place);
    send("Missing", saved.map(s=>s.app));
}
