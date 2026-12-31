return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    typekeys("a:charmap.exe\r");wait(9,8);wait(93,1)
    screen:snapshot("font.png")
    local mem=m.devices[":maincpu"].spaces["program"]
    local at=CLIPBOARD_ADDRESS
    assert(mem:read_u8(at)~=66,"clipboard already contains B")
    click(45,142);emu.wait(.6);click(460,117);emu.wait(.6)
    screen:snapshot("selection.png")
    click(460,148);emu.wait(1)
    print("selection",mem:read_u8(at),mem:read_u8(at+1),get(123))
    assert(mem:read_u8(at)==66 and mem:read_u8(at+1)==0,"expected B and NUL")
    click(460,78);wait(9,2);expect(81,1);expect(83,0)
    print("PASS Character Map grid, Select, clipboard bytes and clean close")
    control()
end
