return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local function snap(tag)
        print(tag,m.time:as_double(),get(9),get(81),get(82),get(84),get(121),get(123),get(128),get(130),get(154),get(155),get(156),get(157),get(158),get(159),get(163),get(164),get(165))
        screen:snapshot(tag..".png");io.flush()
    end
    local function idle(tag)
        emu.wait(0.65)
        for j=1,3000 do
            if get(9)~=8 or get(93)==1 then break end
            emu.wait(0.05)
        end
        emu.wait(0.4);snap(tag);expect(9,8);expect(93,1)
    end
    control()
    typekeys("a:soundrec.exe")
    m.natkeyboard:post("\r");wait(9,8)
    idle("ole");expect(128,1)
    typekeys("\r");idle("recorder");expect(128,0)
    local function open(name)
        click(85,106);idle("menu");click(98,138);wait(128,1);idle("open")
        typekeys(name);m.natkeyboard:post("\r");idle("loaded")
    end
    open("a:bad.wav");expect(128,1);expect(154,0)
    typekeys("\r");idle("recovered");expect(128,0);expect(159,0)
    open("a:tone.wav");expect(128,0);expect(159,0)
    click(284,250);travel(296,250);wait(154,1)
    for i=1,80 do
        if (get(163)&32768)==0 then break end
        emu.wait(.05)
    end
    snap("ready")
    click(296,250);wait(154,1);snap("playing")
    for j=1,12 do
        emu.wait(.25)
        if get(154)==0 then break end
        print("busy",m.time:as_double(),get(82),get(155),get(163),get(164),get(165))
    end
    wait(154,0);idle("stop");expect(156,0)
    assert(get(155)<32000,"stop arrived after playback")
    click(110,250);idle("rewind")
    click(250,250);wait(154,1);snap("replay")
    wait(154,0);idle("ended")
    expect(156,0);expect(155,32000);expect(158,32000);assert(get(157)>30)
    -- The original posts WM_QUIT(0), frees its instances and exits via INT 21h AX=4C01.
    click(82,89);wait(9,2);expect(81,1);expect(83,1);expect(84,0)
    control()
end
