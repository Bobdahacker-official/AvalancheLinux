var bar = new Panel;
bar.location = "top";
bar.height = Math.max(32, Math.round(gridUnit * 1.85));
bar.floating = false;
var menu = bar.addWidget("org.kde.plasma.kickoff");
menu.currentConfigGroup = ["General"];
menu.writeConfig("icon", "avalanche-start");
bar.addWidget("org.kde.plasma.pager");
bar.addWidget("org.kde.plasma.panelspacer");
bar.addWidget("org.kde.plasma.systemtray");
var clock = bar.addWidget("org.kde.plasma.digitalclock");
clock.currentConfigGroup = ["Appearance"];
clock.writeConfig("showDate", false);
bar.addWidget("org.kde.plasma.showdesktop");

var dock = new Panel;
dock.location = "bottom";
dock.alignment = "center";
dock.height = Math.round(gridUnit * 3);
dock.floating = true;
dock.lengthMode = "fit";
var tasks = dock.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
tasks.writeConfig("launchers", [
  "applications:avalanche-start.desktop",
  "applications:org.kde.dolphin.desktop",
  "applications:org.mozilla.firefox-esr.desktop",
  "applications:thunderbird.desktop",
  "applications:libreoffice-writer.desktop",
  "applications:org.kde.elisa.desktop",
  "applications:org.kde.discover.desktop",
  "applications:systemsettings.desktop"
]);
var screens = desktopsForActivity(currentActivity());
for (var i=0; i<screens.length; ++i) {
  screens[i].wallpaperPlugin = "org.kde.image";
  screens[i].currentConfigGroup = ["Wallpaper", "org.kde.image", "General"];
  screens[i].writeConfig("Image", "file:///usr/share/backgrounds/avalanche/Horizon.jpg");
}
