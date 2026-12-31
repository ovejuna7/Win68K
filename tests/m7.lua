return function(m,get,expect,click,typekeys,screen,check_pointer,wait,abort,travel,button)
    local function shot(name)
        emu.wait(0.3)
        screen:snapshot(name..".png")
    end
    local function report(name)
        print(string.format("%s stop=%d steps=%d code=%d detail=%x cs:ip=%08x output=%08x",
            name,get(81),get(82),get(83),get(84),get(85),get(86)))
    end
    local function run(name,stop,code)
        typekeys(name.."\r")
        wait(9,2)
        report(name)
        expect(81,stop)
        if code then expect(83,code) end
    end
    expect(9,4)
    local drive
    for _,d in pairs(m.images) do if d.exists then drive=d end end
    assert(drive)
    click(80,105);click(80,105);wait(9,1)
    click(62,27);click(89,173);expect(61,0)
    emu.wait(0.6)
    assert(not drive.exists)
    local err=drive:load("M7.dsk")
    assert(not err,tostring(err))
    emu.wait(1)
    click(25,69);expect(10,0)
    print("FAT12 entries",get(11))
    assert(get(11)>0)
    shot("data")
    -- File Manager opens the fifth item by Enter (CHECK.COM).
    click(214,156);expect(14,4)
    typekeys("\r");wait(9,2);expect(83,42)
    typekeys("click.exe\r");wait(9,8);wait(123,1);wait(93,1)
    expect(125,48);expect(127,25);expect(122,2)
    local function digit(rows)
        local mem=m.devices[":maincpu"].spaces["program"]
        for i,b in ipairs(rows) do
            assert(mem:read_u8(get(3)+(71+i)*64+13)>>3==b,"unexpected GDI digit")
        end
        check_pointer()
    end
    shot("win16-zero")
    digit({14,17,19,21,25,17,14})
    for i=1,3 do
        click(110,110);wait(123,i+1);wait(93,1)
        expect(124,i);expect(125,48+i);expect(126,0)
    end
    travel(215,150)
    shot("win16-three")
    digit({30,1,1,14,1,1,30})
    print("Win16 calls",get(121),"callbacks",get(122),"steps",get(82))
    click(51,51);wait(9,2);report("click.exe")
    expect(81,1);expect(83,0);expect(122,10);expect(126,0)
    print("PASS Win16 window, GDI pixels, three ADB clicks and clean quit, stack",get(103))
    typekeys("click.exe\r");wait(9,8);wait(123,1);wait(93,1);expect(125,48)
    abort();wait(9,2);expect(81,7)
    run("hello.com",1,0)
    expect(82,5);expect(86,0x6e1ba43f)
    local top=m.devices[":maincpu"].spaces["program"]:read_u32(0x108)
    local expanded=top>=0x500000
    run("memory.com",1,expanded and 64 or 38)
    expect(111,top);expect(112,(expanded and 640 or 384)*1024)
    expect(114,top>=0x800000 and 2880 or 256)
    run("large.exe",expanded and 1 or 8,expanded and 7 or 0)
    run("string.com",1,9)
    run("native.com",1,25)
    if get(110)==0 then
        print("native arithmetic",get(118),get(119))
        assert(get(118)>150000 and get(119)==2)
    end
    run("vector.com",1,99)
    run("output.com",1,12)
    shot("independent")
    run("a:\\check.com",1,42)
    local h=0
    for c in ("BRANCH OK"):gmatch(".") do h=(h*33+string.byte(c))&0xffffffff end
    expect(86,h);expect(82,8)
    shot("com")
    run("rename.com",1,42);expect(86,h)
    run("tail.com a",1,0);expect(86,65)
    run("tail.com b",1,0);expect(86,66)
    run("missing.com",8)
    run("big.com",8)
    run("fail.com",2)
    typekeys("loop.com\r");wait(9,8);emu.wait(0.5);abort()
    wait(9,2);expect(81,7);assert(get(82)>256)
    run("check.com",1,42)
    run("read.exe",1,7)
    expect(86,0x474fcbda)
    shot("mz")
    typekeys("cgtris.exe\r")
    wait(87,4)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function digest(addr,n)
        local h=0
        for i=0,n-1 do h=(h*33+mem:read_u8(addr+i))&0xffffffff end
        return h
    end
    local function dump(label)
        local f=assert(io.open(label..".bin","wb"))
        local chars={}
        for i=0,16383 do chars[i+1]=string.char(mem:read_u8(get(108)+i)) end
        f:write(table.concat(chars));f:close()
    end
    local function trace(label)
        report(label)
        if get(87)==4 then dump(label) end
        print("clock",get(88),get(89),"scan",get(90),"head",get(92),"frames",get(100),"bytes",get(101),"draw",get(102))
        shot(label)
        print("hashes",label,string.format("scene=%08x cga=%08x hgc=%08x",
            digest(0x110000,21888),digest(get(108),16384),digest(get(109),65536)))
    end
    for i=1,1200 do
        if get(82)>101000 or get(81)~=0 then break end
        emu.wait(0.05)
    end
    expect(81,0);assert(get(82)>=101000)
    trace("game")
    print("RAM",get(111),"DOS",get(112),"BufPtr",get(113),"slots",get(114),"hits",get(115),"reads",get(116),"batched",get(117))
    assert(get(115)>0 and get(116)>0 and (get(110)==1 or get(117)>0))
    print("profile reference",get(110),"steps per second",math.floor(get(82)*60.15/get(89)))
    local t=get(89)
    local initial=digest(get(108),16384)
    local function press(name)
        local field=m.ioport.ports[":macadb:KEY3"].fields[name]
        local n=get(16)
        field:set_value(1);wait(16,n+1);field:set_value(0);emu.wait(0.15)
    end
    press("Left Arrow")
    wait(92,1)
    expect(90,75)
    print("ADB to BIOS elapsed ROM ticks",get(89)-get(91),"since checkpoint",get(89)-t)
    trace("input")
    -- Sample after a complete redraw, then require more autonomous play.
    local target=get(82)+93000
    for i=1,700 do
        if get(82)>=target then break end
        emu.wait(0.05)
    end
    trace("moved")
    target=get(82)+88000
    for i=1,700 do
        if get(82)>=target then break end
        emu.wait(0.05)
    end
    trace("later")
    assert(initial~=digest(get(108),16384))
    expect(105,203)
    press("Esc")
    wait(93,1)
    typekeys(" ")
    wait(9,2);report("exit");expect(81,1);expect(83,0)
    print("stack",get(103),"arena",get(104))
    typekeys("cgtris.exe\r");wait(87,4)
    for i=1,500 do
        if get(82)>100000 then break end
        emu.wait(0.05)
    end
    assert(get(82)>100000)
    trace("relaunch")
    abort();wait(9,2);expect(81,7)
    typekeys("device.com\r")
    wait(87,3);wait(93,1);trace("text")
    typekeys(" ")
    wait(95,3)
    expect(94,2712);trace("tone")
    local bank=digest(get(108),16384)
    travel(192,140)
    emu.wait(2)
    expect(96,192);expect(97,69)
    print("mouse",get(96),get(97))
    button:set_value(1);wait(95,0);button:set_value(0)
    wait(93,1)
    wait(106,16);trace("palette")
    assert(bank==digest(get(108),16384))
    typekeys(" ");wait(87,6);wait(93,1);trace("wide")
    typekeys(" ");wait(87,7);wait(93,1);trace("page0")
    local first=digest(get(109),65536)
    typekeys(" ");wait(99,1);wait(93,1);trace("page1")
    assert(first==digest(get(109),65536))
    typekeys(" ");wait(9,2);expect(83,51)
    expect(12,100)
    typekeys("exit\r");wait(9,4);check_pointer();shot("returned")
    click(307,106);click(307,106);wait(9,2)
    abort();wait(9,4);check_pointer()
    emu.wait(1.5)
end
