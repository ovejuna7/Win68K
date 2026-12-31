return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local function idle(tag)
        emu.wait(1)
        for j=1,6000 do
            if get(9)~=8 or get(93)==1 then break end
            emu.wait(0.05)
        end
        emu.wait(0.4)
        print(tag,m.time:as_double(),get(9),get(81),get(82),get(84),get(121),get(123),get(128),get(129),get(130),get(131),get(132))
        screen:snapshot(tag..".png");io.flush()
        expect(9,8);expect(93,1)
    end
    control()
    typekeys("a:pbrush.exe")
    local seq=get(16)
    m.natkeyboard:post("\r")
    for j=1,3600 do
        if get(16)~=seq then break end
        emu.wait(0.05)
    end
    expect(16,seq+1);wait(9,8);idle("open")
    expect(128,0);expect(129,4);assert(get(123)>=4)
    click(48,62);idle("file")
    click(48,62);idle("canvas")
    local mem=m.devices[":maincpu"].spaces["program"]
    local function pathhash()
        local hash=0
        for y=115,164 do for x=15,26 do
            hash=(hash*33+mem:read_u8(0x110000+y*64+x))&0xffffffff
        end end
        return hash
    end
    local blank=pathhash()
    click(62,139);idle("line-tool")
    travel(140,125)
    button:set_value(1);wait(132,2);emu.wait(1)
    travel(200,152);emu.wait(2)
    button:set_value(0);idle("line")
    travel(48,62);wait(132,0);idle("drawn")
    local drawn=pathhash()
    print("line hash",blank,drawn);assert(drawn~=blank)
    click(48,62);click(48,125);wait(128,1);idle("save-as")
    typekeys("b:x.bmp");m.natkeyboard:post("\r");wait(128,0);idle("saved")
    expect(128,0)
    -- SNAPSHOT
    click(48,62);click(48,96);wait(128,1);idle("open-dialog")
    m.natkeyboard:post("\r");wait(128,0);idle("reopened");expect(128,0)
    print("reopened hash",pathhash());assert(pathhash()==drawn)
    local function stroke(x,y,u,v,tag)
        travel(x,y)
        button:set_value(1);emu.wait(1)
        if u~=x or v~=y then travel(u,v);emu.wait(2) end
        button:set_value(0);emu.wait(1)
        travel(48,62);idle(tag);expect(132,0)
    end
    local function accel(c)
        local command=m.ioport.ports[":macadb:KEY3"].fields["Command / Open Apple"]
        command:set_value(1);emu.wait(0.3)
        typekeys(c);idle("command-"..c)
        command:set_value(0);emu.wait(0.35)
    end
    local function black(x,y)
        return (mem:read_u8(0x110000+y*64+(x>>3))&(128>>(x&7)))~=0
    end
    click(365,221);idle("scroll");expect(152,8);assert(pathhash()~=drawn)
    click(79,221);idle("back");expect(152,0);assert(pathhash()==drawn)
    click(46,153);idle("rectangle-tool")
    stroke(222,116,274,154,"rectangle")
    assert(black(222,126) and not black(240,126),"outline")
    click(46,126);idle("bucket")
    stroke(240,126,240,126,"filled")
    assert(black(240,126) and not black(280,126),"bounded fill")
    accel("z")
    assert(not black(240,126) and black(222,126),"undo fill")
    click(62,81);idle("pick")
    stroke(130,110,210,170,"selection")
    accel("c");expect(150,2);assert(get(151)>0)
    local bitmap=get(151)
    accel("v");expect(151,bitmap)
    click(62,139);idle("committed")
    assert(black(84,89) and black(170,139),"pasted line")
    travel(389,249);button:set_value(1);emu.wait(0.5)
    travel(433,288);button:set_value(0);idle("resized")
    assert(black(88,89) and black(174,139) and not black(84,89),"resize redraw")
    click(42,46);wait(128,1);click(241,184);wait(9,2);expect(81,1);expect(83,0)
    control()
end
