return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local function snap(tag)
        print(tag,m.time:as_double(),get(9),get(81),get(82),get(84),get(121),get(123),get(128),get(130),get(154),get(155),get(157),get(160),get(161),get(162),get(165))
        screen:snapshot(tag..".png");io.flush()
    end
    local function idle(tag)
        emu.wait(.65)
        for j=1,2000 do
            if get(9)~=8 or get(93)==1 then break end
            emu.wait(.05)
        end
        snap(tag);expect(9,8);expect(93,1)
    end
    control()
    typekeys("a:mplayer.exe");emu.wait(.3)
    m.natkeyboard:post("\r")
    for i=1,2400 do
        if get(9)==8 then break end
        emu.wait(.05)
    end
    expect(9,8)
    wait(128,1);idle("ole");expect(128,1);typekeys("\r");idle("player");expect(128,0)
    click(50,60);idle("menu");click(65,78);wait(128,1);idle("open")
    typekeys("a:tone.wav");m.natkeyboard:post("\r");idle("loaded")
    expect(128,0);expect(160,1);expect(161,32000)
    click(56,130);travel(70,130);wait(154,2);snap("playing")
    click(70,130);snap("sent");wait(154,0);idle("stop")
    assert(get(162)<32000,"late stop")
    click(40,45);wait(9,2);expect(81,1);expect(83,0);expect(84,0);expect(160,0)
    control()
end
