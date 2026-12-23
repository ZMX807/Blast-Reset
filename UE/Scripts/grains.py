"""Author the instanced fine-debris vertex animation shader. No plugin or render target required."""
import unreal as u
e=u.MaterialEditingLibrary
dest='/Game/Look'
key='M_CinderFlow'
path=dest+'/'+key
tools=u.AssetToolsHelpers.get_asset_tools()
mat=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else tools.create_asset(key,dest,u.Material,u.MaterialFactoryNew())
e.delete_all_material_expressions(mat)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
def new(kind,x,y,**options):
 obj=e.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
 for name,value in options.items():obj.set_editor_property(name,value)
 return obj
def feed(a,b,d='',s=''):
 assert e.connect_material_expressions(a,s,b,d),(s,d)
def out(obj,slot):
 assert e.connect_material_property(obj,'',getattr(u.MaterialProperty,'MP_'+slot))
code=r"""
// Per-vertex attributes are constant on each cosmetic chip, except offset.
// Solve the two short bounces analytically. No CPU transform or readback.
float3 d=float3(Corner.xy,Basis.x);
float3 v=float3(Basis.y,Travel.xy);
float t=clamp(ClockTime-StartTime,0.0,7.0);
float key=abs(Fall.y);
float z0=max(0.1,Fall.x);
float landing=sqrt(max(0.01,v.z*v.z+1960.0*z0));
float a=(v.z+landing)*(1.0/980.0);
float spring=0.14+0.123*key;
float b=landing*spring;
float c=b*spring;
float t0=min(t,a);
float t1=clamp(t-a,0.0,b*(2.0/980.0));
float t2=clamp(t-a-b*(2.0/980.0),0.0,c*(2.0/980.0));
float rise=(v.z-490.0*t0)*t0+(b-490.0*t1)*t1+(c-490.0*t2)*t2;
float lateral=2.5*(1.0-exp(-0.4*t0))+(0.27+key*0.20)*t1+0.13*t2;
float spin=(2.7+key*8.51)*(t0+0.53*t1+0.28*t2)*sign(Fall.y);
float3 axis=normalize(float3(0.71+key,0.49-1.76*key,-0.55+key*1.76));
float s,co;sincos(spin,s,co);
float3 turned=d*co+cross(axis,d)*s+axis*dot(axis,d)*(1.0-co);
float endScale=1.0-smoothstep(3.20+key*1.65,4.0+key*1.65,t);
return float3(v.xy*lateral,rise)+turned*endScale-d;
"""
args=['Corner','Basis','Travel','Fall','ClockTime','StartTime']
inputs=[]
for name in args:
 i=u.CustomInput()
 i.set_editor_property('input_name',name)
 inputs.append(i)
move=new('Custom',-532,370,description='Fine debris - GPU flight, spin and bounce',code=code,
         output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,inputs=inputs)
for i,name in enumerate(args[:4]):feed(new('TextureCoordinate',-1110,350+i*157,coordinate_index=i),move,name)
feed(new('Time',-1100,1010),move,'ClockTime')
feed(new('ScalarParameter',-1100,1170,parameter_name='Epoch',default_value=0.0),move,'StartTime')
out(move,'WORLD_POSITION_OFFSET')
paint=new('VertexColor',-940,-240)
out(paint,'BASE_COLOR')
m=new('Multiply',-370,32)
feed(paint,m,'A')
feed(new('Constant',-721,122,r=.244),m,'B')
out(m,'EMISSIVE_COLOR')
out(new('Constant',-270,227,r=.836),'ROUGHNESS')
e.recompile_material(mat)
assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
u.log('CINDER_FLOW_READY')
