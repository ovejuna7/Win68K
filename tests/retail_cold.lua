return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    local mem=m.devices[":maincpu"].spaces["program"]
    typekeys("a:notepad.exe\r")
    wait(9,8);wait(93,1)
    click(50,60);emu.wait(0.35);click(55,95);wait(128,1)
    typekeys("b:edited.txt\r");wait(128,0);wait(140,13)
    local text="abcone\r\ntwo\r\n"
    for i=1,#text do assert(mem:read_u8(get(144)+i-1)==text:byte(i)) end
    expect(143,0)
    emu.wait(0.5);screen:snapshot("cold-open.png")
    click(42,46);wait(9,2);expect(81,1);expect(83,0)
    print("PASS cold process reopened EDITED.TXT on restored exchange partition")
    control()
end
