# Local centimetres. The head, hands, feet and tail are independent animated pieces.
# Finish IDs 6, 7 and 8 are mirrored glass, brushed alloy and wet fur.
fur=['985233','674A50','BF6935','7D3B2E']
for k in range(4):
    team,trim,ink=teams[k//2]
    coat=fur[k]
    mask=['e1ad7e','ccb3a1','ecc090','e7bca3'][k]
    paw=['512735','392638','622a1a','3a1f26'][k]
    new('Otter'+str(k))
    # Tapered, continuous racing suit. Elliptical sections follow the swimmer's spine.
    sections=[(-109,-5,8,10),(-97,-6,28,21),(-73,-4,45,34),(-37,3,51,42),(1,12,55,47),
              (29,26,58,49),(47,42,53,41),(56,56,40,28),(62,60,17,18)]
    # Cubic interpolation smooths transitions between the shoulder and waist.
    def loft(rows):
        rings=[]
        for j in range(len(rows)-1):
            a,b,c,d=[V(rows[max(0,min(len(rows)-1,z))]) for z in [j-1,j,j+1,j+2]]
            for step in range(5):
                t=step/5
                x,z,ry,rz=(b*2+(c-a)*t+(a*2-b*5+c*4-d)*t*t+(-a+b*3-c*3+d)*t**3)*.5
                band=[]
                for m in range(48):
                    u=tau*m/48
                    color=ink if cos(u)<-.5 else team
                    if cos(u)>.54:color='101d32'
                    if m in (8,40):color=trim
                    band.append(pt((x,ry*sin(u),z+rz*cos(u)),color,1))
                if rings:
                    for i in range(48):face([rings[-1][i-1],band[i-1],band[i],rings[-1][i]])
                rings.append(band)
        face(rings[0],False);face(rings[-1][::-1],False)
    loft(sections)
    ball((43,0,29),(34,41,42),mask,8,32,18,rot=(0,-18,0))
    ball((29,0,47),(46,54,32),ink,1,32,20)
    hoop(39,0,49,46,52,5,team)
    hoop(39,0,55,43,49,2.2,trim,2)
    for d in [-1,1]:
        ball((8,48*d,24),(34,16,26),team,1,rot=(0,-17,-6*d))
        for j in range(3):
            pipe([(-69+j*14,d*30,27+j*4),(-61+j*14,d*43,13+j*4),(-52+j*14,d*48,1+j*3)],2.3,trim if j!=2 else white,1,7)
        pipe([(-75,d*21,26),(-42,d*24,44),(-12,d*28,51),(10,d*31,63)],1.7,trim,2,7)
    # Dorsal race number in segmented reflective tape.
    for j in range(k+1):
        y=(j-k*.5)*10
        pipe([(-49,y,42),(-35,y,47),(-18,y,53)],3.3,'effcff',2,8)
    finish()
    new('Head'+str(k))
    ball((0,0,0),(60,62,48),coat,8,56,34)
    ball((13,0,-16),(56,55,35),mask,8,44,28)
    ball((39,0,-15),(35,40,22),mask,8,36,24)
    # Angular, close-fitting swimming goggles with a recessed metal bridge.
    for d in (-1,1):
        ball((-19,d*51,26),(14,13,15),paw,8)
        ball((-9,d*51,26),(8,9,10),coat,8)
        pipe([(37,d*44,6),(6,d*59,4),(-25,d*55,3),(-54,d*25,2),(-60,0,2)],6.1,'131c31',1,9)
        pipe([(37,d*46,8),(6,d*65,6),(-25,d*61,5),(-54,d*31,4),(-65,0,4)],2.3,team,2,8)
        ball((46,d*28,10),(16,30,20),'071127',1,38,24,rot=(d*13,0,d*28))
        ball((49,d*29,10),(15,28,18),trim,7,38,24,rot=(d*13,0,d*28))
        ball((52,d*30,10),(14,26,16),'0d1835' if k<2 else '552334',6,44,26,rot=(d*13,0,d*28))
        pipe([(61,d*9,21),(57,d*27,30),(45,d*43,32),(34,d*55,25)],[2,4.5,3.5,1.4],team,1,9)
        ball((24,d*55,10),(9,6,10),ink,7,20,12)
        ball((27,d*59,10),(4,2.6,5),trim,2,12,9)
        ball((58,d*15,-14),(20,23,14),'ffdbb2',8,32,20)
        for j in range(3):
            ball((75,d*(13+4*j),-15+3*(j%2)),(1.15,1.3,1.15),paw,8,9,6)
            pipe([(70,d*24,-13-j*3),(67,d*49,-10-j*6),(52,d*(77-4*j),-7-j*10)],[.92,.72,.23],'fff1ca',7,6)
        pipe([(73,0,-23),(71,d*8,-26),(68,d*19,-25),(64,d*26,-21)],[1.1,1.7,1.5,.5],paw,8,7)
    pipe([(59,-9,8),(59,0,12),(59,9,8)],4,'091021',7)
    ball((74,0,-5),(9,13,7),'1c1320',1,32,18)
    for d in (-1,1):ball((81,d*6,-6),(2,3,1.6),'080916',8,12,8)
    # Slick swept-back fur ridges.
    for d in (-1,0,1):
        pipe([(11,d*14,37),(-10,d*15,41),(-34,d*18,42),(-52,d*20,47)],[9,11,7,.7],coat,8,13)
    finish()
    new('Paw'+str(k))
    ball((-12,17,0),(21,35,16),team,1,rot=(0,0,32))
    ball((-33,39,-1),(16,22,12),ink,1,rot=(0,0,38))
    ball((-38,45,-1),(14,9,12),trim,2,rot=(0,0,39))
    ball((-53,56,-3),(23,15,9),paw,8,rot=(0,0,-26))
    for j in range(4):
        ball((-70+j*3,56+6*j,-4),(10,4,5),paw,8,15,9,rot=(0,0,-12-5*j))
    finish()
    new('Tail'+str(k))
    pipe([(0,0,0),(-22,0,1),(-53,0,4),(-91,0,14),(-112,0,27),(-120,0,34)],[22,21,16,10,5,1],coat,8,n=24)
    finish()
    new('Foot'+str(k))
    ball((-10,0,0),(28,16,14),coat,8)
    ball((-35,0,0),(28,14,8),paw,8)
    for j in (-1,0,1):ball((-56,j*8,0),(13,5,5),paw,8,12,8,rot=(0,0,-j*12))
    finish()

# Panelled competition ball with recessed channels and luminous endcaps.
new('Starball')
for k,c in enumerate(['f8f3d9','fdb126','fff6dc','182856','fffbda','ffac18','fff8dd','19264a']):
    start=k*tau/8
    rings=[]
    for j in range(37):
        a=pi*(j/36-.5)
        band=[]
        for m in range(15):
            b=start+m/14*tau/8+.42*sin(a*2)
            r=94 if m not in (0,14) else 92.7
            band.append(pt((r*cos(a)*cos(b),r*cos(a)*sin(b),r*sin(a)),c,1))
        if rings:
            for m in range(14):face([rings[-1][m],rings[-1][m+1],band[m+1],band[m]])
        rings.append(band)
    path=[]
    for i in range(1,36):
        a=pi*(i/36-.5); b=start+.42*sin(a*2)
        path.append((92.8*cos(a)*cos(b),92.8*cos(a)*sin(b),92.8*sin(a)))
    pipe(path,.85,'344368',7,8)
for d in (-1,1):
    ball((0,0,89*d),(32,32,7),'131e38',1,n=44)
    hoop(0,0,89*d,30,30,2.65,'ffca35',2)
    hoop(0,0,93*d,19,19,1.3,'e4f3ff',7)
    for j in (-1,0,1):
        pipe([(-7,j*8-4,96*d),(7,j*8+4,96*d)],2.3,'ffdb4a',2,8)
finish()
