return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    for i=1,2 do
        typekeys("a:recorder.exe\r");wait(9,8);wait(93,1)
        expect(129,2);expect(128,0)
        screen:snapshot("recorder"..i..".png")
        for j=1,2 do
            local before=get(124)
            click(140,62);emu.wait(.6)
            screen:snapshot("options"..i.."-"..j..".png")
            click(50,111);emu.wait(.6)
            assert(get(124)>before,"missing options command")
        end
        if i==1 then
            click(92,62);emu.wait(.6);click(50,95)
            wait(128,1);wait(129,22);wait(93,1)
            click(45,62);typekeys("test")
            screen:snapshot("record-name.png")
            typekeys("\r");wait(128,0);wait(93,1)
            local cb=get(122)
            typekeys("ab");emu.wait(.8)
            assert(get(122)>=cb+4,"expected keyboard and window callbacks")
            click(42,46);wait(128,1);wait(129,6);wait(93,1)
            screen:snapshot("suspended.png")
            click(195,197);emu.wait(.4);typekeys("\r")
            -- WM_CLOSE resumes after Cancel Recording and exits the task.
        else click(42,46) end
        wait(9,2);expect(81,1);expect(83,0)
    end
    print("PASS Recorder, options toggles, macro dialog, suspend, cancel, exit and reload")
    control()
end
