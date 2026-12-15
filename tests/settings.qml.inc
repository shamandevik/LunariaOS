    TestEvent { id: driver }
    Timer {
        interval: 100
        running:true
        repeat:true
        property int tick: 0
        onTriggered: {
            function click(x,y) {driver.mouseClick(scene,x,y,Qt.LeftButton,Qt.NoModifier,0)}
            function check(label,ok) {console.warn(ok?"PASS":"FAIL",label)}
            tick++
            switch(tick) {
            case 1:
                desk.save("motion","off")
                click(1137,142)
                check("close",!example.visible)
                click(240,731)
                check("panel",example.visible)
                click(240,731)
                check("repeat",example.visible)
                break
            case 2:
                click(1137,142)
                click(36,730)
                click(383,666)
                check("menu",example.visible&&!desk.popup)
                example.visible=false
                click(1145,730)
                break
            case 3:
                click(1238,612)
                check("quick",example.visible&&!desk.popup)
                click(1145,730)
                break
            case 4:
                click(1085,526)
                check("network",example.visible && !desk.popup && example.page===0)
                desk.closeMenu()
                break
            case 5:
                for(let i=0;i<11;i++){
                    desk.openSettings(i)
                    check("page "+i,example.page===i && example.visible)
                }
                desk.openSettings(7)
                break
            case 6:
                click(1090,298)
                check("quiet",desk.prefs.quiet===true)
                click(1090,298)
                check("resume",desk.prefs.quiet===false)
                click(1020,468)
                check("timeout",Number(desk.prefs.timeout)>6)
                break
            case 7:
                desk.openSettings(6)
                break
            case 8:
                click(1095,468)
                check("unpin",!!desk.prefs.pinnedApplications && !desk.prefs.pinnedApplications.includes("local.lunaria.files.desktop"))
                click(1095,468)
                check("pin",!!desk.prefs.pinnedApplications && desk.prefs.pinnedApplications.includes("local.lunaria.files.desktop"))
                break
            case 9:
                example.visible=false
                driver.keyClick(Qt.Key_I,Qt.MetaModifier,0)
                check("shortcut",example.visible && example.page===6)
                desk.openSettings(5)
                driver.keyClick(Qt.Key_F,Qt.ControlModifier,0)
                driver.keyClickChar("v",Qt.NoModifier,0)
                driver.keyClickChar("p",Qt.NoModifier,0)
                driver.keyClickChar("n",Qt.NoModifier,0)
                break
            case 10:
                check("search",example.page===0)
                driver.keyClick(Qt.Key_Escape,Qt.NoModifier,0)
                check("reset search",example.matches.length===11)
                stop()
            }
        }
    }
