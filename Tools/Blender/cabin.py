"""Cabin assemblies in road coordinates. The seat reference is the driver's eye."""
from math import cos, sin, tau
from palette import paint as P
from vehicles import BLACK, METAL, INSET, MIRROR, oval

VINYL = (P.Ink, 247)
BELT = P.Ink
SEAM = P.Butter


def wheel(b, x, y, z, radius, dash, belt):
    def rim(t):
        return (x+radius*cos(t), y+radius*.88*sin(t), z+radius*.47*sin(t))
    for j in range(16):
        a, end = rim(tau*j/16), rim(tau*(j+1)/16)
        b.tube(a,end,.0038,BLACK,6)
        if j in (0,8,12):
            b.tube((x,y,z),a,.0049,VINYL,5)
    b.tube((x,y,z),(x,belt-.016,dash-.022),.009,BLACK,7)
    # A pair of hands wraps the wheel at nine and three. Driver arms finish
    # just behind these grips, in the same eye-relative frame in every body.
    skin=0xb86c48
    for side in (-1,1):
        xg=x+side*radius
        b.tube((xg,y-.017,z-.023),(xg,y-.003,z-.005),.008,skin,7)
        oval(b,xg,y,z-.003,.009,.012,.008,skin)
        for i in range(4):
            dy=(i-1.5)*.0045
            b.tube((xg+side*.006,y+dy,z+.47*dy),(xg-side*.003,y+dy,z+.006+.47*dy),.0022,skin,5)
        b.tube((xg,y+.004,z-.006),(xg-side*.009,y+.009,z),.0032,skin,6)
    oval(b,x,y,z,.014,.012,.009,VINYL)
    b.box(x,y,z-.009,.008,.003,.002,(P.Butter,75))


def chair(b,x,eye,z,cloth):
    # Upholstered cushion and bolsters, sloping back and adjustable headrest.
    b.box(x,eye-.117,z+.021,.115,.024,.102,cloth)
    last = None
    for drop, width, reach in ((.127,.055,.012),(.088,.061,0),(.049,.057,-.008),(.034,.046,-.011)):
        row = [(x+a*width,eye-drop,z+reach+d) for a,d in
               ((-.77,-.019),(-1,-.008),(-.96,.015),(-.76,.023),(-.56,.011),
                (.56,.011),(.76,.023),(.96,.015),(1,-.008),(.77,-.019),(-.77,-.019))]
        if last:
            b.strip(last,row,[cloth,cloth,cloth,cloth,cloth,cloth,cloth,cloth,cloth,VINYL])
        last=row
    b.panel(row[:-1],cloth)
    # Channel quilting on the face and a contrast insert behind each seat.
    for i in range(-2,3):
        b.tube((x+i*.012,eye-.106,z+.018),(x+i*.012,eye-.043,z+.002),.0023,cloth,5)
    for dy,dz in ((-.065,-.017),(-.054,-.019)):
        b.tube((x-.037,eye+dy,z+dz),(x+.037,eye+dy,z+dz),.0016,(P.Butter,247),5)
    for side in (-1,1):
        b.tube((x+side*.018,eye-.039,z-.013),(x+side*.018,eye-.015,z-.014),.002,METAL,5)
        b.tube((x+side*.035,eye-.098,z+.018),(x+side*.033,eye-.042,z+.005),.0013,SEAM,4)
    oval(b,x,eye-.006,z-.014,.042,.026,.023,cloth)


def interior(b,name,w,l,front,back,hood,roof,belt):
    x = w*.43
    z = (front-.15)*l
    eye = roof-.071
    cloth = ({'taxi':P.Chai,'sedan':P.Peacock,'suv':P.River,
              'hatchback-sports':P.Plum}.get(name,P.Bottle),247)
    for side in (-1,1):
        chair(b,side*x,eye,z-.038,cloth)
        # Interior pull, armrest, window switch and belt guide.
        b.box(side*w*.788,belt-.032,z,.017,.014,.113,VINYL)
        b.box(side*w*.761,belt-.013,z,.006,.004,.029,METAL)
        b.box(side*w*.765,belt-.024,z+.033,.007,.003,.012,INSET)
        if name!='delivery':
            rear=(back+.076)*l
            chair(b,side*x,eye-.009,rear,cloth)
            b.box(side*x,belt-.014,rear,.152,.025,.098,cloth)
    if name=='delivery':
        b.box(0,(roof+belt)*.5-.012,z-.094,w*1.45,roof-belt-.012,.009,VINYL)
    # Upper fascia follows the bottom edge of the sloped glass. Glove box
    # and instruments face the occupants. The steering wheel sits at hand height.
    dash = (hood-.1)*l
    b.box(0,belt-.021,dash,1.535*w,.047,.074,VINYL)
    b.box(0,belt+.003,dash,1.525*w,.006,.073,BLACK)
    b.box(0,belt-.012,dash-.038,1.51*w,.005,.003,(P.Butter,75))
    b.box(-x,belt-.018,dash-.041,.039,.006,.003,BLACK)
    oval(b,x,belt+.002,dash-.031,.047,.018,.033,BLACK)
    for j in (-1,1):
        gx=x+.018*j
        b.tube((gx,belt,dash-.052),(gx,belt,dash-.068),.014,METAL,12)
        b.tube((gx,belt,dash-.068),(gx,belt,dash-.07),.012,INSET,12)
        b.tube((gx,belt,dash-.071),(gx+.006*j,belt+.008,dash-.071),.001,P.Mango,3)
        for k in range(4):
            b.box(.021*j,belt-.004+.003*k,dash-.038,.031,.001,.003,INSET)
    b.box(0,belt-.029,dash-.041,.066,.036,.007,BLACK)
    b.box(0,belt-.029,dash-.045,.055,.026,.002,P.Peacock)
    b.box(0,belt-.066,z+.047,.042,.029,.108,VINYL)
    b.tube((0,belt-.056,z+.062),(0,belt-.029,z+.058),.003,METAL,5)
    oval(b,0,belt-.026,z+.058,.008,.008,.009,BLACK)
    wheel(b,x,eye-.062,z+.073,.037,dash,belt)
    # Shoulder restraint from pillar to buckle, over the seated driver's torso.
    b.tube((x+.049,eye-.021,z),(x+.038,eye-.038,z+.023),.003,BELT)
    b.panel([(x+.039,eye-.037,z+.024),(x+.032,eye-.035,z+.024),
             (x-.049,eye-.122,z+.026),(x-.042,eye-.124,z+.026)],BELT)
    # Roof lining and rear-view mirror. The mirror is visible through the windshield.
    # Leave .055 clear above the eye, even under the padded headlining.
    b.box(0,roof-.012,(front+back)*l*.5,1.27*w,.004,(front-back)*l*.74,P.Cream)
    mirror = front*l+.005
    b.tube((0,roof-.022,mirror),(0,roof-.047,mirror),.004,BLACK)
    b.box(0,roof-.049,mirror,.061,.017,.009,BLACK)
    b.box(0,roof-.049,mirror-.005,.056,.013,.002,MIRROR)
    if name=='taxi':
        b.box(-.056,belt+.019,dash,.056,.032,.029,BLACK)
        b.box(-.056,belt+.019,dash+.015,.047,.022,.003,0x466959)
