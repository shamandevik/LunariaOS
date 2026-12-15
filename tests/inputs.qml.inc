    TestEvent { id: eventDriver }
    Timer {
        interval: 180
        running:true
        repeat:true
        property int tick: 0
        onTriggered: {
            function click(x,y) { eventDriver.mouseClick(scene,x,y,Qt.LeftButton,Qt.NoModifier,0) }
            function check(label,success) { console.warn(success?"PASS":"FAIL",label,desk.popup,menu.page,menu.reveal) }
            tick++
            switch(tick) {
            case 1:
                click(34,732)
                check("open",desk.popup==="menu")
                break
            case 2:
                check("opened",menu.reveal===1)
                click(1146,731)
                check("quick",desk.popup==="quick")
                click(1254,730)
                check("calendar",desk.popup==="calendar")
                click(1326,731)
                check("notifications",desk.popup==="notifications")
                click(34,732)
                check("back",desk.popup==="menu")
                eventDriver.keyClick(Qt.Key_Escape,Qt.NoModifier,0)
                check("escape",!desk.popup)
                break
            case 3:
                check("closed",!menu.visible && menu.reveal===0)
                click(34,732)
                click(241,731)
                check("switch",!desk.popup && example.visible)
                break
            case 4:
                click(968,447)
                click(1062,513)
                check("prefs",desk.prefs.material==="glass" && desk.prefs.motion==="off")
                click(34,732)
                check("no motion",menu.reveal===1 && menu.visible)
                click(34,732)
                check("no motion closed",!menu.visible)
                break
            case 5:
                click(1079,447)
                click(956,513)
                check("prefs2",desk.prefs.material==="solid" && desk.prefs.motion==="lift")
                click(34,732)
                click(718,630)
                check("outside",!desk.popup)
                break
            case 6:
                click(34,732)
                for(let i=0;i<20;i++) click(34,732)
                check("rapid",desk.popup==="menu")
                break
            case 7:
                check("final",menu.reveal===1 && menu.visible)
                stop()
            }
        }
    }
