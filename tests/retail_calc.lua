return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local function idle(tag)
        emu.wait(0.5)
        for j=1,2400 do
            if get(9)~=8 or get(93)==1 then break end
            emu.wait(0.05)
        end
        emu.wait(0.4)
        print(tag,m.time:as_double(),get(9),get(81),get(82),get(84),get(121),get(123),get(129),get(130),get(131),get(145))
        screen:snapshot(tag..".png");io.flush()
        expect(9,8);expect(93,1)
    end
    local mem=m.devices[":maincpu"].spaces["program"]
    local function display(id)
        local base,step,off=get(146),get(147),get(149)
        assert(base>=0x180000 and base<0x500000 and step<128 and get(129)<=16)
        for i=0,get(129)-1 do
            local addr=base+i*step
            if mem:read_u16(addr+off)==id and mem:read_u8(addr+off+5)==0 then
                local s=""
                for j=0,63 do
                    local v=mem:read_u8(addr+get(148)+j)
                    if v==0 then return s end
                    s=s..string.char(v)
                end
            end
        end
        error("no visible display")
    end
    local field=414
    local function check(tag,answer)
        idle(tag)
        local s=display(field)
        print("display",s,answer);io.flush()
        if type(answer)=="number" then
            assert(tonumber(s) and math.abs(tonumber(s)-answer)<5e-13,tag)
        else assert(s==answer,tag) end
    end
    local function press(x,y)
        travel(x,y)
        local seq=get(16)
        button:set_value(1);wait(16,seq+1)
        button:set_value(0);wait(16,seq+2)
        emu.wait(0.6);wait(93,1)
    end
    local function key(k)
        -- Natural-keyboard pulses can fall between ADB polls during
        -- redraw. Hold the emulated key through one acknowledged press.
        local port=m.ioport.ports[k=="/" and ":macadb:KEY2" or ":macadb:KEY1"]
        local keyfield
        for name,f in pairs(port.fields) do
            if name:sub(1,1)==k then assert(not keyfield);keyfield=f end
        end
        assert(keyfield,"missing ADB key "..k)
        local seq=get(16)
        keyfield:set_value(1);wait(16,seq+1)
        keyfield:set_value(0);emu.wait(0.6);wait(93,1)
        expect(16,seq+1)
    end
    local function clear() press(42,field==414 and 100 or 132) end
    control()
    typekeys("a:calc.exe\r");wait(9,8);idle("standard")
    key("7");key("/");key("2");key("=");check("fraction",7/2)
    clear();key("2");press(210,240);key("3");press(210,168);key("4");key("=");check("chain",(2+3)*4)
    clear();key("3");press(210,204);key("8");key("=");check("negative",3-8)
    clear();key("9");press(42,205);clear();press(42,168);check("recall",9)
    press(42,132);press(250,132);check("sqrt",math.sqrt(9))
    clear();key("1");key("/");key("3");key("=");check("round",1/3)
    clear();key("1");key("/");key("0");key("=");check("division","Cannot divide by zero.")
    clear();check("recover",0)
    press(72,39);press(30,55);field=413;check("scientific",0)
    emu.wait(1.5);press(344,241);press(257,276);press(85,240);check("sin",math.sin(math.rad(30)))
    clear();press(344,205);press(257,276);press(85,275);check("cos",math.cos(math.rad(60)))
    clear();press(257,205);press(300,205);press(85,310);check("tan",math.tan(math.rad(45)))
    click(20,20);wait(9,2);expect(81,1);expect(83,0)
    control()
end
