# Each fan is a small Blender model. One set is instanced around the full bowl in Unreal.
# The vertex finish channel separates torso, arms, signs and fabric for the crowd shader.
for k,(team,trim,ink) in enumerate(teams):
    for j in range(6):
        new('Fan'+str(k*6+j))
        c=[team,white,team,ink,trim,team][j]
        coat=['73422f','5b3941','b65b35','764036','dd9055','583130'][j]
        h=38+j%3
        ball((0,0,14),(13,17,20),c,12,9,6)
        ball((0,0,h),(16,19,15),coat,12,10,7)
        ball((12,0,h-3),(6,13,8),'e7ae78',12,8,4)
        ball((18,0,h-1),(3,4,2.5),'14132a',12,6,4)
        for d in (-1,1):
            ball((-3,d*15,h+9),(4,5,5),coat,12,6,4)
            ball((14,d*7,h+3),(2.1,2.4,2.8),'091224',12,5,4)
            raised=j in (0,2,4) or d==1
            tip=(9,d*(21 if raised else 16),42 if raised else 12)
            pipe([(0,d*11,20),(4,d*18,27 if raised else 17),tip],[6.4,5.5,4.6],c,12,6)
            ball(tip,(5.8,5,6.1),coat,12,6,4)
        if j%2==0:
            ball((0,0,h+10),(15,18,6),team,12,10,4)
            ball((12,0,h+9),(12,16,2),trim,12,8,4)
        else:
            ball((0,0,h+7),(15,19,3.4),trim,12,10,4)
        ball((1,0,23),(15,17,4),trim if j%2 else white,12,9,4)
        if j in (0,4):
            pipe([(10,21,42),(10,22,61)],2.6,trim,14,5)
            ball((10,22,62),(3,3,3),white,14,5,4)
        if j==3:
            pipe([(5,17,33),(5,17,82)],1.3,white,12,6)
            for b in range(3):
                last=None
                for m in range(11):
                    v=m/10
                    color=team if b!=1 else trim
                    row=[pt((5+sin(v*5)*5,17+v*38,82-i*8+sin(v*5)*3),color,16+v*.5) for i in (b,b+1)]
                    if last:face([last[0],last[1],row[1],row[0]])
                    last=row
        finish()
