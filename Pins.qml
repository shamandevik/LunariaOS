import QtQuick

QtObject {
    property var launchers: ["applications:local.lunaria.files.desktop", "applications:com.discord.libdiscord.desktop", "applications:org.kde.dolphin.desktop", "applications:local.lunaria.settings.desktop", "applications:firefox.desktop", "applications:local.lunaria.notes.desktop", "applications:local.lunaria.photos.desktop", "applications:local.lunaria.music.desktop", "applications:local.lunaria.calc.desktop", "applications:local.lunaria.clock.desktop", "applications:local.lunaria.terminal.desktop"]
    readonly property string pinnedJson: desk.prefs.pinnedApplications || ""
    readonly property var entries: {
        const saved = pinnedJson;
        if (saved) {
            try {
                const pins = JSON.parse(saved);
                if (Array.isArray(pins))
                    return pins;
            } catch (_) {}
        }
        return launchers;
    }
    function toggle(id) {
        const url = "applications:local.lunaria." + id + ".desktop";
        const list = entries.includes(url) ? entries.filter(x => x !== url) : entries.concat([url]);
        desk.save("pinnedApplications", JSON.stringify(list));
    }
}
