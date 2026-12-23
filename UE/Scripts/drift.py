"""One time-based vertex shader for the small transient contact dust layers."""
import unreal as u
e=u.MaterialEditingLibrary
P=u.MaterialProperty
tools=u.AssetToolsHelpers.get_asset_tools()
where='/Game/Look'
key='M_ContactMist'
path=where+'/'+key
mat=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else tools.create_asset(key,where,u.Material,u.MaterialFactoryNew())
e.delete_all_material_expressions(mat)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('two_sided',True)
def new(kind,x,y,**options):
 n=e.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
 for a,v in options.items():n.set_editor_property(a,v)
 return n
def feed(n,d,p='',s=''):
 assert e.connect_material_expressions(n,s,d,p),(p,s)
def custom(x,y,desc,num,code,**pins):
 inputs=[]
 for name in pins:
  inp=u.CustomInput()
  inp.set_editor_property('input_name',name)
  inputs.append(inp)
 f=new('Custom',x,y,description=desc,inputs=inputs,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(num)))
 for name,obj in pins.items():feed(obj,f,name)
 return f
def output(n,key):
 assert e.connect_material_property(n,'',getattr(P,'MP_'+key))
coords=[new('TextureCoordinate',-1640,i*168,coordinate_index=i) for i in range(4)]
power=new('ScalarParameter',-1650,-360,parameter_name='Weight',default_value=.8)
birth=new('ScalarParameter',-1650,-600,parameter_name='Epoch',default_value=0.)
clock=new('Time',-1650,-790)
elapsed=new('Subtract',-1310,-643)
feed(clock,elapsed,'A');feed(birth,elapsed,'B')
camera=new('CameraPositionWS',-1640,690)
world=new('WorldPosition',-1640,854)
relative=new('Subtract',-1270,761)
feed(camera,relative,'A');feed(world,relative,'B')
move=custom(-740,110,'Contact dust - face viewer and advect',3,r"""
float t=clamp(Age,0.0,1.58);
float u=saturate(t/max(0.22,Life.x));
float scale=Depth.y*(0.50+ForceValue)*(0.21+sqrt(u)*1.29);
float3 shift=float3(Drift,Depth.x)*(31.0+(68.0+92.0*ForceValue)*sqrt(t));
float3 look=normalize(EyeDir-shift);
float3 side=normalize(cross(abs(look.z)>0.998?float3(0,1,0):float3(0,0,1),look));
float3 vertical=cross(look,side);
float s,c;sincos(Life.y+u*0.54,s,c);
float2 p=float2(UV.x-0.5,0.5-UV.y);
float2 xy=p*float2(1.0,0.91)*scale;
return shift+side*(xy.x*c+xy.y*s)+vertical*(xy.y*c-xy.x*s)-float3(0.0,p);
""",Age=elapsed,ForceValue=power,UV=coords[0],Drift=coords[1],Depth=coords[2],Life=coords[3],EyeDir=relative)
output(move,'WORLD_POSITION_OFFSET')
tex=new('TextureSample',-900,-1090,texture=u.load_asset(where+'/Dust'))
feed(coords[0],tex,'UVs')
tint=new('Constant3Vector',-588,-821,constant=u.LinearColor(.33,.26,.204,1))
multiply=new('Multiply',-310,-970)
feed(tex,multiply,'A','RGB');feed(tint,multiply,'B')
output(multiply,'EMISSIVE_COLOR')
fade=custom(-807,-434,'Fade and thin out light contacts',1,r"""
float u=saturate(Age/max(0.22,Life.x));
return 0.46*smoothstep(0.0,0.125,u)*(1.0-smoothstep(0.0,1.0,u));
""",Age=elapsed,Life=coords[3])
op=new('Multiply',-358,-485)
feed(tex,op,'A','A');feed(fade,op,'B')
blur=new('DepthFade',-140,-410,fade_distance_default=28.0)
feed(op,blur,'Opacity');output(blur,'OPACITY')
e.recompile_material(mat)
assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
u.log('CONTACT_MIST_READY')
