"""Author the optional two-sample ember material. Run with the UE Python commandlet."""
import os
import unreal as u
assets=u.AssetToolsHelpers.get_asset_tools()
root='/Game/Look'
path=os.path.join(u.Paths.project_dir(),'Scripts','Roll.png')
task=u.AssetImportTask()
for k,v in dict(filename=path,destination_path=root,automated=True,save=True,replace_existing=True).items():
 task.set_editor_property(k,v)
assets.import_asset_tasks([task])
tex=u.load_asset(root+'/Roll')
assert tex
lib=u.MaterialEditingLibrary
prop=u.MaterialProperty
name='M_Roll'
material=u.load_asset(root+'/'+name) if u.EditorAssetLibrary.does_asset_exist(root+'/'+name) else assets.create_asset(name,root,u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(material)
material.set_editor_property('two_sided',True)
material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
def node(kind,x,y,**kwargs):
 obj=lib.create_material_expression(material,getattr(u,'MaterialExpression'+kind),x,y)
 for field,value in kwargs.items():obj.set_editor_property(field,value)
 return obj
def plug(a,b,s='',t=''):
 assert lib.connect_material_expressions(a,s,b,t),(a,b,s,t)
uv=node('TextureCoordinate',-1860,-125,u_tiling=.2495,v_tiling=.2495)
def sample(key,y):
 vec=node('VectorParameter',-1810,y,parameter_name=key,default_value=u.LinearColor(0,0,0,0))
 mask=node('ComponentMask',-1490,y,r=True,g=True,b=False,a=False)
 add=node('Add',-1250,y)
 texture=node('TextureSample',-980,y,texture=tex)
 plug(vec,mask);plug(uv,add,t='A');plug(mask,add,t='B');plug(add,texture,t='UVs')
 return texture
a=sample('Cell',-520)
b=sample('Next',100)
phase=node('ScalarParameter',-1160,710,parameter_name='Phase',default_value=0.)
def layer(pin,output,y):
 f=node('LinearInterpolate',-570,y)
 plug(a,f,pin,'A');plug(b,f,pin,'B');plug(phase,f,'','Alpha')
 if pin=='RGB':gain=node('VectorParameter',-590,y+200,parameter_name='Color',default_value=u.LinearColor(1,1,1,1))
 else:gain=node('ScalarParameter',-590,y+200,parameter_name='Opacity',default_value=1.)
 prod=node('Multiply',-250,y)
 plug(f,prod,t='A');plug(gain,prod,t='B')
 assert lib.connect_material_property(prod,'',output)
layer('RGB',prop.MP_EMISSIVE_COLOR,-470)
layer('A',prop.MP_OPACITY,180)
lib.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material,False)
u.log('EMBER_READY')
