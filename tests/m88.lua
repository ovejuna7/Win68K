-- Same C: executable on both boot disks. Record what the guest completed,
-- including dispatch and repaint, with the mouse already over the button.
return function(get,expect,click,typekeys,screen,check_pointer,wait,abort,travel)
    local m=manager.machine
    local button=m.ioport.ports[":macadb:MOUSE0"].fields["Mouse Button 0"]
    local function now() return m.time:as_double() end
    local function until_value(i,v)
        local stop=now()+15
        while get(i)~=v and now()<stop do emu.wait(.001) end
        expect(i,v)
    end
    click(49,291);click(49,291);expect(18,1)
    travel(426,138);click(426,138)
    local start=now()
    click(426,138);until_value(9,9);until_value(93,1);until_value(123,1)
    local launch=now()-start
    expect(125,48);expect(127,25)
    travel(106,110);emu.wait(.4)
    local idle=get(82)
    emu.wait(1);expect(82,idle)
    local times={}
    for i=1,5 do
        local seq,steps=get(16),get(82)
        local down=now()
        button:set_value(1);until_value(16,seq+1)
        local t=now()
        button:set_value(0);until_value(125,48+i);until_value(93,1);until_value(123,i+1)
        times[i]=now()-t
        print("ADD",i,"press",now()-down,"release",times[i],"steps",get(82)-steps)
        emu.wait(.3);check_pointer()
    end
    table.sort(times)
    local arena=get(104)
    local steps=get(82)
    click(50,50);wait(81,1);expect(83,0)
    print("CLICK_METRICS","launch",launch,"median",times[3],"arena",arena,"stack",get(103),"steps",steps,"idle",0)
end
