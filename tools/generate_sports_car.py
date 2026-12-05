"""Generate the original Aurora GT asset; no external models or dependencies."""
from pathlib import Path
import math

ROOT = Path(__file__).resolve().parents[1]
vertices, faces = [], []
palette = {
    'paint': (22, 176, 177), 'glass': (24, 61, 86), 'rubber': (29, 32, 38),
    'carbon': (34, 42, 49), 'alloy': (191, 211, 218), 'brake': (239, 77, 45),
    'headlight': (226, 250, 255), 'taillight': (255, 39, 64),
    'amber': (255, 174, 41), 'chrome': (222, 235, 240),
}

def face(points, material):
    # Triangulate here so the runtime does not need to triangulate this asset.
    for i in range(1, len(points)-1):
        tri = [points[0], points[i], points[i+1]]
        a, b, c = tri
        u, v = [b[j]-a[j] for j in range(3)], [c[j]-a[j] for j in range(3)]
        n = [u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
        length = math.sqrt(sum(t*t for t in n))
        if length < 1e-10:
            continue
        # Subtle baked faceting: the engine intentionally has no dynamic lighting.
        light = abs(sum(n[j]*(-0.36,0.82,-0.44)[j] for j in range(3))/length)
        shade = 7 if material in ('headlight','taillight','amber') else round(2+5*light)
        ids=[]
        for p in tri:
            key=tuple(round(x,6) for x in p)
            if key not in vertex_ids:
                vertex_ids[key]=len(vertices)+1; vertices.append(key)
            ids.append(vertex_ids[key])
        faces.append((ids,f'{material}_{shade}'))
vertex_ids={}

def box(center, size, material):
    x,y,z=center; a,b,c=[t/2 for t in size]
    p=[(x+sx*a,y+sy*b,z+sz*c) for sx,sy,sz in
       [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
    for ids in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(3,7,6,2),(0,4,7,3),(1,2,6,5)]:
        face([p[i] for i in ids],material)

def loft(rings, material, caps=True):
    for a,b in zip(rings,rings[1:]):
        for i in range(len(a)):
            face([a[i],a[(i+1)%len(a)],b[(i+1)%len(b)],b[i]], material)
    if caps:
        face(list(reversed(rings[0])),material);face(rings[-1],material)

# Sculpted wedge body: lower sill, broad shoulders and gently crowned hood.
rings=[]
for z,w,top in [(-2.35,.82,.55),(-2.15,.99,.68),(-1.55,1.03,.83),
                (-.75,.98,.88),(.65,1.00,.90),(1.55,1.06,.87),(2.15,.96,.78),(2.32,.84,.67)]:
    rings.append([(-w*.88,.28,z),(w*.88,.28,z),(w,.48,z),(w*.96,top-.09,z),
                  (w*.72,top,z),(0,top+.035,z),(-w*.72,top,z),(-w*.96,top-.09,z),(-w,.48,z)])
loft(rings,'paint')
box((0,.26,-2.20),(1.90,.09,.38),'carbon')
box((0,.27,2.12),(1.93,.12,.44),'carbon')
for side in (-1,1):
    box((side*.99,.30,0),( .13,.10,2.40),'carbon')

# Cabin: windshield, roof and rear glass, with explicit pillars.
front=[(-.72,.89,-.80),(.72,.89,-.80),(.60,1.42,-.13),(-.60,1.42,-.13)]
rear=[(-.60,1.42,.72),(.60,1.42,.72),(.75,.91,1.40),(-.75,.91,1.40)]
face(front,'glass');face(rear,'glass')
face([(-.60,1.42,-.13),(.60,1.42,-.13),(.60,1.42,.72),(-.60,1.42,.72)],'paint')
for side in (-1,1):
    face([(side*.72,.89,-.80),(side*.60,1.42,-.13),(side*.60,1.42,.72),(side*.75,.91,1.40)],'paint')
    # Slightly offset inset window panels avoid coplanar overlap.
    def sidepoint(y,z):
        return (side*(.752-(y-.91)*.28+.008),y,z)
    face([sidepoint(.96,-.64),sidepoint(1.36,-.10),sidepoint(1.36,.22),sidepoint(.96,.22)],'glass')
    face([sidepoint(.96,.30),sidepoint(1.36,.30),sidepoint(1.36,.68),sidepoint(.96,1.24)],'glass')
    box((side*.92,1.00,-.55),(.30,.12,.23),'carbon')
    box((side*1.065,1.005,-.55),(.014,.075,.16),'alloy')
    box((side*.984,.78,.50),(.025,.035,.22),'chrome')
    # Lower side intake and front fender vents.
    box((side*1.015,.57,.86),(.025,.14,.36),'carbon')
    for z in (-1.22,-1.10,-.98):
        box((side*.94,.795,z),(.12,.018,.045),'carbon')

# Front grille and luminous strips; rear diffuser and exhaust outlets.
box((0,.43,-2.355),(1.10,.17,.035),'carbon')
for x in (-.42,-.21,0,.21,.42):
    box((x,.43,-2.379),(.018,.13,.016),'alloy')
for side in (-1,1):
    box((side*.64,.565,-2.35),(.34,.065,.045),'headlight')
    box((side*.82,.52,-2.32),(.035,.045,.06),'amber')
    box((side*.57,.625,2.323),(.44,.055,.025),'taillight')
    box((side*.65,.30,2.365),(.22,.12,.12),'chrome')
    box((side*.65,.30,2.431),(.16,.07,.008),'carbon')
for x in (-.48,-.24,0,.24,.48):
    box((x,.23,2.21),(.035,.19,.34),'carbon')
# Rear wing and its supports.
for side in (-1,1):
    box((side*.59,.99,1.96),(.07,.40,.10),'carbon')
box((0,1.20,1.97),(2.12,.085,.34),'carbon')
for side in (-1,1):
    box((side*1.055,1.23,1.97),(.045,.19,.36),'paint')

# Four 24-sided tires with rounded shoulders, brake discs and five split spokes.
N=24
for side in (-1,1):
    for zc in (-1.48,1.43):
        yc=.43
        profiles=[(.86,.33),(.90,.415),(1.10,.415),(1.16,.35)]
        wheel=[]
        for x,r in profiles:
            wheel.append([(side*x,yc+r*math.cos(2*math.pi*i/N),zc+r*math.sin(2*math.pi*i/N)) for i in range(N)])
        loft(wheel,'rubber',False)
        # Sidewall annulus leaves the wheel face open.
        outer=wheel[-1]
        inner=[(side*1.165,yc+.285*math.cos(2*math.pi*i/N),zc+.285*math.sin(2*math.pi*i/N)) for i in range(N)]
        for i in range(N):
            j=(i+1)%N;face([outer[i],outer[j],inner[j],inner[i]],'rubber')
        disc=[(side*1.17,yc+.267*math.cos(2*math.pi*i/N),zc+.267*math.sin(2*math.pi*i/N)) for i in range(N)]
        face(disc,'carbon')
        for i in range(N):
            j=(i+1)%N;face([inner[i],inner[j],disc[j],disc[i]],'alloy')
        box((side*1.18,yc+.13,zc+.15),(.025,.19,.085),'brake')
        for i in range(5):
            theta=2*math.pi*i/5
            for offset in (-.055,.055):
                angle=theta+offset
                def spoke(r,t):
                    return (side*1.20,yc+r*math.cos(t),zc+r*math.sin(t))
                face([spoke(.065,angle-.16),spoke(.275,angle-.045),spoke(.275,angle+.045),spoke(.065,angle+.16)],'alloy')
        hub=[(side*1.21,yc+.072*math.cos(2*math.pi*i/12),zc+.072*math.sin(2*math.pi*i/12)) for i in range(12)]
        face(hub,'chrome')

assets=ROOT/'assets'
with (assets/'aurora_gt.obj').open('w') as out:
    out.write('# Original procedural Aurora GT sports car. Y up, front -Z.\nmtllib aurora_gt.mtl\no AuroraGT\n')
    for v in vertices:out.write('v '+' '.join(f'{x:.6f}' for x in v)+'\n')
    current=None
    for ids,material in faces:
        if material!=current:out.write(f'usemtl {material}\n');current=material
        out.write('f '+' '.join(map(str,ids))+'\n')
with (assets/'aurora_gt.mtl').open('w') as out:
    out.write('# Opaque palette with baked facet shading for the software renderer.\n')
    for name,rgb in palette.items():
        for shade in range(8):
            factor=.52+.48*shade/7
            out.write(f'\nnewmtl {name}_{shade}\nKd '+' '.join(f'{c*factor/255:.6f}' for c in rgb)+'\nd 1.0\n')
print(f'Generated Aurora GT: {len(vertices)} vertices, {len(faces)} triangles')
