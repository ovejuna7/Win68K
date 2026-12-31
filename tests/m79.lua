return function(m,get,expect,click,typekeys,screen,check_pointer,wait,abort)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function clock() return m.time:as_double() end
    print(string.format("ROM top=%08x buf=%08x screen=%08x mmu=%02x boot=%.3f",
        mem:read_u32(0x108),mem:read_u32(0x10c),get(3),mem:read_u8(0xcb2),clock()))
    if probe then return end
    local drive
    for _,d in pairs(m.images) do if d.exists then drive=d end end
    click(80,105);click(80,105);wait(9,1)
    click(62,27);click(89,173);expect(61,0)
    emu.wait(0.6);assert(not drive.exists)
    assert(not drive:load("M7.dsk"))
    emu.wait(1)
    click(25,69);expect(10,0);assert(get(11)>0)
    typekeys("d");wait(9,2)
    local function until_true(pred)
        local time=clock()
        repeat
            if pred() then return clock() end
            emu.wait(0.0005)
        until clock()-time>35
        print("failure",get(118),get(119),get(120),string.format("%x",get(85)))
        error(string.format("timeout mode=%d stop=%d detail=%x steps=%d",get(9),get(81),get(84),get(82)))
    end
    local function press(name)
        local field=m.ioport.ports[":macadb:KEY3"].fields[name]
        local n=get(16)
        field:set_value(1);until_true(function() return get(16)>n end);field:set_value(0)
    end
    local function digest(addr)
        local h=0
        for i=0,16383 do h=(h*33+mem:read_u8(addr+i))&0xffffffff end
        return h
    end
    -- Sample each board cell. Allow different timer-selected pieces.
    local function cells()
        local blocks={}
        local start=get(108)
        for y=1,20 do
            for x=0,9 do
                if mem:read_u16(start+y*320+32+2*x)==0xffff then
                    blocks[#blocks+1]=x
                end
            end
        end
        return blocks
    end
    local top=mem:read_u32(0x108)
    local expanded=not baseline and top>=0x500000
    if not baseline then
        typekeys("mem\r");emu.wait(0.3);screen:snapshot("mem.png")
    end
    typekeys("memory.com\r");wait(9,2);expect(81,1);expect(83,expanded and 64 or 38)
    print("MEMORY.COM exit",get(83))
    if not baseline then
        expect(111,top);expect(112,(expanded and 640 or 384)*1024)
        expect(113,mem:read_u32(0x10c));expect(114,top>=0x800000 and 2880 or 256)
    end
    typekeys("large.exe\r");wait(9,2)
    expect(81,expanded and 1 or 8)
    if expanded then expect(83,7);expect(86,0x474fcbda) else expect(84,8) end
    print("LARGE.EXE stop",get(81),"code",get(83),"error",get(84))
    typekeys("string.com");m.natkeyboard:post("\r")
    until_true(function() return get(9)==8 end)
    local first=until_true(function() return get(82)>=1024 end)
    local steps=get(82)
    local last=until_true(function() return get(82)>=64512 end)
    assert(steps<4096 and get(82)<66000)
    print(string.format("STRING from=%d to=%d seconds=%.4f",steps,get(82),last-first))
    wait(9,2);expect(81,1);expect(83,9)
    if arithmetic then
        typekeys("native.com");m.natkeyboard:post("\r")
        until_true(function() return get(9)==8 end)
        local a=until_true(function() return get(82)>=4096 end)
        local from=get(82)
        local b=until_true(function() return get(82)>=155648 end)
        print(string.format("SERIES from=%d to=%d seconds=%.4f",from,get(82),b-a))
        assert(from<8192 and b>a)
        wait(9,2);expect(81,1);expect(83,25)
        if native then expect(119,2);assert(get(118)>150000) end
    end
    for trial=1,3 do
        typekeys("cgtris.exe")
        local request=clock()
        m.natkeyboard:post("\r")
        until_true(function() return get(9)==8 end)
        local start=until_true(function() return get(82)>0 and get(87)==4 end)
        if not baseline then
            print("DOS KiB",get(112)//1024,"sectors",get(114),"hits",get(115),"reads",get(116))
            assert(get(115)>0 and get(116)>0)
        end
        local begin=get(82)
        if trial==1 and arithmetic then
            local t0,done,n0=start,begin,0
            while done<98304 do
                local boundary=(done//8192+1)*8192
                local t1=until_true(function() return get(82)>=boundary end)
                local now=get(82)
                print("SAMPLE",now,math.floor((now-done)/(t1-t0)),native and get(118)-n0 or 0,get(100),get(101),get(102))
                t0,done,n0=t1,now,get(118)
            end
        end
        local mark=until_true(function() return get(82)>=101376 end)
        local count=get(82)
        if not baseline then
            print("Batched steps",get(117))
            assert(get(117)>0)
        end
        local board=digest(get(108))
        local initial=cells()
        assert(board~=0 and #initial==4)
        if trial==1 then screen:snapshot("game.png") end
        local send=clock()
        press("Left Arrow")
        local key=until_true(function() return get(92)==1 end)
        local function shifted()
            local after=cells()
            if #after~=4 then return false end
            for i=1,4 do if after[i]~=initial[i]-1 then return false end end
            return true
        end
        local change=until_true(shifted)
        local moved=until_true(function() return get(82)>=205824 end)
        local count2=get(82)
        if native then
            print("Native total",get(118),"loops",get(119),"bails",get(120))
            assert(get(118)>100000 and get(119)>0)
        end
        local frame=digest(get(108))
        assert(frame~=board and shifted())
        if trial==1 then screen:snapshot("left.png") end
        print(string.format("GAME %d load=%.4f start=%d checkpoint=%d time=%.4f ips=%.0f input=%.4f shift=%.4f interval=%.4f total=%d cga=%08x,%08x",
            trial,start-request,begin,count,mark-start,(count-begin)/(mark-start),key-send,change-send,moved-send,count2,board,frame))
        press("Esc");wait(93,1);typekeys(" ");wait(9,2);expect(81,1);expect(83,0)
    end
    typekeys("exit\r");wait(9,4);check_pointer()
end
