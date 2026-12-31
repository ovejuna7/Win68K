return function(m,get,expect,click,typekeys,screen,check_pointer,wait,abort,travel,button)
    local drive
    for _,d in pairs(m.images) do if d.exists then drive=d end end
    click(80,105);click(80,105);wait(9,1)
    click(62,27);click(89,173)
    emu.wait(0.6);assert(not drive.exists);assert(not drive:load("M7.dsk"))
    emu.wait(1);click(25,69);expect(10,0)
    typekeys("d");wait(9,2)
    local function control()
        typekeys("click.exe\r");wait(9,8);wait(93,1);expect(125,48)
        click(106,110);wait(125,49);wait(93,1)
        click(51,51);wait(9,2);expect(81,1);expect(83,0)
        print("PASS control",get(112))
    end
    local check=(function()
-- TEST
    end)()
    check(m,get,expect,click,typekeys,screen,wait,control,-- OPTIONS
    )
end
