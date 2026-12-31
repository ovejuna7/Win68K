-- Optional long SE/30 test. Reproduce a shuffled deck from the diagnostic seed,
-- find a finishable game, then perform every action through the emulated ADB.
-- All indices for piles are zero based. Card arrays have Lua's 1-based indices.
local function plan(seed)
    local p,down,moves={},{},{}
    for i=0,12 do p[i]={};down[i]=math.max(0,i-6) end
    local deck=p[0]
    for i=1,52 do deck[i]=i-1 end
    for i=52,2,-1 do
        seed=seed~((seed<<13)&0xffffffff)
        seed=seed~(seed>>17)
        seed=seed~((seed<<5)&0xffffffff)
        local j=seed%i+1
        deck[i],deck[j]=deck[j],deck[i]
    end
    for row=6,12 do
        for i=row,12 do table.insert(p[i],table.remove(deck)) end
    end
    local initial={}
    for i=6,12 do initial[i]=p[i][#p[i]]+1 end
    local function red(c) return c>=13 and c<=38 end
    local order={6,7,8,9,10,11,12,1}
    local count,draws=0,0
    local function step()
        for _,i in ipairs(order) do
            local pile=p[i]
            local c=pile[#pile]
            if c and down[i]==#pile then
                down[i]=down[i]-1
                return {kind="flip",i=i}
            end
            if c and #p[2+c//13]==c%13 then
                table.insert(p[2+c//13],table.remove(pile))
                count=count+1
                return {kind="home",i=i,fan=math.min(#pile,2)}
            end
        end
        for _,i in ipairs(order) do
            local pile=p[i]
            local at=i==1 and #pile or down[i]+1
            local a=pile[at]
            if a then
                for j=6,12 do
                    local b=p[j][#p[j]]
                    if (b and a%13+1==b%13 and red(a)~=red(b)) or
                       (not b and a%13==12 and (i==1 or at>1)) then
                        local move={kind="move",i=i,j=j,fan=math.min(#pile-1,2),down=down[i]}
                        for k=at,#pile do table.insert(p[j],table.remove(pile,at)) end
                        return move
                    end
                end
            end
        end
        if #deck>0 then
            for n=1,math.min(#deck,3) do table.insert(p[1],table.remove(deck)) end
        else
            while #p[1]>0 do table.insert(deck,table.remove(p[1])) end
        end
        return {kind="draw"}
    end
    for n=1,220 do
        local move=step()
        move.home=count
        moves[n]=move
        draws=move.kind=="draw" and draws+1 or 0
        if draws>10 then return end
        if count==52 then return moves,initial end
    end
end
return function(get,expect,click,typekeys,screen,check_pointer)
    click(131,290);click(131,290)
    expect(20,1)
    click(133,155);click(133,155)
    expect(9,5)
    local moves,initial
    for attempt=1,200 do
        moves,initial=plan(get(41))
        if moves then break end
        typekeys("n")
    end
    assert(moves,"no playable deal found")
    for i=6,12 do expect(42+i-6,initial[i]) end
    print("Full game seed",get(41),"actions",#moves)
    local function x(i) return (i-6)*73+34 end
    for n,a in ipairs(moves) do
        if a.kind=="draw" then typekeys(" ")
        else
            local sx=a.i==1 and 102+14*a.fan or x(a.i)
            if a.kind=="home" then
                local sy=a.i==1 and 93 or 232
                click(sx,sy);click(sx,sy)
            elseif a.kind=="flip" then click(sx,202)
            else
                click(sx,a.i==1 and 93 or 144+a.down*3)
                click(x(a.j),201)
            end
        end
        assert(get(33)==n,string.format("move %d %s %s to %s failed, got %d",
            n,a.kind,tostring(a.i),tostring(a.j),get(33)))
        expect(32,a.home)
        if n%20==0 then
            print("Completed",n,"actions, home",a.home)
            emu.wait(0.2);check_pointer()
        end
    end
    expect(40,1)
    emu.wait(5)
    expect(35,0)
    screen:snapshot("cascade.png")
    for i=1,180 do
        if get(35)==7 then break end
        emu.wait(1)
    end
    expect(35,7)
    emu.wait(0.3);screen:snapshot("won.png");check_pointer()
    click(196,226);expect(40,0);expect(30,24);expect(33,0)
    print("PASS complete draw-three game, cascade, victory dialog and new deal")
end
