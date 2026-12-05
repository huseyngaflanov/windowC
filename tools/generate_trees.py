"""Create original low-poly tree meshes, rooted at (0,0,0), Y up."""
from pathlib import Path
import math

ASSETS = Path(__file__).resolve().parents[1] / 'assets'

class Mesh:
    def __init__(self):
        self.vertices=[];self.indices={};self.faces=[]
    def face(self, points, material):
        for i in range(1,len(points)-1):
            tri=[points[0],points[i],points[i+1]]
            a,b,c=tri
            u=[b[j]-a[j] for j in range(3)];v=[c[j]-a[j] for j in range(3)]
            n=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
            length=math.sqrt(sum(t*t for t in n))
            if length<1e-9:continue
            light=abs(sum(n[j]*(-.4,.8,-.44)[j] for j in range(3))/length)
            shade=min(7,round(1+6*light))
            ids=[]
            for p in tri:
                p=tuple(round(t,6) for t in p)
                if p not in self.indices:
                    self.indices[p]=len(self.vertices)+1;self.vertices.append(p)
                ids.append(self.indices[p])
            self.faces.append((ids,f'{material}_{shade}'))
    def branch(self,a,b,r0,r1):
        axis=[b[j]-a[j] for j in range(3)]
        length=math.sqrt(sum(t*t for t in axis));axis=[t/length for t in axis]
        # Cross with X; all branches here have a nonzero vertical component.
        u=[0,axis[2],-axis[1]];length=math.sqrt(sum(t*t for t in u));u=[t/length for t in u]
        v=[axis[1]*u[2]-axis[2]*u[1],axis[2]*u[0]-axis[0]*u[2],axis[0]*u[1]-axis[1]*u[0]]
        rings=[]
        for center,r in ((a,r0),(b,r1)):
            rings.append([tuple(center[j]+r*(u[j]*math.cos(i*math.tau/8)+v[j]*math.sin(i*math.tau/8)) for j in range(3)) for i in range(8)])
        for i in range(8):self.face([rings[0][i],rings[0][(i+1)%8],rings[1][(i+1)%8],rings[1][i]],'bark')
        self.face(list(reversed(rings[0])),'bark');self.face(rings[1],'bark')
    def crown(self,center,radii,phase=0):
        rings=[];segments=10
        for latitude in (-math.pi/2,-math.pi/3,-math.pi/6,0,math.pi/6,math.pi/3,math.pi/2):
            ring=[]
            for i in range(segments):
                theta=math.tau*i/segments+phase
                ring.append((center[0]+radii[0]*math.cos(latitude)*math.cos(theta),
                             center[1]+radii[1]*math.sin(latitude),
                             center[2]+radii[2]*math.cos(latitude)*math.sin(theta)))
            rings.append(ring)
        for a,b in zip(rings,rings[1:]):
            for i in range(segments):self.face([a[i],a[(i+1)%segments],b[(i+1)%segments],b[i]],'leaf')
    def save(self,name):
        with (ASSETS/(name+'.obj')).open('w') as out:
            out.write(f'# Original {name}; root at origin, Y up.\nmtllib tree_materials.mtl\no {name}\n')
            for v in self.vertices:out.write('v '+' '.join(f'{t:.6f}' for t in v)+'\n')
            previous=None
            for ids,material in self.faces:
                if material!=previous:out.write('usemtl '+material+'\n');previous=material
                out.write('f '+' '.join(map(str,ids))+'\n')
        print(name,len(self.vertices),'vertices',len(self.faces),'triangles')

big=Mesh()
big.branch((0,0,0),(0,3.7,0),.34,.13)
for end in [(-1.1,3.9,.15),(.95,4.1,.35),(.15,4.3,-.85)]:
    big.branch((.04,2.2,0),end,.16,.065)
for center,radii,phase in [((0,4.8,0),(1.45,1.7,1.35),0),
                            ((-1.05,3.9,.15),(1.25,1.25,1.25),.2),
                            ((1.0,4.1,.35),(1.25,1.35,1.25),.4),
                            ((.1,4.0,-.95),(1.25,1.35,1.1),.1)]:
    big.crown(center,radii,phase)
big.save('big_tree')
small=Mesh()
small.branch((0,0,0),(0,1.8,0),.16,.07)
small.branch((0,.9,0),(-.38,1.9,.1),.085,.035)
small.branch((0,1.0,0),(.4,2.0,0),.085,.035)
small.crown((0,2.05,0),(.87,1.05,.82),.15)
small.crown((-.4,1.65,.1),(.62,.65,.60),.3)
small.crown((.4,1.8,0),(.62,.70,.60),.1)
small.save('small_tree')
with (ASSETS/'tree_materials.mtl').open('w') as out:
    out.write('# Opaque green foliage and brown bark with baked facet shading.\n')
    for name,rgb in [('leaf',(83,155,56)),('bark',(126,80,43))]:
        for shade in range(8):
            factor=.50+.50*shade/7
            out.write(f'\nnewmtl {name}_{shade}\nKd '+' '.join(f'{c*factor/255:.6f}' for c in rgb)+'\nd 1.0\n')
