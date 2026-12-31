-- Run after mounting the optional private FAT panel and entering DOS.
return function(m,get,expect,click,typekeys,screen,wait,control,seconds)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function report(name)
        print(name,m.time:as_double(),get(9),get(81),get(82),get(121),get(122),
              get(123),get(124),get(128),get(130),get(136),get(137),get(138),get(139))
        io.flush()
    end
    local function snap(name)
        emu.wait(0.35)
        report(name)
        screen:snapshot(name..".png")
    end
    local function launch()
        typekeys("clock.exe")
        local start=m.time:as_double()
        typekeys("\r")
        wait(9,8)
        for i=1,500 do
            if get(9)~=8 or (get(123)>0 and get(93)==1) then break end
            emu.wait(0.05)
        end
        report("launch")
        print("launch_seconds",m.time:as_double()-start)
        expect(9,8)
        assert(get(123)>0 and get(136)>0 and get(138)>0)
    end
    local function sample()
        local sum=0
        for y=73,163 do
            for x=5,20 do sum=(sum*33+mem:read_u8(0x110000+64*y+x))&0xffffffff end
        end
        return sum
    end
    local function menu(y)
        click(60,64)
        emu.wait(0.25)
        click(60,y)
        emu.wait(0.6)
    end
    control()
    launch()
    snap("digital")
    local first=sample()
    emu.wait(2.1)
    snap("tick")
    print("frames",first,sample())
    assert(first~=sample(),"unchanged client")
    menu(125)
    snap("font")
    expect(128,1)
    typekeys("\r")
    wait(128,0)
    menu(235)
    snap("about")
    expect(128,1)
    typekeys("\r")
    wait(128,0)
    menu(78)
    wait(93,1)
    snap("analog")
    local start,ms,reads=m.time:as_double(),get(137),get(136)
    local before=sample()
    for i=1,seconds do
        emu.wait(1)
        expect(9,8)
        if i%30==0 then report("timer") end
    end
    local elapsed=m.time:as_double()-start
    local delta=(get(137)-ms)/1000
    print("elapsed",elapsed,delta,get(136)-reads,"frames",before,sample())
    assert(math.abs(elapsed-delta)<1.2 and get(136)>reads and before~=sample())
    snap("later")
    menu(96)
    snap("digital2")
    click(42,46)
    wait(9,2)
    report("exit")
    expect(81,1)
    expect(83,0)
    launch()
    snap("relaunch")
    click(42,46)
    wait(9,2)
    expect(81,1)
    control()
end
