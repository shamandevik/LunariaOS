import QtQuick
import QtQuick.Controls.Basic
import QtMultimedia

LunaFrame {
    id: m
    side: Math.min(width * .26, 218)
    title: "Музыка"
    property var tracks: desk.songs
    property int idx: -1
    property bool shuffle: false
    property bool repeatOne: false
    property int page: 0
    property var nav: ["Песни", "Альбомы", "Исполнители", "Избранное", "Недавние", "Сейчас играет", "Текст песни"]
    property var symbols: ["♫", "▣", "♟", "♥", "◷", "▶", "☰"]
    property var stars: JSON.parse(desk.prefs.musicStars || "[]")
    property var recent: JSON.parse(desk.prefs.musicRecent || "[]")
    property var tags: ({})
    property var active: idx >= 0 ? desk.tags(tracks[idx], true) : ({
            title: "Выберите песню",
            artist: "",
            album: "",
            lyrics: []
        })
    onActiveChanged: if (!capture && idx >= 0)
        playback.publish(active.title)
    Connections {
        target: playback
        function onControl(action) {
            if (action === "play-pause")
                m.pause();
            else if (action === "next")
                m.next();
            else
                m.play(m.idx - 1);
        }
    }
    property string filter: search.text.toLowerCase()
    property string group: ""
    property bool grouped: (page === 1 || page === 2) && !group
    property var rows: {
        const list = [], seen = {};
        const src = page === 4 ? recent : tracks;
        for (let i = 0; i < src.length; i++) {
            const url = src[i], t = tags[url] || {
                title: name(url),
                album: "",
                artist: ""
            };
            if (page === 3 && !stars.includes(url))
                continue;
            if (filter && !(t.title + " " + t.album + " " + t.artist).toLowerCase().includes(filter))
                continue;
            const key = (page === 1 ? t.album : t.artist) || "Без названия";
            if (group && group !== key)
                continue;
            if (grouped && seen[key])
                continue;
            seen[key] = true;
            list.push({
                url: url,
                title: grouped ? key : t.title,
                description: page === 2 && !group ? t.album : t.artist,
                time: grouped ? "" : t.time,
                cover: !!t.cover,
                position: page === 4 ? tracks.indexOf(url) : i
            });
        }
        return list;
    }
    property int scanned: 0
    Timer {
        interval: 40
        running: m.scanned < m.tracks.length
        repeat: true
        onTriggered: {
            let fresh = Object.assign({}, m.tags);
            for (let i = 0; i < 5 && m.scanned < m.tracks.length; i++) {
                let url = m.tracks[m.scanned++];
                fresh[url] = desk.tags(url, false);
            }
            m.tags = fresh;
        }
    }
    function name(url) {
        return decodeURIComponent((url || "").split("/").pop()).replace(/\.[^.]*$/, "");
    }
    function time(t) {
        return Math.floor(t / 60000) + ":" + String(Math.floor(t / 1000) % 60).padStart(2, "0");
    }
    function add() {
        let files = desk.choose(true);
        if (files.length) {
            tracks = Array.from(new Set(tracks.concat(files)));
            play(tracks.indexOf(files[0]));
        }
    }
    function play(i) {
        if (!tracks.length) {
            add();
            return;
        }
        idx = (i + tracks.length) % tracks.length;
        let url = tracks[idx];
        recent = [url].concat(recent.filter(s => s !== url)).slice(0, 40);
        desk.save("musicRecent", JSON.stringify(recent));
        audio.source = url;
        audio.play();
    }
    function toggleStar(url) {
        stars = stars.includes(url) ? stars.filter(v => v !== url) : stars.concat([url]);
        desk.save("musicStars", JSON.stringify(stars));
    }
    function next() {
        play(shuffle ? Math.floor(Math.random() * tracks.length) : idx + 1);
    }
    function pause() {
        if (audio.playing)
            audio.pause();
        else if (idx < 0)
            play(0);
        else
            audio.play();
    }
    MediaPlayer {
        id: audio
        audioOutput: AudioOutput {
            id: speaker
        }
        onMediaStatusChanged: if (mediaStatus === MediaPlayer.EndOfMedia) {
            if (m.repeatOne) {
                position = 0;
                play();
            } else if (m.idx + 1 < m.tracks.length || m.shuffle)
                m.next();
        }
        onPositionChanged: if (m.page === 6) {
            let i = 0;
            while (i < m.active.lyrics.length && m.active.lyrics[i].ms <= position)
                i++;
            lyrics.currentIndex = i - 1;
        }
    }
    Tap {
        x: 10
        y: 9
        label: audio.playing ? "Ⅱ" : "▶"
        onHit: m.pause()
    }
    Tap {
        x: m.side - 38
        y: 9
        glyph: "edit-find"
        onHit: {
            m.page = 0;
            search.visible = !search.visible;
            search.forceActiveFocus();
        }
    }
    ListView {
        x: 14
        y: 58
        height: parent.height - 152
        width: m.side - 20
        spacing: 5
        clip: true
        model: m.nav
        delegate: Rectangle {
            required property string modelData
            required property int index
            width: ListView.view.width
            radius: 11
            height: 40
            color: index === m.page ? m.accent : hit.containsMouse ? "#218698b4" : "transparent"
            Txt {
                x: 11
                width: 24
                height: parent.height
                text: m.symbols[index]
                font.pixelSize: 16
                color: index === m.page ? "white" : m.fg
            }
            Txt {
                x: 39
                width: parent.width - x - 5
                height: parent.height
                text: modelData
                font.pixelSize: 14
                color: index === m.page ? "white" : m.fg
            }
            MouseArea {
                id: hit
                hoverEnabled: true
                anchors.fill: parent
                onClicked: {
                    m.group = "";
                    m.page = index;
                    search.clear();
                    search.visible = false;
                }
            }
        }
    }
    Rectangle {
        x: 12
        y: parent.height - 83
        width: m.side - 16
        height: 67
        radius: 13
        color: m.card
        SoftShadow {
            curve: 13
            spread: 7
            strength: .10
        }
        Cover {
            x: 8
            y: 11
            width: 45
            height: 45
            url: m.tracks[m.idx] || ""
            embedded: !!m.active.cover
        }
        Txt {
            x: 61
            y: 15
            width: parent.width - 65
            text: audio.error !== MediaPlayer.NoError ? "Ошибка чтения" : m.active.title
            font.weight: 570
            font.pixelSize: 12
        }
        Txt {
            x: 61
            y: 36
            width: parent.width - 65
            opacity: .65
            font.pixelSize: 11
            text: m.active.artist || m.tracks.length + " треков"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: m.page = 5
        }
    }
    Item {
        id: content
        x: m.side + 24
        width: m.width - x - 17
        height: parent.height
        Txt {
            y: 15
            anchors.horizontalCenter: parent.horizontalCenter
            text: m.group || m.nav[m.page]
            width: Math.max(120, parent.width - 230)
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 18
            font.weight: 550
        }
        Tap {
            visible: !!m.group
            label: "‹"
            y: 10
            size: 25
            onHit: m.group = ""
        }
        Item {
            visible: m.page < 5
            width: parent.width
            y: 53
            height: parent.height - 166
            Row {
                spacing: 8
                height: 36
                Tap {
                    width: 107
                    label: "▶  Слушать"
                    size: 13
                    fg: "white"
                    base: m.accent
                    onHit: if (m.rows.length && m.rows[0].position >= 0)
                        m.play(m.rows[0].position)
                    else
                        m.add()
                }
                Tap {
                    width: 116
                    label: "Вперемешку"
                    size: 13
                    base: m.shuffle ? m.accent : m.card
                    fg: m.shuffle ? "white" : m.fg
                    onHit: {
                        m.shuffle = !m.shuffle;
                        if (m.shuffle && m.tracks.length)
                            m.next();
                    }
                }
                Tap {
                    width: 105
                    label: "+  Добавить"
                    size: 13
                    base: m.card
                    onHit: m.add()
                }
            }
            TextField {
                id: search
                y: 42
                width: parent.width
                height: 34
                visible: false
                placeholderText: "Песни, альбомы и исполнители"
                placeholderTextColor: "#8d97a2"
                color: m.fg
                leftPadding: 12
                background: Rectangle {
                    color: m.card
                    radius: 12
                }
            }
            ListView {
                id: list
                y: search.visible ? 82 : 43
                width: parent.width
                height: parent.height - y
                clip: true
                model: m.rows
                spacing: 6
                delegate: Rectangle {
                    required property var modelData
                    width: list.width - 4
                    x: 2
                    height: 55
                    color: modelData.position === m.idx && m.idx >= 0 ? m.accent : m.card
                    radius: 12
                    property color ink: modelData.position === m.idx && m.idx >= 0 ? "white" : m.fg
                    Cover {
                        x: 7
                        y: 7
                        width: 41
                        height: 41
                        url: modelData.url
                        embedded: modelData.cover
                    }
                    Txt {
                        x: 59
                        width: parent.width - 170
                        y: modelData.description ? 9 : 18
                        text: modelData.title
                        color: parent.ink
                        font.pixelSize: 14
                        font.weight: 540
                    }
                    Txt {
                        x: 59
                        width: parent.width - 170
                        y: 30
                        text: modelData.description || ""
                        color: parent.ink
                        font.pixelSize: 12
                        opacity: .65
                    }
                    Txt {
                        x: parent.width - 97
                        height: parent.height
                        text: modelData.time || ""
                        color: parent.ink
                        font.pixelSize: 13
                        opacity: .7
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: if (m.grouped)
                            m.group = modelData.title
                        else if (modelData.position >= 0)
                            m.play(modelData.position)
                        else {
                            m.tracks = m.tracks.concat([modelData.url]);
                            m.play(m.tracks.length - 1);
                        }
                    }
                    Tap {
                        visible: !m.grouped
                        x: parent.width - 44
                        y: 10
                        label: m.stars.includes(modelData.url) ? "♥" : "♡"
                        size: 18
                        fg: parent.ink
                        onHit: m.toggleStar(modelData.url)
                    }
                }
                Column {
                    visible: !m.rows.length
                    anchors.centerIn: parent
                    spacing: 14
                    Glyph {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 72
                        name: ":music"
                    }
                    Txt {
                        text: !m.tracks.length ? "Добавьте песни с компьютера" : "В этом разделе пока нет песен"
                        font.pixelSize: 16
                        font.weight: 550
                    }
                    Tap {
                        anchors.horizontalCenter: parent.horizontalCenter
                        label: "Открыть файлы"
                        width: 170
                        fg: "white"
                        base: m.accent
                        onHit: m.add()
                    }
                }
            }
        }
        Column {
            visible: m.page === 5
            y: 68
            spacing: 12
            width: parent.width
            Cover {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(content.height - 260, 235)
                height: width
                large: true
                url: m.tracks[m.idx] || ""
                embedded: !!m.active.cover
            }
            Txt {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 22
                font.weight: 650
                text: m.active.title
            }
            Txt {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 14
                opacity: .7
                text: [m.active.artist, m.active.album].filter(Boolean).join("  •  ")
            }
        }
        ListView {
            id: lyrics
            visible: m.page === 6
            y: 62
            width: parent.width
            height: parent.height - 176
            clip: true
            model: m.active.lyrics
            preferredHighlightBegin: height * .4
            preferredHighlightEnd: height * .58
            highlightRangeMode: ListView.ApplyRange
            delegate: Txt {
                required property var modelData
                required property int index
                width: lyrics.width
                horizontalAlignment: Text.AlignHCenter
                height: implicitHeight + 21
                text: modelData.text
                wrapMode: Text.Wrap
                color: ListView.isCurrentItem ? m.accent : m.fg
                font.pixelSize: ListView.isCurrentItem ? 23 : 17
                font.weight: 600
                opacity: ListView.isCurrentItem ? 1 : .6
                MouseArea {
                    anchors.fill: parent
                    onClicked: audio.position = modelData.ms
                }
            }
            Txt {
                visible: !lyrics.count
                anchors.centerIn: parent
                text: "Положите файл .lrc с тем же именем\nрядом с аудиофайлом."
                horizontalAlignment: Text.AlignHCenter
            }
        }
        Row {
            y: parent.height - 98
            spacing: 6
            Txt {
                width: 44
                font.pixelSize: 12
                height: 32
                text: m.time(audio.position)
            }
            SlimSlider {
                width: content.width - 102
                height: 32
                from: 0
                to: Math.max(1, audio.duration)
                value: audio.position
                onMoved: audio.position = value
            }
            Txt {
                width: 44
                font.pixelSize: 12
                height: 32
                text: m.time(audio.duration)
            }
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - 62
            spacing: 6
            Tap {
                glyph: "media-playlist-shuffle"
                fg: m.shuffle ? m.accent : m.fg
                onHit: m.shuffle = !m.shuffle
            }
            Tap {
                glyph: "media-skip-backward"
                onHit: m.play(m.idx - 1)
            }
            Tap {
                glyph: audio.playing ? "media-playback-pause" : "media-playback-start"
                fg: "white"
                base: m.accent
                onHit: m.pause()
            }
            Tap {
                glyph: "media-skip-forward"
                onHit: m.next()
            }
            Tap {
                glyph: "media-playlist-repeat"
                fg: m.repeatOne ? m.accent : m.fg
                onHit: m.repeatOne = !m.repeatOne
            }
            Tap {
                glyph: speaker.muted ? "audio-volume-muted" : "audio-volume-high"
                onHit: speaker.muted = !speaker.muted
            }
            SlimSlider {
                width: Math.min(89, content.width - 301)
                height: 34
                value: speaker.volume
                onMoved: speaker.volume = value
            }
        }
    }
}
