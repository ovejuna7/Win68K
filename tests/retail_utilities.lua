return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    for i=1,2 do
        typekeys("a:taskman.exe\r");wait(9,8);wait(93,1)
        expect(128,1);expect(129,8)
        screen:snapshot("tasks"..i..".png")
        click(350,225);wait(9,2);expect(81,1);expect(83,0)
        typekeys("a:regedit.exe\r");wait(9,8);wait(93,1)
        expect(128,0);expect(129,4)
        screen:snapshot("classes"..i..".png")
        click(41,45);wait(9,2);expect(81,1);expect(83,0)
        print("PASS Task List cancel and Registration Editor owned dialog close",i,get(112))
    end
    control()
end
