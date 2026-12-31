return function(m,get,expect,click,typekeys,screen,check_pointer,wait,abort,travel,button)
    local mem=m.devices[":maincpu"].spaces.program
    local base=0xf9001000
    local function snap(label)
        print(label,m.time:as_double(),get(9),get(81),get(82),get(110),get(118),get(119),get(123),get(136))
        io.flush()
        screen:snapshot(label..".png")
    end
    local function pixel(x,y) return mem:read_u8(base+y*1024+x) end
    local function frame()
        assert(screen.width==640 and screen.height==480)
        assert(((mem:read_u32(0xf9800000)&4095)<<9 | (mem:read_u32(0xf9800004)&15)<<5)==4096)
        assert(get(3)==0x901000+69*1024+64)
        assert(mem:read_u32(0xf9800220)==0x98)
        assert(mem:read_u32(0xf9800008)==256)
        for y=0,479 do
            assert(pixel(63,y)==4 and pixel(576,y)==4,"horizontal clip")
        end
        for x=0,639 do
            assert(pixel(x,68)==4 and pixel(x,411)==4,"vertical clip")
        end
    end
    local function cursor()
        emu.wait(.5)
        local pos=get(6)
        local x,y=pos&65535,pos>>16
        local count=0
        for j=0,341 do for i=0,511 do
            if pixel(i+64,j+69)~=mem:read_u8(0x110000+j*512+i) then
                assert(i>=x and i<x+16 and j>=y and j<y+16,"cursor residue")
                count=count+1
            end
        end end
        assert(count>10,"no visible cursor")
    end
    snap("desktop");frame()
    travel(305,150);cursor();travel(501,331);cursor();frame()
    local drive
    for _,d in pairs(m.images) do if d.exists then drive=d end end
    click(80,105);click(80,105);wait(9,1);snap("files")
    click(62,27);click(89,173)
    emu.wait(1);assert(not drive.exists);assert(not drive:load("M7.dsk"))
    emu.wait(1);click(25,69);expect(10,0)
    typekeys("d");wait(9,2)
    local function interpreted()
        expect(110,1);expect(118,0);expect(119,0)
    end
    typekeys("click.exe\r");wait(9,8);wait(125,48);wait(93,1);emu.wait(.6);snap("guest")
    click(106,110);wait(125,49);wait(93,1);emu.wait(.5);snap("click");interpreted()
    click(51,51);wait(9,2);expect(81,1)
    local retail=false
    if retail then
        typekeys("clock.exe\r");wait(9,8);wait(123,1);wait(93,1);emu.wait(2)
        local function dial()
            local h=0
            for y=73,163 do for x=40,167 do h=(h*33+pixel(x+64,y+69))&0xffffffff end end
            return h
        end
        local reads,first=get(136),dial()
        snap("digital");interpreted();frame();emu.wait(3.5)
        assert(get(136)>reads and dial()~=first,"clock tick")
        click(60,64);emu.wait(.5);click(60,78);emu.wait(4);snap("analog")
        assert(get(9)==8 and get(123)>0 and dial()~=first)
        click(42,46);wait(9,2);expect(81,1)
    end
    typekeys("cgtris.exe\r");wait(87,4)
    emu.wait(7);snap("cga");interpreted();frame()
    local colors={}
    for j=0,199 do for i=0,319 do
        local c=pixel(64+96+i,69+71+j)
        assert(c>=16 and c<=31,"CGA index")
        colors[c]=true
    end end
    local n=0
    for _ in pairs(colors) do n=n+1 end
    assert(n>=3,"CGA palette")
    abort();wait(9,2);expect(81,7)
    typekeys("exit\r");wait(9,4);emu.wait(1);snap("return");frame()
    print("PASS DAFB, indexed cursor, native windows, ClickCount, CGA colors",n,"retail Clock",retail)
end
